#!/usr/bin/env python3
"""Exact historical CLIP/FCGET pair-order replay, not a new console run."""
import argparse
import hashlib
import pathlib
import re
import subprocess

from verify_efu_candidate import REVISION

BLOBS = {
    "clip.cpp": "75c196042b7b0dd6aaf7834093fd8913f4f3f25f",
    "clip.expected": "0d077c997001462434a39fd0a93771c998a67b7c",
}


def pinned_text(root, name):
    path = "tests/vu/upper/" + name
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
    source = pinned_text(args.reference_root, "clip.cpp")
    transcript = pinned_text(args.reference_root, "clip.expected")
    if source.count("runner.PerformBasic(") != 14:
        raise ValueError("unexpected historical case count")
    expected = re.findall(r"(?:^|-> )([0-9a-f]{4})$", transcript, re.MULTILINE)
    raw = subprocess.check_output([str(args.probe.resolve())], text=True, timeout=60)
    words = raw.splitlines()
    if len(expected) != 28 or len(words) != 28 or any(
            not re.fullmatch(r"[0-9a-f]{4}", word) for word in words):
        raise ValueError("invalid CLIP transcript or native protocol")
    for index, (actual, want) in enumerate(zip(words, expected)):
        if actual != want:
            raise ValueError(f"CLIP output {index}: {actual} != {want}")
    print("CLIP/FCGET: 28/28 exact words (14 basic, 10 consecutive, 4 alternating)")


if __name__ == "__main__":
    main()
