#!/usr/bin/env python3
"""Offline exact-word EFU candidate comparison, not new hardware execution."""
import argparse
import hashlib
import pathlib
import re
import subprocess

REVISION = "97469ffbed8631277b94e28d01dabd702aa97ef3"
BLOBS = {
    "efu.cpp": "76e0d9c56a8e08c95f8d837fbe8c98386329e820",
    "efu.expected": "51bc7235260d18aa6963991f8ff9f154ac4a3a2b",
}
LATENCIES = {
    "EATAN": 54, "EATANxy": 54, "EATANxz": 54, "EEXP": 44,
    "ELENG": 18, "ERCPR": 12, "ERLENG": 24, "ERSADD": 18,
    "ERSQRT": 18, "ESADD": 11, "ESIN": 29, "ESQRT": 12, "ESUM": 12,
}


def pinned_text(root, name, blobs=BLOBS):
    relative = "tests/vu/lower/" + name
    if (root / ".git").exists():
        # Use repository objects rather than checkout bytes, which can
        # undergo Windows CRLF conversion. Authenticate the actual HEAD.
        revision = subprocess.check_output(
            ["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
        if revision != REVISION:
            raise ValueError(f"Unexpected historical revision: {revision}")
        data = subprocess.check_output(
            ["git", "-C", str(root), "show", f"HEAD:{relative}"])
    else:
        data = (root / relative).read_bytes()
    identity = hashlib.sha1(b"blob " + str(len(data)).encode("ascii") + b"\0" + data).hexdigest()
    if identity != blobs[name]:
        raise ValueError(f"{name}: unexpected Git blob {identity}")
    return data.decode("utf-8")


def cases_from(source, transcript):
    vectors = {}
    for match in re.finditer(r"\bC_([A-Z0-9_]+)\[4\]\s*=\s*\{([^}]+)\}", source):
        key, fields = match.groups()
        words = re.findall(r"0x([0-9a-fA-F]{8})", fields)
        if key in vectors or len(words) != 4:
            raise ValueError(f"invalid vector {key}")
        vectors[key] = tuple(int(word, 16) for word in words)
    cases = {}
    for match in re.finditer(r"^\s+(E\w+)\s+CVF_([A-Z0-9_]+):\s+([0-9a-fA-F]{8})/",
                             transcript, re.MULTILINE):
        op, key, expected = match.groups()
        if op not in LATENCIES or key not in vectors or (op, key) in cases:
            raise ValueError(f"invalid case {op}/{key}")
        cases[op, key] = (vectors[key], int(expected, 16))
    if len(vectors) != 16 or set(cases) != {(op, key) for op in LATENCIES for key in vectors}:
        raise ValueError("expected exactly 13 x 16 unique cases")
    return cases


def invoke(probe, payload, check=True, observed=False, integrated=False):
    command = [str(probe.resolve())] + (["--integrated"] if integrated else ["--observed"] if observed else [])
    return subprocess.run(command, input=payload, text=True,
                          capture_output=True, timeout=60, check=check)


def self_test(probe):
    run = invoke(probe, "ESUM 2 3f800000 40000000 40400000 40800000\n"
                        "ELENG 0 40400000 40800000 00000000 3f800000\n")
    if run.stdout.splitlines() != ["41200000 12 1", "40a00000 18 1"]:
        raise ValueError(f"unexpected native response: {run.stdout!r}")
    integrated = invoke(probe, "ESUM 2 3f800000 40000000 40400000 40800000\n"
                               "ELENG 0 40400000 40800000 00000000 3f800000\n",
                        integrated=True)
    if integrated.stdout.splitlines() != ["41200000 12 1", "40a00000 18 1"]:
        raise ValueError(f"unexpected integrated response: {integrated.stdout!r}")
    for bad in ("BAD 0 0 0 0 0", "ESUM 4 0 0 0 0", "ESUM 0 100000000 0 0 0",
                "ESUM 0 -1 0 0 0", "ESUM 0 0 0 0", "ESUM 0 0 0 0 0 extra"):
        if invoke(probe, bad + "\n", check=False).returncode == 0:
            raise ValueError(f"accepted malformed request: {bad}")


def compare(probe, cases, observed=False, integrated=False):
    payload = "".join(f"{op} 2 " + " ".join(f"{word:08x}" for word in words) + "\n"
                      for (op, _), (words, _) in cases.items())
    rows = invoke(probe, payload, observed=observed, integrated=integrated).stdout.splitlines()
    if len(rows) != len(cases):
        raise ValueError("wrong number of native output rows")
    counts = {op: [0, 0] for op in LATENCIES}
    timing_errors = 0
    for ((op, key), (_, expected)), row in zip(cases.items(), rows, strict=True):
        if not re.fullmatch(r"[0-9a-fA-F]{8} [0-9]+ [01]", row):
            raise ValueError(f"malformed native response: {row!r}")
        raw, cycles, domain = row.split()
        actual = int(raw, 16)
        counts[op][1] += 1
        if actual == expected:
            counts[op][0] += 1
        else:
            print(f"DIFF {op}/{key}: actual={actual:08x} expected={expected:08x} domain={domain}")
        if int(cycles) != LATENCIES[op]:
            timing_errors += 1
            print(f"LATENCY {op}/{key}: actual={cycles} nominal={LATENCIES[op]}")
    for op, (matches, total) in counts.items():
        print(f"{op}: {matches}/{total}")
    matches = sum(count[0] for count in counts.values())
    print(f"Exact words: {matches}/{len(cases)}; nominal-latency differences: {timing_errors}")
    return matches == len(cases), timing_errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", type=pathlib.Path, required=True)
    parser.add_argument("--reference-root", type=pathlib.Path)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--report-only", action="store_true")
    parser.add_argument("--observed", action="store_true", help="Select source-observed arithmetic model")
    parser.add_argument("--integrated", action="store_true", help="Execute encoded EFU/WAITP/MFP sequence")
    args = parser.parse_args()
    try:
        self_test(args.probe)
        if args.self_test:
            return 0
        if args.reference_root is None:
            parser.error("--reference-root is required for historical comparison")
        cases = cases_from(pinned_text(args.reference_root, "efu.cpp"),
                           pinned_text(args.reference_root, "efu.expected"))
        exact, timing_errors = compare(args.probe, cases, args.observed, args.integrated)
        return 0 if not timing_errors and (exact or args.report_only) else 1
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        parser.exit(2, f"EFU validation error: {exc}\n")


if __name__ == "__main__":
    raise SystemExit(main())
