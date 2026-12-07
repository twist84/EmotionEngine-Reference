"""Exact row comparison of two isolated GS address observation programs."""
import argparse
import collections
import struct
import subprocess
import tempfile
from pathlib import Path

ROW = struct.Struct("<7I")
# Dimensions of the explicitly scoped 13 formats, independent of results.
DIMENSIONS = {
    0x00: (64, 32), 0x01: (64, 32), 0x02: (64, 64), 0x0A: (64, 64),
    0x13: (128, 64), 0x14: (128, 128), 0x1B: (64, 32), 0x24: (64, 32),
    0x2C: (64, 32), 0x30: (64, 32), 0x31: (64, 32), 0x32: (64, 64),
    0x3A: (64, 64),
}


def compare(native, peer):
    expected = {psm: 6*w*h + 16384*4 + 64*3*4*4 for psm, (w, h) in DIMENSIONS.items()}
    counts = collections.Counter()
    differences = collections.Counter()
    first_difference = {}
    with tempfile.TemporaryDirectory() as temp:
        paths = [Path(temp) / f"{i}.bin" for i in range(2)]
        for executable, path in zip((native, peer), paths):
            with path.open("wb") as out:
                subprocess.run([str(executable.resolve())], stdout=out, check=True, timeout=120)
            if path.stat().st_size != sum(expected.values())*ROW.size:
                raise ValueError(f"{path.name}: incorrect row count")
        with paths[0].open("rb") as a, paths[1].open("rb") as b:
            while raw := a.read(ROW.size):
                left, right = ROW.unpack(raw), ROW.unpack(b.read(ROW.size))
                if left[:5] != right[:5] or left[0] not in expected:
                    raise ValueError(f"input schedule mismatch: {left}, {right}")
                psm = left[0]
                counts[psm] += 1
                for row in (left, right):
                    if row[5] + row[6] > 4*1024*1024*8 or row[6] not in (4, 8, 16, 24, 32):
                        raise ValueError(f"invalid normalized coordinate: {row}")
                if left[5:] != right[5:]:
                    differences[psm] += 1
                    first_difference.setdefault(psm, (left, right))
    if counts != expected:
        raise ValueError(f"incomplete per-format comparison: {dict(counts)}")
    for psm in DIMENSIONS:
        print(f"PSM {psm:02x}: {counts[psm]-differences[psm]}/{counts[psm]} exact")
        if psm in first_difference:
            print("  first differing (psm, base, stride, x, y, bit, width):",
                  first_difference[psm])
    print(f"Total: {sum(counts.values())-sum(differences.values())}/{sum(counts.values())} exact")
    return not differences


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    parser.add_argument("peer", type=Path)
    args = parser.parse_args()
    return 0 if compare(args.native, args.peer) else 1


if __name__ == "__main__":
    raise SystemExit(main())
