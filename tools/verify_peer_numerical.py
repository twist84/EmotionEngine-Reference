"""Compare unchanged pinned PS2Float peer-source expectations, not hardware truth."""
import argparse
import hashlib
import json
import re
import subprocess


REVISION = "a5b2c0c80312e2582143fa801a25f4c4984fbe08"
BLOB = "1c54b42c2c8b1c38874c26c2aed7afe414d6f0c6"
NORMALIZED = "88f29a4e989b6c84b217abe0e910c51bfe1b6dd2cee73900b4aed841935a7b1b"
COUNTS = {"add": 21, "mul": 21, "div": 22, "sqrt": 13}

# Each row: op, a, b, unchanged peer expected, mathematical, source-observed.
# A change to the baseline requires explicit evidence review.
DIFFERENCES = """add 3f800000 bcf776f9 3f784449 3f784448 3f784449
add 7ffddddd b4480000 7ffddddd 7ffddddc 7ffddddd
add 0a7ffff8 8a800001 80000000 80000000 80200000
add 3f800000 9d19cd52 3f800000 3f7fffff 3f800000
add 3f800000 b3abd455 3f7fffff 3f7ffffe 3f7fffff
mul 3f800000 3f800002 3f800001 3f800002 3f800001
mul 00800000 7fffffff 40fffffe 40ffffff 40fffffe
mul 3f800400 3f800002 3f800401 3f800402 3f800401
mul 3faaab00 3f800003 3faaab03 3faaab04 3faaab03
div 40490fda 3fb504f4 400e2c18 400e2c17 400e2c18
sqrt 00000000 40000002 3fb504f4 3fb504f5 3fb504f4
sqrt 00000000 40000005 3fb504f6 3fb504f7 3fb504f6""".splitlines()


def read_source(root):
    git = ["git", "-C", str(root)]
    actual = subprocess.check_output([*git, "rev-parse", "HEAD"], text=True).strip()
    if actual != REVISION:
        raise ValueError(f"wrong PS2Float revision: {actual}")
    # Read the exact Git object, avoiding checkout CRLF transformations.
    raw = subprocess.check_output([*git, "show", f"{REVISION}:main.cpp"])
    digest = hashlib.sha1(b"blob " + str(len(raw)).encode("ascii") + b"\0" + raw).hexdigest()
    if digest != BLOB:
        raise ValueError(f"wrong PS2Float source blob: {digest}")
    return raw.decode("utf-8")


def parse_source(source):
    rows = []
    for op, expected_count in COUNTS.items():
        row_type = "UnaryTest" if op == "sqrt" else "Test"
        pattern = rf"static constexpr {row_type} TESTS_{op.upper()}\[\] = \{{(.*?)\n\}};"
        arrays = re.findall(pattern, source, re.S)
        if len(arrays) != 1:
            raise ValueError(f"missing or duplicate {op} array")
        count = 0
        word = r"(0x[0-9a-fA-F]{8})"
        fields = 2 if op == "sqrt" else 3
        pattern = r"\s*\{\s*" + r"\s*,\s*".join([word] * fields) + r"\s*\},\s*"
        for line in arrays[0].splitlines():
            if not line.strip():
                continue
            match = re.fullmatch(pattern, line)
            if match is None:
                raise ValueError(f"unrecognized {op} row: {line}")
            words = [value[2:].lower() for value in match.groups()]
            if op == "sqrt":
                words.insert(0, "00000000")
            rows.append((op, *words))
            count += 1
        if count != expected_count:
            raise ValueError(f"unexpected {op} count: {count}")
    normalized = "".join(" ".join(row) + "\n" for row in rows).encode("ascii")
    if hashlib.sha256(normalized).hexdigest() != NORMALIZED:
        raise ValueError("unexpected normalized peer rows")
    return rows


def evaluate(probe, rows):
    request = "".join(" ".join(row[:3]) + "\n" for row in rows)
    raw = subprocess.check_output([probe], input=request, text=True)
    outputs = raw.splitlines()
    if len(outputs) != len(rows) or any(
            re.fullmatch(r"[0-9a-f]{8} [0-9a-f]{8}", line) is None for line in outputs):
        raise ValueError("invalid native comparison output")
    return [tuple(line.split()) for line in outputs]


def check(probe, root):
    rows = parse_source(read_source(root))
    results = evaluate(probe, rows)
    counts = {op: {"total": 0, "mathematical_matches": 0, "source_observed_matches": 0}
              for op in COUNTS}
    differences = []
    for row, (mathematical, observed) in zip(rows, results, strict=True):
        op, _, _, expected = row
        counts[op]["total"] += 1
        counts[op]["mathematical_matches"] += mathematical == expected
        counts[op]["source_observed_matches"] += observed == expected
        if mathematical != expected or observed != expected:
            differences.append(" ".join((*row, mathematical, observed)))
    print(json.dumps({"evidence": "peer_source_expectation", "revision": REVISION,
                      "source_blob": BLOB, "normalized_sha256": NORMALIZED,
                      "counts": counts, "differences": differences}, indent=2))
    if differences != DIFFERENCES:
        raise ValueError("peer comparison baseline changed; review exact discrepancies")


def self_test(probe):
    rows = [("add", "3f800000", "3f800000"),
            ("mul", "3f800000", "43018000"),
            ("div", "3f800000", "3f800000"),
            ("sqrt", "00000000", "40000000")]
    expected = [("40000000", "40000000"), ("43018000", "43017fff"),
                ("3f800000", "3f800000"), ("3fb504f3", "3fb504f3")]
    if evaluate(probe, rows) != expected:
        raise ValueError("native probe smoke comparison failed")
    for bad in ("", "foo 00000000 00000000", "add 0000 00000000",
                "add 0000000g 00000000", "add 00000000"):
        result = subprocess.run([probe], input=bad, text=True, capture_output=True, check=False)
        if result.returncode == 0 or result.stdout:
            raise ValueError("native probe accepted malformed input")
    print("Peer numerical probe interchange: OK")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", required=True)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--reference-root")
    mode.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test(args.probe)
    else:
        check(args.probe, args.reference_root)
