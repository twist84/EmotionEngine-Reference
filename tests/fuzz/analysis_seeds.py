"""Synthetic structured analysis seeds, no captured data."""
import hashlib
import json
from pathlib import Path
import sys

root = Path(sys.argv[1])
root.mkdir(parents=True, exist_ok=False)
entries = []
for mode in range(2):
    for k in range(16):
        # Force both coordinate halves, various limits, malformed and
        # valid source/record patterns, many missing/unknown/known values.
        raw = bytes([mode, k, k ^ 7, k + 1, k * 16])
        raw += bytes((i * (k + 1) + k * 13) & 255 for i in range(256))
        name = f"mode-{mode}-{k:02d}"
        (root / name).write_bytes(raw)
        entries.append({"name": name, "sha256": hashlib.sha256(raw).hexdigest(),
                        "bytes": len(raw), "mode": mode})
Path(sys.argv[2]).write_text(json.dumps(entries, indent=2) + "\n", encoding="utf-8")
