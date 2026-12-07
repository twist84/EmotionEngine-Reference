"""Independent exact rational baseline, not a physical EE FPU oracle."""
from fractions import Fraction
from math import isqrt
import subprocess
import sys

SIGN = 0x80000000
MAX = 0x7fffffff
MASK = 0xffffffff
OPS = {"add": 0, "sub": 1, "mul": 2, "div": 3, "sqrt": 4,
       "adda": 24, "suba": 25, "mula": 26, "cvt_w_s": 36, "cvt_s_w": 32}
EDGES = (0, SIGN, 1, 0x807fffff, 0x00800000, 0x00800001,
         0x3f7fffff, 0x3f800000, 0x3f800001, 0xbf800000,
         0x40000000, 0xc0000000, 0x7f000001, 0xff000001, MAX, MASK)


def power(n):
    return Fraction(1 << n) if n >= 0 else Fraction(1, 1 << -n)


def number(raw):
    exponent = (raw >> 23) & 255
    value = Fraction(0) if not exponent else (
        Fraction((raw & 0x7fffff) + 0x800000) * power(exponent - 150))
    return -value if raw & SIGN else value


def floor_log2(value):
    n = value.numerator.bit_length() - value.denominator.bit_length()
    return n - int(value < power(n))


def pack(value, negative_zero=False):
    sign = SIGN if value < 0 or (not value and negative_zero) else 0
    magnitude = abs(value)
    if not magnitude:
        return sign, 0
    exponent = floor_log2(magnitude)
    if exponent < -126:
        return sign, 0x4000
    if exponent > 128:
        return sign | MAX, 0x8000
    significand = int(magnitude / power(exponent - 23))
    return sign | ((exponent + 127) << 23) | (significand - 0x800000), 0


def sqrt_word(value):
    if not value:
        return 0
    magnitude = abs(value)
    exponent = floor_log2(magnitude) // 2
    scaled = magnitude / power(2 * (exponent - 23))
    low = isqrt(scaled.numerator // scaled.denominator)
    # Compare the exact square of the midpoint; no host float rounding.
    if scaled > Fraction((2 * low + 1) ** 2, 4):
        low += 1
    return pack(Fraction(low) * power(exponent - 23))[0]


def expected(op, a, b, prior):
    x, y = number(a), number(b)
    sa, sb = bool(a & SIGN), bool(b & SIGN)
    affected, raised = 0xc000, 0
    if op in ("add", "adda", "sub", "suba"):
        if op in ("sub", "suba"):
            y, sb = -y, not sb
        bits, raised = pack(x + y, sa and sb)
    elif op in ("mul", "mula"):
        bits, raised = pack(x * y, sa != sb)
    elif op == "div":
        affected = 0x30000
        if y:
            bits, _ = pack(x / y, sa != sb)
        else:
            bits = MAX | (SIGN if sa != sb else 0)
            raised = 0x10000 if x else 0x20000
    elif op == "sqrt":
        affected = 0x30000
        bits = sqrt_word(x)
        # Historical mathematical candidate gives +0 for negative zero.
        # This is not the primary negative-zero architectural claim.
        raised = 0x20000 if x < 0 else 0
    elif op == "cvt_w_s":
        affected = 0
        bits = max(-(1 << 31), min((1 << 31) - 1, int(x))) & MASK
    elif op == "cvt_s_w":
        affected = 0
        bits, _ = pack(Fraction(a - (1 << 32) if sa else a))
    else:
        raise ValueError(op)
    flags = ((prior & ~affected) | raised | (raised >> 11)) & 0x0083c078
    return bits, flags | 0x01000001


def encoded(op, destination):
    function = OPS[op]
    fmt = 0x46800000 if op == "cvt_s_w" else 0x46000000
    fs, ft = (0, 2) if op == "sqrt" else (
        (1, 0) if op.startswith("cvt_") else (1, 2))
    fd = 0 if op in ("adda", "suba", "mula") else destination
    return fmt | (ft << 16) | (fs << 11) | (fd << 6) | function


def corpus():
    seed = 0x986ba12f

    def next_word():
        nonlocal seed
        seed ^= (seed << 13) & MASK
        seed ^= seed >> 17
        seed ^= (seed << 5) & MASK
        return seed

    pairs = [(a, b) for a in EDGES for b in EDGES]
    pairs += [(next_word(), next_word()) for _ in range(4096)]
    for op in OPS:
        for i, (a, b) in enumerate(pairs):
            raw = i % 512
            flags = 0x01000001 | ((raw & 15) << 3) | (
                (raw & 0xf0) << 10) | ((raw & 0x100) << 15)
            yield op, a, b, flags, encoded(op, i % 4)


def main(probe):
    # Hand-derived independent calibration, including exponent 255,
    # signed zero, truncation after a tiny borrow and integer endpoints.
    assert expected("sub", 0x3f800000, 0x00800000, 0)[0] == 0x3f7fffff
    assert expected("mul", MAX, 0x40000000, 0) == (MAX, 0x01008011)
    assert expected("div", SIGN, 0, 0) == (MASK, 0x01020041)
    assert expected("sqrt", 0x40000000, 0, 0)[0] == 0x3fb504f3
    assert expected("cvt_s_w", 0x7fffffff, 0, 0)[0] == 0x4effffff
    assert expected("cvt_w_s", 0xcf000000, 0, 0)[0] == SIGN
    cases = list(corpus())
    payload = "".join(f"{word:08x} {a:08x} {b:08x} {flags:08x}\n"
                      for _, a, b, flags, word in cases)
    run = subprocess.run([probe], input=payload, text=True, capture_output=True, timeout=60)
    assert run.returncode == 0, (run.returncode, run.stderr)
    rows = run.stdout.splitlines()
    assert len(rows) == len(cases), (len(rows), len(cases))
    counts = {op: [0, 0, 0] for op in OPS}
    first = {}
    for (op, a, b, flags, word), row in zip(cases, rows, strict=True):
        fields = row.split()
        assert len(fields) == 2 and all(len(x) == 8 for x in fields), row
        actual = tuple(int(x, 16) for x in fields)
        want = expected(op, a, b, flags)
        c = counts[op]
        c[0] += 1
        c[1] += actual[0] != want[0]
        c[2] += actual[1] != want[1]
        if actual != want and op not in first:
            first[op] = (word, a, b, flags, want, actual)
    for op, (total, words, flags) in counts.items():
        print(f"{op}: cases={total} word_mismatches={words} flag_mismatches={flags}")
    for op, witness in first.items():
        print(op, "first disagreement", witness)
    # Mathematical candidate contract only. If differences occur, retain
    # their witnesses and investigate; do not change hardware claims.
    assert not first, first
    for malformed in ("", "00000000 00000000 00000000 00000000\n",
                      "460208c0 00000000 00000000\n",
                      "460208c0 zzzzzzzz 00000000 00000000\n"):
        rejected = subprocess.run([probe], input=malformed, text=True,
                                  capture_output=True, timeout=10)
        assert rejected.returncode != 0 and not rejected.stdout


if __name__ == "__main__":
    main(sys.argv[1])
