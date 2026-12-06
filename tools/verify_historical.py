"""Re-evaluate selected historical transcripts from an explicit pinned checkout.

No upstream bytes are distributed, fetched, executed or rewritten by this tool.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path


INDEX = Path(__file__).resolve().parents[1] / "data/validation/ps2autotests-index.json"


def git_blob_sha1(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode("ascii") + b"\0" + data).hexdigest()


def exact_scaled(bits):
    exponent = (bits >> 23) & 255
    if exponent == 0:
        return 0
    magnitude = ((bits & 0x7fffff) | 0x800000) << (exponent - 1)
    return -magnitude if bits >> 31 else magnitude


def cvt_w(bits):
    magnitude = abs(exact_scaled(bits)) >> 149
    value = -magnitude if bits >> 31 else magnitude
    return min(0x7fffffff, max(-0x80000000, value)) & 0xffffffff


def compare(op, a, b):
    a, b = exact_scaled(a), exact_scaled(b)
    return {"eq": a == b, "f": False, "le": a <= b, "lt": a < b}[op]


def conversion_cases(text):
    for a, b in re.findall(r"^\s+cvt\.w\.s ([0-9a-f]{8})/[^:\n]+: ([0-9a-f]{8})/", text, re.M):
        yield cvt_w(int(a, 16)), int(b, 16)


def comparison_cases(text):
    for op, a, b, out in re.findall(
            r"^\s+(eq|f|le|lt) ([0-9a-f]{8})/[^,\n]+, ([0-9a-f]{8})/[^:\n]+: (true|false)$", text, re.M):
        yield compare(op, int(a, 16), int(b, 16)), out == "true"


def stmod_value(mode, masked, cycle, lane):
    prior = 4096
    for i in range(cycle):
        if masked and i == lane:
            continue
        data = 4 * i + lane
        if mode == 2:
            prior += data
        elif mode == 3:
            prior = data
    if cycle == 4 or (masked and cycle == lane):
        return prior
    data = 4 * cycle + lane
    return prior + data if mode in (1, 2) else data


def stmod_cases(text):
    mode = None
    masked = False
    for line in text.splitlines():
        heading = re.fullmatch(r"(normal|offset|difference|mode 3) \((no mask|mask diagonal)\):", line)
        if heading:
            mode = ["normal", "offset", "difference", "mode 3"].index(heading[1])
            masked = heading[2] == "mask diagonal"
            continue
        row = re.fullmatch(r"\s+(vumem\(([0-9a-f]{2})\)|row): ((?:[0-9a-f]{8} - ){3}[0-9a-f]{8})", line)
        if row:
            if mode is None:
                raise ValueError("STMOD row without heading")
            cycle = 4 if row[1] == "row" else int(row[2], 16) // 16
            for lane, word in enumerate(row[3].split(" - ")):
                yield stmod_value(mode, masked, cycle, lane), int(word, 16)
        mode_row = re.fullmatch(r"\s+mode: ([0-9a-f]{8})", line)
        if mode_row:
            yield mode, int(mode_row[1], 16)


def self_test():
    assert git_blob_sha1(b"") == "e69de29bb2d1d6434b8b29ae775ad8c2e48c5391"
    assert cvt_w(0xbfc00000) == 0xffffffff
    assert cvt_w(0x4f000000) == 0x7fffffff
    assert cvt_w(0xcf000000) == 0x80000000
    assert compare("eq", 0x80000001, 0)
    assert compare("lt", 0xffffffff, 0xff800000)
    assert not compare("f", 0, 0)
    assert list(conversion_cases("  cvt.w.s 3f800000/+1: 00000001/x\n")) == [(1, 1)]
    assert list(comparison_cases("  eq 00000000/0, 80000000/0: true\n")) == [(True, True)]
    assert stmod_value(2, True, 4, 0) == 4096 + 4 + 8 + 12
    assert stmod_value(3, True, 4, 3) == 11
    assert list(stmod_cases("normal (no mask):\n  vumem(00): 00000000 - 00000001 - 00000002 - 00000003\n")) == list(zip(range(4), range(4)))


def verify(root):
    index = json.loads(INDEX.read_text(encoding="utf-8"))
    records = {entry["id"]: entry for entry in index["records"]}
    checks = (("cpu/ee_fpu/convert", conversion_cases, 21),
              ("cpu/ee_fpu/compare", comparison_cases, 92),
              ("dma/vif/stmod", stmod_cases, 336))
    for identifier, evaluate, expected_count in checks:
        entry = records[identifier]["expected"]
        data = (root / entry["path"]).read_bytes()
        if git_blob_sha1(data) != entry["git_blob_sha1"]:
            raise ValueError(f"{identifier}: pinned transcript identity mismatch")
        cases = list(evaluate(data.decode("ascii")))
        mismatches = sum(actual != recorded for actual, recorded in cases)
        if len(cases) != expected_count or mismatches:
            raise ValueError(f"{identifier}: {len(cases)} cases, {mismatches} mismatches; expected {expected_count}")
        print(f"{identifier}: {len(cases)}/{expected_count} historical values matched")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout", type=Path, nargs="?")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if not args.self_test and args.checkout is None:
        parser.error("provide a pinned checkout or --self-test")
    if args.self_test:
        self_test()
        print("Historical checker synthetic self-test: OK")
    if args.checkout is not None:
        verify(args.checkout)


if __name__ == "__main__":
    main()
