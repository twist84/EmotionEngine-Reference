"""Check pinned Ghidra MMIO label observations against the local address inventory."""
import argparse
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path)
    args = parser.parse_args()
    data = json.loads((ROOT / "data/comparisons/ghidra-mmio.json").read_text(encoding="utf-8"))
    rows = data["records"]
    if args.source:
        raw = args.source.read_bytes()
        digest = hashlib.sha1(b"blob " + str(len(raw)).encode() + b"\0" + raw).hexdigest()
        if digest != data["source"]["blob_sha"]:
            raise ValueError("pinned source blob mismatch")
        extracted = []
        for index, line in enumerate(raw.decode("utf-8").splitlines(), 1):
            match = re.match(r"^define ram offset=(0x[\da-f]+)\s+size=(0x[\da-f]+)\s+\[\s*(\w+)\s*\];",
                             line, re.I)
            if match:
                address, size, name = match.groups()
                extracted.append({"line": index, "address": f"0x{int(address, 16):08x}",
                                  "declared_bytes": int(size, 16), "name": name})
        if extracted != [{k: v for k, v in row.items() if k != "reference_names"} for row in rows]:
            raise ValueError("retained observations differ from source")
    reference = json.loads((ROOT / "data/hardware/mmio-addresses.json").read_text(encoding="utf-8"))
    known = {}
    for item in reference["registers"]:
        known.setdefault(int(item["address"], 16), []).append(item["name"])
    matched = 0
    addresses = set()
    for row in rows:
        address = int(row["address"], 16)
        if address in addresses or row["declared_bytes"] not in (1, 2, 4, 8, 16):
            raise ValueError("invalid scoped label")
        addresses.add(address)
        matches = known.get(address, [])
        if matches != row["reference_names"]:
            raise ValueError(f"comparison changed: {row}")
        if matches:
            matched += 1
        else:
            print(f"review {row['address']} {row['name']} declared={row['declared_bytes']}")
    local_only = len(set(known) - addresses)
    if (len(rows), matched, local_only) != (173, 165, 28):
        raise ValueError("comparison totals changed; review retained observations")
    print(f"{matched}/{len(rows)} address matches; {local_only} reference-only addresses")


if __name__ == "__main__":
    main()
