#!/usr/bin/env python3
"""Compare exact historical VU arithmetic words; report model differences."""
import argparse
import hashlib
import pathlib
import re
import subprocess

from verify_efu_candidate import REVISION

BLOBS = {
    "triace.cpp": "edcbcedfd796f81ca959e335eb89031ab6203643",
    "triace.expected": "4ef03ce9c88899236afe9d57c3d75a9eb85f50ea",
}


def pinned_text(root, name):
    path = "tests/vu/games/" + name
    if (root / ".git").exists():
        head = subprocess.check_output(
            ["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
        if head != REVISION:
            raise ValueError(f"unexpected revision {head}")
        data = subprocess.check_output(["git", "-C", str(root), "show", f"HEAD:{path}"])
    else:
        data = (root / path).read_bytes()
    identity = hashlib.sha1(b"blob " + str(len(data)).encode("ascii") + b"\0" + data).hexdigest()
    if identity != BLOBS[name]:
        raise ValueError(f"{name}: unexpected Git blob {identity}")
    return data.decode("utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", required=True, type=pathlib.Path)
    parser.add_argument("--reference-root", required=True, type=pathlib.Path)
    args = parser.parse_args()
    source = pinned_text(args.reference_root, "triace.cpp")
    transcript = pinned_text(args.reference_root, "triace.expected")
    if source.count("MULi(") != 4 or source.count("ADDi(") != 4:
        raise ValueError("unexpected historical operation sequence")
    expected = [int(word, 16) for word in re.findall(r"\b([0-9a-fA-F]{8})/", transcript)]
    if len(expected) != 12:
        raise ValueError("expected 3 vectors")
    raw = subprocess.check_output([str(args.probe.resolve())], text=True, timeout=60)
    rows = raw.splitlines()
    if len(rows) != 6 or any(len(row.split()) != 4 or any(
            not re.fullmatch(r"[0-9a-fA-F]{8}", word) for word in row.split()) for row in rows):
        raise ValueError("invalid native probe protocol")
    values = [int(word, 16) for word in raw.split()]
    for name, start in (("integrated mathematical", 0), ("source-observed primitives", 12)):
        got = values[start:start+12]
        if got[:4] != expected[:4]:
            raise ValueError(f"{name}: input mismatch")
        matches = sum(a == b for a, b in zip(got[4:], expected[4:]))
        print(f"{name}: {matches}/8 arithmetic words exact (4/4 input words)")
        if name == "source-observed primitives" and matches != 8:
            raise ValueError("source-observed historical sequence regression")
        for index, (a, b) in enumerate(zip(got[4:], expected[4:])):
            if a != b:
                print(f"VF{2+index//4}.{'xyzw'[index%4]}: {a:08x} != {b:08x}")
    # Keep mathematical differences visible without requiring that baseline to match.
    # The independently reproduced source-observed result is now gated exactly.


if __name__ == "__main__":
    main()
