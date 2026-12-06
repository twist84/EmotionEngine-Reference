"""Validate scoped COP0/COP1/COP2 selector observations against reference JSON.

Optionally repeat extraction from a directory containing the five pinned
SLEIGH files. This intentionally handles only the audited constructor forms.
"""
import argparse
import collections
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FILES = {"cop0": 16, "cop1": 17, "cop2": 18, "vuupper": 18}
NUMBER = r"0b[01]+|0x[0-9a-fA-F]+|\d+"


def read_blob(directory, path, expected):
    data = (directory / Path(path).name).read_bytes()
    digest = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()
    if digest != expected:
        raise ValueError(f"pinned source mismatch: {path}")
    return data.decode("utf-8")


def extract(sources):
    fields = {name: (int(lo), int(hi)) for name, lo, hi in re.findall(
        r"^\s*(\w+)\s*=\s*\((\d+),(\d+)\)", sources["base"], re.M)}
    rows = []
    for file, prime in FILES.items():
        if file != "vuupper" and f"with : prime={prime} {{" not in sources[file]:
            raise ValueError("missing enclosing primary opcode")
        if file == "vuupper" and "vuinst: is prime=18 & vuco=1" not in sources["cop2"]:
            raise ValueError("missing macro context")
        for index, line in enumerate(sources[file].splitlines(), 1):
            match = re.match(r"^\s*:(\S+)\s+(.*?)\bis\s+([^#{]+)", line)
            if not match or match[1] in ("cop0", "cop1", "clear"):
                continue
            name, _, pattern = match.groups()
            mask = value = 0

            def add(field, number):
                nonlocal mask, value
                lo, hi = fields[field]
                width = hi - lo + 1
                if not 0 <= number < 1 << width:
                    raise ValueError("constant exceeds field")
                bits = number << lo
                field_mask = ((1 << width) - 1) << lo
                if (value ^ bits) & mask & field_mask:
                    raise ValueError("conflicting constraints")
                mask |= field_mask
                value |= bits

            outer = re.search(r"\bprime=(\d+)", pattern)
            add("prime", int(outer[1]) if outer else prime)
            if file == "vuupper":
                add("vuco", 1)
            stripped = re.sub(r"\([^)]*\|[^)]*\)", "", pattern)
            omitted = stripped != pattern
            for field, constant in re.findall(r"\b(\w+)\s*=\s*(" + NUMBER + ")", stripped):
                add(field, int(constant, 0))
            broadcast = "^bc" in name
            for k in range(4 if broadcast else 1):
                rows.append({"file": file, "line": index, "name": name,
                             "lane": "xyzw"[k] if broadcast else None,
                             "mask": f"0x{mask | (3 if broadcast else 0):08x}",
                             "value": f"0x{value | k:08x}",
                             "omitted_alternative": omitted})
    return rows


def normalized_name(row):
    name = row["name"].replace('"w"', "w").replace("^bc", row["lane"] or "")
    name = name.split("^")[0].lower().replace(".", "_")
    name = re.sub(r"^(c_(?:eq|f|lt|le))_s$", r"\1", name)
    return {"cvt_w_s": "cvt_w", "cvt_s_w": "cvt_s"}.get(name, name)


def reference_records():
    result = []
    for file, domain, family in (("r5900-leaves", "r5900", "table"),
                                 ("cop2-macro", "cop2_macro", "family")):
        data = json.loads((ROOT / "data/isa" / (file + ".json")).read_text(encoding="utf-8"))
        for record in data["records"]:
            result.append({**record, "identity": f"{domain}:{record[family]}:{record['selector']}"})
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sources", type=Path, help="directory of exact pinned SLEIGH files")
    args = parser.parse_args()
    data = json.loads((ROOT / "data/comparisons/ghidra-cop-selectors.json").read_text(encoding="utf-8"))
    rows = data["records"]
    if args.sources:
        sources = {Path(path).stem: read_blob(args.sources, path, sha)
                   for path, sha in data["source"]["blobs"].items()}
        retained = [{k: v for k, v in row.items() if k not in ("identity", "reference_name", "status")}
                    for row in rows]
        if extract(sources) != retained:
            raise ValueError("source extraction differs from retained observations")
    records = reference_records()
    counts = collections.Counter()
    differences = []
    for row in rows:
        mask, value = int(row["mask"], 16), int(row["value"], 16)
        if value & ~mask:
            raise ValueError("value outside mask")
        matches = [r for r in records if mask & int(r["mask"], 16) == int(r["mask"], 16)
                   and value & int(r["mask"], 16) == int(r["value"], 16)]
        if len(matches) != 1 or matches[0]["identity"] != row["identity"]:
            raise ValueError(f"selector identity changed: {row}")
        record = matches[0]
        name = normalized_name(row)
        alias = (row["file"] == "cop0" and re.fullmatch(
            r"(mf|mt)(bpc|dab|dabm|dvb|dvbm|iab|iabm|pc|ps)", name)
            and record["name"] in ("mfc0", "mtc0"))
        status = ("agreement" if name == record["name"] else
                  "cop0_subregister_alias" if alias else "mnemonic_difference")
        if status != row["status"] or record["name"] != row["reference_name"]:
            raise ValueError(f"comparison changed: {row}")
        counts[status] += 1
        if status == "mnemonic_difference":
            differences.append((row["file"], row["line"], row["value"], name, record["name"]))
    if counts != {"agreement": 173, "cop0_subregister_alias": 16, "mnemonic_difference": 5}:
        raise ValueError(f"comparison totals changed: {counts}")
    print(f"{len(rows)} uniquely recognized selector observations: {dict(counts)}")
    for difference in differences:
        print(*difference)


if __name__ == "__main__":
    main()
