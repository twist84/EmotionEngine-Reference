"""Re-evaluate selected historical transcripts from an explicit pinned checkout.

No upstream bytes are distributed, fetched, executed or rewritten by this tool.
"""
import argparse
import hashlib
import json
import re
import subprocess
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


def pack_truncated(value, exponent, negative=False):
    magnitude = abs(value)
    sign = 0x80000000 if negative else 0
    if magnitude == 0:
        return sign, False
    high = magnitude.bit_length() - 1
    exp = exponent + high + 127
    if exp < 1:
        return sign, False
    if exp > 255:
        return sign | 0x7fffffff, True
    mantissa = magnitude >> (high - 23) if high >= 23 else magnitude << (23 - high)
    return sign | (exp << 23) | (mantissa & 0x7fffff), False


def candidate_add(a, b):
    value = exact_scaled(a) + exact_scaled(b)
    negative = value < 0 or (value == 0 and (a & b & 0x80000000) != 0)
    return pack_truncated(value, -149, negative)[0]


def candidate_mul(a, b):
    return pack_truncated(exact_scaled(a) * exact_scaled(b), -298, (a ^ b) >> 31)


def candidate_div(a, b):
    x, y = exact_scaled(a), exact_scaled(b)
    sign = (a ^ b) >> 31
    if not y:
        return (sign << 31) | 0x7fffffff
    return pack_truncated((abs(x) << 64) // abs(y), -64, sign)[0]


def candidate_root(a):
    from math import isqrt
    exponent = (a >> 23) & 255
    if not exponent:
        return 0
    unbiased = exponent - 127
    odd = unbiased % 2
    radicand = ((a & 0x7fffff) | 0x800000) << (23 + odd)
    root = isqrt(radicand)
    if radicand - root * root > root:
        root += 1
    return pack_truncated(root, (unbiased - odd) // 2 - 23)[0]


def candidate_value(op, a, b=0):
    if op == "abs":
        return a & 0x7fffffff
    if op == "mov":
        return a
    if op == "neg":
        return a ^ 0x80000000
    if op in ("min", "max"):
        def key(v):
            return (~v & 0xffffffff) if v >> 31 else v ^ 0x80000000
        return (min if op == "min" else max)((a, b), key=key)
    if op in ("add", "adda"):
        return candidate_add(a, b)
    if op in ("sub", "suba"):
        return candidate_add(a, b ^ 0x80000000)
    if op in ("mul", "mula"):
        return candidate_mul(a, b)[0]
    if op == "div":
        return candidate_div(a, b)
    if op == "cvt.s.w":
        value = a - (1 << 32) if a >> 31 else a
        return pack_truncated(value, 0, value < 0)[0]
    if op == "sqrt":
        return candidate_root(a)
    if op == "rsqrt":
        return candidate_div(a, candidate_root(b))
    raise ValueError(f"unsupported op {op}")


def arithmetic_cases(text, operations):
    pattern = r"^\s+(\S+) ([0-9a-f]{8})/[^,:\n]+(?:, ([0-9a-f]{8})/[^:\n]+)?: ([0-9a-f]{8})/"
    for op, a, b, result in re.findall(pattern, text, re.M):
        if op in operations:
            yield candidate_value(op, int(a, 16), int(b or "0", 16)), int(result, 16)


def accumulator_cases(text):
    pattern = r"^\s+(madd|madda|msub|msuba) \(([0-9a-f]{8})/[^)\n]+\) ([0-9a-f]{8})/[^,\n]+, ([0-9a-f]{8})/[^:\n]+: ([0-9a-f]{8})/"
    for op, acc, a, b, result in re.findall(pattern, text, re.M):
        acc, a, b = int(acc, 16), int(a, 16), int(b, 16)
        if op.startswith("msub"):
            b ^= 0x80000000
        product, overflow = candidate_mul(a, b)
        actual = product if overflow else acc if (acc & 0x7fffffff) == 0x7fffffff else candidate_add(acc, product)
        yield actual, int(result, 16)


def root_cases(text):
    # Preserve the specific known one-ULP RSQRT mismatch. A new mismatch
    # or a changed expected word is an error, not a widened tolerance.
    cases = list(arithmetic_cases(text, ("sqrt", "rsqrt")))
    mismatches = [(a, b) for a, b in cases if a != b]
    if mismatches != [(0x3e4ccccc, 0x3e4ccccd)]:
        raise ValueError(f"unexpected root candidate discrepancy: {mismatches}")
    return cases


def vu_integer_cases(text, micro):
    symbols = {"ZERO": 0, "ONE": 1, "NEGONE": 0xffff, "S16_MAX": 0x7fff,
               "S16_MIN": 0x8000, "S32_MAX": 0xffff, "S32_MIN": 0,
               "S64_MAX": 0xffff, "S64_MIN": 0, "GARBAGE1": 0x1337,
               "GARBAGE2": 0xbeef}

    def value(token, immediate):
        if token.startswith("CVI_"):
            return symbols[token[4:]]
        n = int(token)
        if micro and not immediate and n & 0x8000 and n != 0x8000:
            return -(n & 0x7fff)
        return n

    pattern = r"^\s+(v?i\w+) ([^,\n]+), ([^:\n]+): ([0-9a-f]{4}) \(no flag changes\)$"
    for op, a, b, result in re.findall(pattern, text, re.M):
        op = op.removeprefix("v")
        x = value(a, False)
        y = value(b, op in ("iaddi", "iaddiu", "isubiu"))
        actual = x & y if op == "iand" else x | y if op == "ior" else x - y if op.startswith("isub") else x + y
        yield actual & 0xffff, int(result, 16)
    for result in re.findall(r"^\s+v?i\w+ -> \$0: ([0-9a-f]{4})$", text, re.M):
        yield 0, int(result, 16)


def vu_random_cases(text):
    seeds = (0x01234567, 0x89abcdef, 0xfedcba98, 0x76543210)
    values = [s & 0x7fffff for s in seeds]
    state = 0
    for seed in seeds:
        state ^= seed & 0x7fffff
        values.append(state)
    for seed in (0x3f800000, 0x3fffffff, 0, 0xffffffff, *seeds):
        state = seed & 0x7fffff
        for _ in range(4):
            state = ((state << 1) | (((state >> 22) ^ (state >> 4)) & 1)) & 0x7fffff
            values.append(state)
    expected = [0x3f800000 | v for v in values for _ in range(4)]
    recorded = [int(v, 16) for v in re.findall(r"([0-9a-f]{8})/", text)]
    if len(recorded) != len(expected):
        raise ValueError("unexpected random transcript size")
    return zip(expected, recorded)


def vu_clip_cases(text):
    pos = (2, 2, 2)
    neg = (-2, -2, -2)
    half_pos = (2, -2, 2)
    half_neg = (-2, 2, -2)
    zero = (0, 0, 0)
    extreme = 1 << 128

    def clip(v, w):
        return sum((1 if a > abs(w) else 2 if a < -abs(w) else 0) << (2 * i)
                   for i, a in enumerate(v))

    basic = [(pos, -1), (neg, -1), (half_pos, -1), (half_neg, -1),
             (half_neg, 0), (half_neg, 0), (zero, 0), (zero, 0),
             (pos, 2), (half_neg, 2), ((-extreme,) * 3, 0),
             ((extreme,) * 3, 0), (zero, -extreme), (zero, extreme)]

    def delayed(sequence, reads):
        history = [0] * 4
        for v in sequence:
            history.append(((history[-1] << 6) | clip(v, 1)) & 0xffffff)
        return [history[min(i, len(history) - 1)] & 0xfff for i in reads]

    sequence = [pos, neg, half_pos, half_neg]
    expected = [clip(v, w) for v, w in basic]
    expected += delayed(sequence, range(10))
    expected += delayed([v for v in sequence for _ in range(2)], (5, 7, 9, 11))
    recorded = [int(v, 16) for v in re.findall(r"(?:-> |^)([0-9a-f]{4})$", text, re.M)]
    if len(recorded) != len(expected):
        raise ValueError("unexpected CLIP transcript size")
    return zip(expected, recorded)


def self_test():
    assert list(vu_integer_cases("  iadd 65535, 1: 8002 (no flag changes)\n", True)) == [(0x8002, 0x8002)]
    assert candidate_value("cvt.s.w", 0x7fffffff) == 0x4effffff
    assert candidate_value("sub", 0x3f800000, 0x00800000) == 0x3f7fffff
    assert candidate_value("sqrt", 0x7fffffff) == 0x5fb504f3
    assert candidate_value("rsqrt", 0x3f800000, 0x41c80000) == 0x3e4ccccc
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


def verify_inventory(root, index):
    """Authenticate every indexed object and the complete expected-file set.

    Read tree metadata only; never execute or redistribute upstream binaries.
    """
    head = subprocess.check_output(
        ["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    if head != index["revision"]:
        raise ValueError(f"unexpected historical revision: {head}")
    raw = subprocess.check_output(["git", "-C", str(root), "ls-tree", "-r", "-z", "HEAD"])
    tree = {}
    for entry in raw.split(b"\0"):
        if not entry:
            continue
        metadata, path = entry.split(b"\t", 1)
        _, kind, identity = metadata.decode("ascii").split()
        if kind == "blob":
            tree[path.decode("utf-8")] = identity
    expected = {name for name in tree if name.startswith("tests/") and name.endswith(".expected")}
    indexed = {entry["expected"]["path"] for entry in index["records"]}
    if expected != indexed or len(indexed) != len(index["records"]):
        raise ValueError(f"historical inventory mismatch: missing={sorted(expected-indexed)}, extra={sorted(indexed-expected)}")
    for entry in index["records"]:
        for field in ("source", "expected", "executable"):
            item = entry[field]
            if tree.get(item["path"]) != item["git_blob_sha1"]:
                raise ValueError(f"historical object mismatch: {item['path']}")
    print(f"Authenticated {len(indexed)} transcript identities and {3 * len(indexed)} indexed object references")


def verify(root):
    index = json.loads(INDEX.read_text(encoding="utf-8"))
    git_checkout = (root / ".git").exists()
    if git_checkout:
        verify_inventory(root, index)
    records = {entry["id"]: entry for entry in index["records"]}
    checks = (("cpu/ee_fpu/convert", conversion_cases, 21, 0),
              ("cpu/ee_fpu/compare", comparison_cases, 92, 0),
              ("dma/vif/stmod", stmod_cases, 336, 0),
              ("cpu/ee_fpu/convert", lambda t: arithmetic_cases(t, ("cvt.s.w",)), 21, 0),
              ("cpu/ee_fpu/arithmetic", lambda t: arithmetic_cases(t, ("abs", "mov", "neg", "min", "max",
                                                                      "add", "sub", "adda", "suba")), 141, 0),
              ("cpu/ee_fpu/muldiv", lambda t: arithmetic_cases(t, ("mul", "mula", "div")), 57, 0),
              ("cpu/ee_fpu/muldiv", accumulator_cases, 128, 0),
              ("cpu/ee_fpu/sqrt", root_cases, 32, 1),
              ("vu/lower/integer", lambda t: vu_integer_cases(t, True), 151, 0),
              ("cpu/vu0_macro/integer", lambda t: vu_integer_cases(t, False), 106, 0),
              ("vu/lower/random", vu_random_cases, 160, 0),
              ("vu/upper/clip", vu_clip_cases, 28, 0))
    total = matched = 0
    for identifier, evaluate, expected_count, known_mismatches in checks:
        entry = records[identifier]["expected"]
        data = (subprocess.check_output(["git", "-C", str(root), "show", f"HEAD:{entry['path']}"])
                if git_checkout else (root / entry["path"]).read_bytes())
        if git_blob_sha1(data) != entry["git_blob_sha1"]:
            raise ValueError(f"{identifier}: pinned transcript identity mismatch")
        cases = list(evaluate(data.decode("ascii")))
        mismatches = sum(actual != recorded for actual, recorded in cases)
        if len(cases) != expected_count or mismatches != known_mismatches:
            raise ValueError(f"{identifier}: {len(cases)} cases, {mismatches} mismatches; expected {expected_count}")
        total += len(cases)
        matched += len(cases) - mismatches
        print(f"{identifier}: {len(cases) - mismatches}/{expected_count} historical values matched; {mismatches} known mismatches")
    if (matched, total) != (1272, 1273):
        raise ValueError(f"unexpected combined historical counts: {matched}/{total}")
    print(f"Combined independent offline comparison: {matched}/{total}; exact known RSQRT discrepancy retained")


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
