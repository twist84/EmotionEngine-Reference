#!/usr/bin/env python3
"""Compare reconstructed raw VU FDIV sequences to pinned recorded words."""
import argparse
import pathlib
import re
import subprocess

from verify_efu_candidate import pinned_text

BLOBS = {
    "fdivdelay.cpp": "ff9350c5945df0dc757325b3169f996010156d5a",
    "fdivdelay.expected": "b13a79d524dfc1def9c2137048d8212e12a3bd8c",
}
OPS = ("DIV", "SQRT", "RSQRT")
SCENARIOS = ("single waitq", "multiple waitq", "single delayed",
             "multiple delayed (1)", "multiple delayed (2)", "stalled (0)",
             "stalled (1)", "stalled (2)", "stalled with branch")
KEYS = {(op, case, reg) for op in range(3) for case in range(9)
        for reg in range(1, (3 if case == 0 else 6 if case == 1 else 14) + 1)}


def reference_words(transcript):
    expected = {}
    group = None
    for line in transcript.splitlines():
        if line in ("-- TEST BEGIN", "-- TEST END"):
            continue
        match = re.fullmatch(r"(DIV|SQRT|RSQRT) (.+):", line)
        if match:
            group = OPS.index(match[1]), SCENARIOS.index(match[2])
            continue
        match = re.fullmatch(r"  VF(\d{2}): (.+)", line)
        if not match or group is None:
            raise ValueError(f"unexpected historical line: {line}")
        key = (*group, int(match[1]))
        words = re.findall(r"\b([0-9a-fA-F]{8})/", match[2])
        if key in expected or len(words) != 4:
            raise ValueError(f"invalid historical row {key}")
        expected[key] = tuple(int(word, 16) for word in words)
    if expected.keys() != KEYS:
        raise ValueError("incomplete historical register set")
    return expected


def actual_words(output):
    actual = {}
    for line in output.splitlines():
        match = re.fullmatch(r"(\d+) (\d+) (\d+) ((?:[0-9a-f]{8} ){3}[0-9a-f]{8})", line)
        if not match:
            raise ValueError(f"invalid native row: {line}")
        key = tuple(int(match[n]) for n in (1, 2, 3))
        if key in actual:
            raise ValueError(f"duplicate native row {key}")
        actual[key] = tuple(int(word, 16) for word in match[4].split())
    if actual.keys() != KEYS:
        raise ValueError("incomplete native register set")
    return actual


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", type=pathlib.Path, required=True)
    parser.add_argument("--reference-root", type=pathlib.Path, required=True)
    args = parser.parse_args()
    try:
        pinned_text(args.reference_root, "fdivdelay.cpp", BLOBS)
        expected = reference_words(pinned_text(args.reference_root, "fdivdelay.expected", BLOBS))
        actual = actual_words(subprocess.check_output([str(args.probe.resolve())], text=True))
        matches = 0
        for key, words in expected.items():
            for lane, (want, got) in enumerate(zip(words, actual[key], strict=True)):
                if want == got:
                    matches += 1
                else:
                    op, scenario, reg = key
                    print(f"{OPS[op]} {SCENARIOS[scenario]} VF{reg:02} lane {lane}: "
                          f"expected {want:08x}, actual {got:08x}")
        count = 4 * len(expected)
        print(f"FDIV timing: {matches}/{count} exact words ({len(expected)} vectors, 27 sequences)")
        return 0 if matches == count else 1
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        print(f"FDIV validation error: {error}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
