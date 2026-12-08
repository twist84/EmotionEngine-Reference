"""Original bounded signature comparisons against a separately pinned peer module."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import struct


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--peer", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--revision", required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    spec = importlib.util.spec_from_file_location("peer_signatures", args.peer)
    peer = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(peer)

    tail = [0x03E00008, 0]
    cases = [
        ("relink_like", [0x0C004000, 0, 0x3C080010, 0x35081234] + tail,
         [0x0C008000, 0, 0x3C080020, 0x35085678] + tail, True),
        ("distinct_constants", [0x3C020001, 0x34420005] + tail,
         [0x3C020002, 0x34420006] + tail, True),
        ("clobbered_high", [0x3C080001, 0x24080007, 0x35020001] + tail,
         [0x3C080001, 0x24080007, 0x35020002] + tail, False),
        ("skipped_high", [0x10000002, 0, 0x3C080001, 0x35020001] + tail,
         [0x10000002, 0, 0x3C080001, 0x35020002] + tail, True),
        ("gp_immediate", [0x27820004] + tail, [0x27820008] + tail, True),
        ("branch_displacement", [0x10000001, 0, 0] + tail,
         [0x10000002, 0, 0] + tail, False),
        ("length", [0] + tail, [0, 0] + tail, False),
    ]

    def observe(words):
        image = struct.pack("<%dI" % len(words), *words)
        return {"words": words, "input_sha256": hashlib.sha256(image).hexdigest(),
                "masked": peer.masked_words(words),
                "signature": peer.signature(image, 0x1000, 0x1000, 0x1000 + len(image))}

    records = []
    for name, left, right, expected in cases:
        a, b = observe(left), observe(right)
        records.append({"case": name, "left": a, "right": b,
                        "expected_equal": expected,
                        "observed_equal": a["signature"] == b["signature"],
                        "observed_mask_equal": a["masked"] == b["masked"]})

    # In-memory only: do not read the upstream signature database.
    library = peer.Library()
    key = records[0]["left"]["signature"]
    library.add(key, "alpha", "image-a")
    library.add(key, "alpha", "image-a")
    library.add(key, "alpha", "image-b")
    controls = [{"step": "same_name", "name": library.name_for(key),
                 "sources": library.sources(key)}]
    library.add(key, "beta", "image-c")
    controls.append({"step": "rival", "name": library.name_for(key),
                     "sources": library.sources(key)})
    library.withdraw("image-c")
    controls.append({"step": "withdraw_rival", "name": library.name_for(key),
                     "sources": library.sources(key)})
    library.withdraw("image-a")
    library.withdraw("image-b")
    controls.append({"step": "withdraw_all", "name": library.name_for(key),
                     "sources": library.sources(key)})
    expected_controls = [
        {"step": "same_name", "name": "alpha", "sources": ["image-a", "image-b"]},
        {"step": "rival", "name": None, "sources": ["image-a", "image-b", "image-c"]},
        {"step": "withdraw_rival", "name": "alpha", "sources": ["image-a", "image-b"]},
        {"step": "withdraw_all", "name": None, "sources": []},
    ]
    ok = all(row["expected_equal"] == row["observed_equal"] == row["observed_mask_equal"]
             for row in records) and controls == expected_controls
    report = {"schema_version": 1, "peer_revision": args.revision,
              "peer_source_sha256": hashlib.sha256(args.peer.read_bytes()).hexdigest(),
              "records": records, "name_controls": controls,
              "expected_name_controls": expected_controls, "passed": ok}
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n",
                                            encoding="utf-8")
    print(f"Signature pairs: {len(records)}, name controls: {len(controls)}, passed: {ok}")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
