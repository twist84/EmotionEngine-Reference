"""Generate matched original PS2 ELF fixtures and compare discovery observations."""
import argparse
import json
import struct
from pathlib import Path

from probe_bozo_discovery import BASE, addr, cases, digest, make_elf, run

PIN = "13399e63690f8a15fdede1657a841b2aa420dcf6"
LIMITS = {"max_candidates": 256, "max_instructions": 4096, "max_scan_bytes": 4096}


def generate(root, native):
    root.mkdir(parents=True, exist_ok=False)
    manifest = []
    for name, code, data, symbols, _, intended in cases():
        for profile, flags in (("abi2", 0x20920021), ("eabi64", 0x20924001)):
            key = f"{name}-{profile}"
            folder = root / key
            folder.mkdir()
            image = folder / "image.elf"
            raw = make_elf(code, data, symbols)
            struct.pack_into("<I", raw, 36, flags)
            image.write_bytes(raw)
            modes = {"calls": "--calls-json", "audit": "--entry-audit-json",
                     "mixed": "--mixed-entry-audit-json"}
            for label, mode in modes.items():
                report = run([native, mode, image], folder / label)
                if report["interchange_version"] != 1:
                    raise ValueError("unexpected native interchange")
                (folder / (label + ".json")).write_text(json.dumps(report, sort_keys=True) + "\n")
            manifest.append({"case": key, "elf_sha256": digest(image), "flags": flags,
                             "text_range": [BASE, addr(len(code))],
                             "declared_ranges": [[addr(i), addr(i + n)] for i, n in symbols],
                             "intended_starts": [addr(i) for i in intended]})
    (root / "manifest.json").write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n")
    print(f"{len(manifest)} matched original PS2 images generated")


def addresses(rows):
    values = set()
    for row in rows:
        value = row["address"]
        if type(value) is not int or not 0 <= value <= 0xffffffff:
            raise ValueError("invalid candidate address")
        values.add(value)
    return values


def compare(root):
    manifest = json.loads((root / "manifest.json").read_text())
    results = []
    for case in manifest:
        folder = root / case["case"]
        if digest(folder / "image.elf") != case["elf_sha256"]:
            raise ValueError("fixture digest mismatch")
        load = lambda name: json.loads((folder / (name + ".json")).read_text())
        peer, calls, audit, mixed = (load(name) for name in ("peer", "calls", "audit", "mixed"))
        if peer["limits"] != LIMITS:
            raise ValueError("unexpected peer limits")
        starts = addresses(peer["candidates"])
        if len(starts) != len(peer["candidates"]):
            raise ValueError("duplicate peer candidate")
        low, high = case["text_range"]
        if any(not low <= x < high or x % 4 for x in starts):
            raise ValueError("peer candidate outside fixture text")
        if peer.get("scope") != "r5900_instruction_sections":
            raise ValueError("peer did not select R5900 instruction sections")
        if peer.get("limits_reached"):
            raise ValueError("unexpected peer budget exhaustion")
        # Sized symbol and header-entry controls establish coordinate parity,
        # not a general correctness or exclusive-ownership assertion.
        if BASE not in starts or any(start not in starts for start, _ in case["declared_ranges"]):
            raise ValueError("peer positive control missing")
        if not set(start for start, _ in case["declared_ranges"]) <= addresses(calls["hints"]):
            raise ValueError("native declared symbol control missing")
        truth = set(case["intended_starts"])
        projections = {"calls": addresses(calls["hints"]),
                       "audit": addresses(x for x in audit["records"] if x["disposition"] == "retain_candidate"),
                       "mixed": addresses(x for x in mixed["records"] if x["disposition"] == "retain_candidate")}
        results.append({**case, "peer_starts": sorted(starts), "peer_missing_intended": sorted(truth - starts),
                        "peer_additional": sorted(starts - truth), "peer_status": peer["status"],
                        "projections": {name: {"starts": sorted(values), "only_native": sorted(values - starts),
                                               "only_peer": sorted(starts - values),
                                               "missing_intended": sorted(truth - values), "additional": sorted(values - truth)}
                                        for name, values in projections.items()}})
    report = {"schema": "zword-discovery-observations-v1", "peer_revision": PIN,
              "scope": "original fixture candidate sets; not complete function ownership or accuracy", "cases": results}
    (root / "report.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n")
    print(f"{len(results)} discovery comparisons completed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--native", type=Path)
    args = parser.parse_args()
    if args.native:
        generate(args.root, args.native.resolve())
    else:
        compare(args.root)


if __name__ == "__main__":
    main()
