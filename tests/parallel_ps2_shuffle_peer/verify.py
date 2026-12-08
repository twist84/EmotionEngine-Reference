"""Validate the upstream suite's actual completion and coverage summary.

This does not independently validate individual renderer comparisons.
"""
import pathlib
import re
import sys

DRAW_COUNT = 60000


def parse(path):
    lines = path.read_text(encoding="utf-8").splitlines()
    summaries = [line for line in lines if line.startswith("  shuffles found by type:")]
    if len(summaries) != 1:
        raise ValueError(f"{path}: expected exactly one type summary")
    match = re.fullmatch(r"  shuffles found by type:((?: [0-9]+){11})", summaries[0])
    if match is None:
        raise ValueError(f"{path}: invalid shuffle type counts")
    counts = tuple(map(int, match[1].split()))
    if sum(counts) != DRAW_COUNT or any(n == 0 for n in counts[1:10]):
        raise ValueError(f"{path}: incomplete draw count or required type coverage")
    expected = f"gshwshuffle: {DRAW_COUNT} draws, as the C++ did"
    if lines.count(expected) != 1 or lines.count("PASS") != 1:
        raise ValueError(f"{path}: missing unique completion markers")
    if any("FAIL" in line or "runtime error:" in line or
           "AddressSanitizer" in line or "UndefinedBehaviorSanitizer" in line
           for line in lines):
        raise ValueError(f"{path}: failure or sanitizer diagnostic")
    return counts


def main(directory):
    plain = parse(directory / "plain.log")
    sanitized = parse(directory / "sanitized.log")
    if plain != sanitized:
        raise ValueError("deterministic type counts differ")
    result = "draws " + str(DRAW_COUNT) + "\ntypes " + " ".join(map(str, plain)) + "\n"
    (directory / "summary.tsv").write_text(result, encoding="utf-8")
    print(result, end="")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: verify.py evidence-directory")
    main(pathlib.Path(sys.argv[1]))
