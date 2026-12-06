"""Compare the scoped Ghidra MMI selector observations with the reference.

Default mode validates the retained comparison data without external sources.
--source and --tokens independently repeat the extraction from exact pinned
local source files. No remote fetch, SLEIGH compiler or execution required.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "data/comparisons/ghidra-mmi-selectors.json"
DECLARATION = re.compile(r"^\s*\$\(row\)\s+\w+;\s*:(\S+)\s+.*?\bis\s+(.*?)\s*\{")
CONSTANT = r"(0x[0-9a-fA-F]+|\d+)"


def verify_blob(path, expected):
    data = path.read_bytes()
    digest = hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()
    if digest != expected:
        raise ValueError(f"source blob mismatch: {path}")
    return data.decode("utf-8")


def extract(source, tokens):
    for name, lo, hi in (("prime", 26, 31), ("fct", 0, 5), ("mmiop", 6, 10)):
        if not re.search(rf"\b{name}\s*=\s*\({lo},{hi}\)", tokens):
            raise ValueError(f"unexpected token definition: {name}")
    if "with : prime=28 {" not in source:
        raise ValueError("missing enclosing MMI opcode constraint")
    rows = []
    for line_number, line in enumerate(source.splitlines(), 1):
        match = DECLARATION.match(line)
        if not match:
            continue
        name, pattern = match.groups()
        function = re.search(r"\bfct=" + CONSTANT, pattern)
        sub = re.search(r"\bmmiop=" + CONSTANT, pattern)
        if not function:
            raise ValueError(f"missing constant fct at line {line_number}")
        fct = int(function.group(1), 0)
        mmiop = int(sub.group(1), 0) if sub else 0
        if fct >= 64 or mmiop >= 32:
            raise ValueError("invalid field value")
        rows.append({"line": line_number, "name": name,
                     "mask": f"0x{0xfc00003f | (0x7c0 if sub else 0):08x}",
                     "value": f"0x{0x70000000 | fct | (mmiop << 6):08x}"})
    return rows


def compare(data, records):
    names, equal_masks, narrowed = 0, 0, 0
    disagreements = []
    seen = set()
    for row in data["records"]:
        mask = int(row["mask"], 16)
        value = int(row["value"], 16)
        if mask not in (0xfc00003f, 0xfc0007ff) or value & ~mask:
            raise ValueError("invalid scoped mask")
        matches = [r for r in records if value & int(r["mask"], 16) == int(r["value"], 16)]
        if len(matches) != 1:
            raise ValueError(f"not uniquely recognized: {row}")
        record = matches[0]
        identity = f"r5900:{record['table']}:{record['selector']}"
        if identity != row["identity"]:
            raise ValueError(f"reference identity changed: {row}")
        reference_mask = int(record["mask"], 16)
        if mask & reference_mask != reference_mask:
            raise ValueError(f"peer selector does not imply reference selector: {row}")
        if mask == reference_mask:
            equal_masks += 1
        else:
            narrowed += 1
        key = (mask, value)
        if key in seen:
            raise ValueError(f"duplicate selector: {row}")
        seen.add(key)
        if row["name"].split(".")[0] == record["name"]:
            names += 1
        else:
            disagreements.append((row["line"], row["name"], record["name"], row["value"]))
    return names, equal_masks, narrowed, disagreements


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path)
    parser.add_argument("--tokens", type=Path)
    args = parser.parse_args()
    data = json.loads(DATA.read_text(encoding="utf-8"))
    records = json.loads((ROOT / "data/isa/r5900-leaves.json").read_text(encoding="utf-8"))["records"]
    if bool(args.source) != bool(args.tokens):
        parser.error("provide both pinned source files, or neither")
    if args.source:
        source = verify_blob(args.source, data["source"]["blob_sha"])
        tokens = verify_blob(args.tokens, data["source"]["token_blob_sha"])
        extracted = extract(source, tokens)
        retained = [{k: v for k, v in row.items() if k != "identity"} for row in data["records"]]
        if extracted != retained:
            raise ValueError("retained observations differ from pinned source")
    names, equal_masks, narrowed, differences = compare(data, records)
    if (len(data["records"]), names, equal_masks, narrowed, differences) != (
            91, 90, 84, 7, [(344, "phmsdh", "phmsbh", "0x70000549")]):
        raise ValueError("comparison changed; review and update the audit")
    print(f"{names}/91 base mnemonic matches, {equal_masks} identical masks, {narrowed} narrower peer masks")
    for line, peer, local, word in differences:
        print(f"line {line}: {word} Ghidra={peer} reference={local}")


if __name__ == "__main__":
    main()
