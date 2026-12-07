"""Compare numeric operand renderings; preserve both peer policies and raw words."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

from compare_rabbitizer import WORD, load, aggregate

PATTERNS = {
    "viaddi": re.compile(r"viaddi\s+\$?vi(\d+),\s*\$?vi(\d+),\s*(-?(?:0x[0-9a-f]+|\d+))", re.I),
    "vsqrt": re.compile(r"vsqrt\s+\$?q,\s*\$?vf(\d+)([xyzw])", re.I),
    "qmfc2": re.compile(r"qmfc2\.(ni|i)\s+\$(\d+),\s*\$?vf(\d+)", re.I),
    "qmtc2": re.compile(r"qmtc2\.(ni|i)\s+\$(\d+),\s*\$?vf(\d+)", re.I),
}
FAMILIES = {"viaddi": 32768, "vsqrt": 135, "qmfc2": 2058, "qmtc2": 2058}

def read_native(path):
    rows = {}
    for line in path.read_text(encoding="ascii").splitlines():
        cols = line.split("\t")
        if len(cols) != 6 or not WORD.fullmatch(cols[0]) or cols[0] in rows:
            raise ValueError("invalid native operand row")
        word, name, status, primary, vi, operands = cols
        if name not in PATTERNS or any(x not in {"1", "2"} for x in (status, primary)) or vi not in {"0", "1", "2"}:
            raise ValueError("invalid family/status")
        fields = {}
        if not operands.endswith(";"):
            raise ValueError("missing operand list")
        for item in operands[:-1].split(";"):
            field, raw, component = item.split(":")
            if field in fields or not raw.isdecimal() or not component.isdecimal():
                raise ValueError("invalid operand field")
            fields[field] = (int(raw), int(component))
        rows[word] = dict(name=name, status=int(status), primary=int(primary), vi=int(vi), fields=fields)
    if Counter(n["name"] for n in rows.values()) != FAMILIES:
        raise ValueError("targeted family coverage changed")
    return rows

def expected(word, row):
    f = row["fields"]
    name = row["name"]
    if name == "viaddi":
        imm = f["immediate"][0]
        return (f["it"][0], f["is"][0], imm - 32 if imm & 16 else imm)
    if name == "vsqrt":
        return (f["ft"][0], "xyzw"[f["ft"][1]])
    return ("i" if int(word, 16) & 1 else "ni", f["rt"][0], f["cop_reg"][0])

def parsed(name, rendering):
    match = PATTERNS[name].fullmatch(rendering.strip())
    if not match:
        return None
    a = match.groups()
    if name == "viaddi":
        return (int(a[0]), int(a[1]), int(a[2], 16 if "0x" in a[2].lower() else 10))
    if name == "vsqrt":
        return (int(a[0]), a[1].lower())
    return (a[0].lower(), int(a[1]), int(a[2]))

def compare(native, default, forced):
    if not (native.keys() == default.keys() == forced.keys()):
        raise ValueError("incomplete targeted streams")
    counts = Counter()
    differences = []
    for word, n in sorted(native.items()):
        d, p = default[word], forced[word]
        if any(d[k] != p[k] for k in ("name", "implemented", "valid")):
            raise ValueError("render override changed peer decode status")
        name = n["name"]
        canonical = n["primary"] == 1 and n["vi"] != 2
        prefix = name + ("_canonical" if canonical else "_outside")
        counts[prefix + "_words"] += 1
        exp = expected(word, n)
        act = parsed(name, p["rendering"])
        if not p["valid"]:
            result = "peer_invalid"
            if not p["rendering"].startswith(".word"):
                raise ValueError("forced invalid instruction rendered as instruction")
        elif aggregate(p["name"]) != name:
            result = "peer_identity_difference"
        elif act is None:
            result = "unparsed"
        elif exp != act:
            result = "operand_difference"
        else:
            result = "operand_match"
        counts[prefix + "_" + result] += 1
        if d["rendering"] != p["rendering"]:
            counts[prefix + "_render_override_changed"] += 1
        if result != "operand_match" or not canonical or d["rendering"] != p["rendering"]:
            differences.append(dict(word=word, native=n, default=d, forced=p,
                                    expected=exp, parsed=act, result=result))
    return dict(schema="rabbitizer-operand-observations-v1", words=len(native),
                counts=dict(counts), differences=differences)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    for arg in ("native", "default", "forced", "report"):
        p.add_argument("--" + arg, type=Path, required=True)
    args = p.parse_args()
    # Independent parser controls, not peer execution.
    assert parsed("viaddi", "viaddi $vi3, $vi2, -0x10") == (3, 2, -16)
    assert parsed("vsqrt", "vsqrt $Q, $vf31w") == (31, "w")
    assert parsed("qmfc2", "qmfc2.ni $31, $vf2") == ("ni", 31, 2)
    assert parsed("qmtc2", ".word 0x48a00000") is None
    result = compare(read_native(args.native), load(args.default, False), load(args.forced, False))
    args.report.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in result.items() if k != "differences"}, sort_keys=True))
    print("Retained targeted rows:", len(result["differences"]))

if __name__ == "__main__":
    main()
