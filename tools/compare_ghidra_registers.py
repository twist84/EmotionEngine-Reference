"""Validate retained Ghidra register-storage observations; no hardware claims."""
import argparse
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def checked_source(path, sha):
    raw = path.read_bytes()
    if hashlib.sha1(b"blob " + str(len(raw)).encode() + b"\0" + raw).hexdigest() != sha:
        raise ValueError("pinned source blob mismatch")
    return raw.decode("utf-8")


def declaration(source, offset, size):
    match = re.search(rf"define register offset=0x{offset} size={size} \[([^\]]+)\];", source)
    if not match:
        raise ValueError("missing declaration")
    return match[1].split()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sources", type=Path)
    args = parser.parse_args()
    data = json.loads((ROOT / "data/comparisons/ghidra-registers.json").read_text(encoding="utf-8"))
    cop = json.loads((ROOT / "data/isa/coprocessor-registers.json").read_text(encoding="utf-8"))
    vu = json.loads((ROOT / "data/isa/vu-registers.json").read_text(encoding="utf-8"))
    crows = data["cop0"]
    vrows = data["vu_control"]
    lanes = data["vf_lanes"]
    if [row["index"] for row in crows] != list(range(32)) or [row["index"] for row in vrows] != list(range(32)):
        raise ValueError("register slots incomplete")
    by_index = {row["index"]: row for row in cop["records"]}
    for row in crows:
        local = by_index[row["index"]]
        if (row["reference"], row["classification"]) != (local["name"], local["classification"]):
            raise ValueError("COP0 reference changed")
    by_index = {row["index"]: row for row in vu["records"]}
    for row in vrows:
        local = by_index.get(row["index"], {})
        if (row["reference"], row["reference_width"]) != (local.get("name"), local.get("width")):
            raise ValueError("VU reference changed")
    if [row["index"] for row in lanes] != list(range(32)):
        raise ValueError("VF slots incomplete")
    for row in lanes:
        if row["peer_low_to_high"] != list("wyzx") or row["pcsx2_union_low_to_high"] != list("xyzw"):
            raise ValueError("lane comparison changed")
    if data["acc_peer_low_to_high"] != list("wzyx"):
        raise ValueError("ACC comparison changed")
    if args.sources:
        csrc = checked_source(args.sources / "cop0.sinc", data["sources"]["ghidra_cop0_blob"])
        vsrc = checked_source(args.sources / "cop2.sinc", data["sources"]["ghidra_cop2_blob"])
        if declaration(csrc, "2000", 4) != [row["peer"] for row in crows]:
            raise ValueError("COP0 source mismatch")
        if declaration(vsrc, "4000", 4) != [row["peer_operand_storage"] for row in vrows]:
            raise ValueError("VI operand storage mismatch")
        if declaration(vsrc, "4300", 4) != [row["peer_control_storage"] for row in vrows]:
            raise ValueError("VI control storage mismatch")
        names = declaration(vsrc, "4100", 4)
        for row in lanes:
            i = row["index"]
            if names[i*4:i*4+4] != [f"vf{i}{c}" for c in row["peer_low_to_high"]]:
                raise ValueError("VF lane source mismatch")
        if declaration(vsrc, "4400", 4) != ["vuACC" + c for c in data["acc_peer_low_to_high"]]:
            raise ValueError("ACC lane source mismatch")
    print("32 COP0 slots, 32 VU control slots, 32 VF lane layouts and ACC compared")


if __name__ == "__main__":
    main()
