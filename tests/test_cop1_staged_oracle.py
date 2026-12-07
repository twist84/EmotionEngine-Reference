"""Exact rational staged/fused discriminators; not a hardware oracle."""
from fractions import Fraction
from math import isqrt
import subprocess
import sys

from test_cop1_exact_oracle import EDGES, MASK, MAX, SIGN, floor_log2, number, pack, power, sqrt_word

OPS = {"madd": 28, "msub": 29, "madda": 30, "msuba": 31, "rsqrt": 22}


def flags(prior, affected, raised, sticky=0):
    return (((prior & ~affected) | raised | (raised >> 11) | sticky)
            & 0x0083c078) | 0x01000001


def staged(op, a, b, acc, prior, latch):
    x, y, z = number(a), number(b), number(acc)
    if op == "rsqrt":
        if not y:
            bits, cause = (a & SIGN) | MAX, 0x10000
        else:
            bits, _ = pack(x / number(sqrt_word(y)), bool(a & SIGN))
            cause = 0x20000 if y < 0 else 0
        return bits, flags(prior, 0x30000, cause), acc, latch
    subtract = op in ("msub", "msuba")
    product, product_cause = pack(x * (-y if subtract else y),
                                  bool((a ^ b) & SIGN) != subtract)
    overflow = latch == 2 or (latch == 0 and (acc & MAX) == MAX)
    if product_cause == 0x8000:
        bits, cause = product, product_cause
    elif overflow:
        bits, cause = acc, 0x8000
    else:
        bits, cause = pack(z + number(product), bool(acc & product & SIGN))
    fcr = flags(prior, 0xc000, cause, (product_cause & 0x4000) >> 11)
    if op.endswith("a"):
        return bits, fcr, bits, (2 if cause & 0x8000 else 1) if latch else 0
    return bits, fcr, acc, latch


def ideal_rsqrt(a, b):
    """Truncate exact |a|/sqrt(|b|) directly using its rational square."""
    x, y = number(a), number(b)
    if not y:
        return None
    if not x:
        return a & SIGN
    squared = x * x / abs(y)
    exponent = floor_log2(squared) // 2
    if exponent < -126:
        return a & SIGN
    if exponent > 128:
        return (a & SIGN) | MAX
    scaled = squared / power(2 * (exponent - 23))
    significand = isqrt(scaled.numerator // scaled.denominator)
    return (a & SIGN) | ((exponent + 127) << 23) | (significand - 0x800000)


def ideal_fused(op, a, b, acc):
    product = number(a) * number(b)
    subtract = op in ("msub", "msuba")
    if subtract:
        product = -product
    negative_zero = bool(acc & SIGN) and (bool((a ^ b) & SIGN) != subtract)
    return pack(number(acc) + product, negative_zero)[0]


def corpus():
    seed = 0x32c691f7

    def next_word():
        nonlocal seed
        seed ^= (seed << 13) & MASK
        seed ^= seed >> 17
        seed ^= (seed << 5) & MASK
        return seed

    triples = [(a, b, EDGES[(i+j) % len(EDGES)])
               for i, a in enumerate(EDGES) for j, b in enumerate(EDGES)]
    triples += [(next_word(), next_word(), next_word()) for _ in range(4096)]
    for op, function in OPS.items():
        for i, (a, b, acc) in enumerate(triples):
            raw = i % 512
            prior = 0x01000001 | ((raw & 15) << 3) | ((raw & 0xf0) << 10) | ((raw & 0x100) << 15)
            fd = 0 if op in ("madda", "msuba") else i % 4
            word = 0x46020800 | (fd << 6) | function
            # Two identical raw maximum words can carry different state.
            if op == "rsqrt":
                yield op, word, a, b, acc, prior, 1
            else:
                yield op, word, a, b, acc, prior, 0
                yield op, word, a, b, acc, prior, 1
                yield op, word, a, b, MAX | (acc & SIGN), prior, 2


def main(probe):
    assert staged("rsqrt", 0x3f800000, 0x41c80000, 0, 0, 1)[0] == 0x3e4ccccc
    assert staged("madd", 0x3f800000, 0x3f800000, MASK, 0, 0)[0] == MASK
    assert staged("madd", 0x3f800000, 0x3f800000, MASK, 0, 1)[0] == 0xfffffffe
    assert staged("madd", 0x00800000, 0x3f000000, 0, 0, 1)[1] & 8
    assert staged("madda", MAX, MAX, MASK, 0, 2)[2:] == (MAX, 2)
    cases = list(corpus())
    payload = "".join(" ".join(f"{x:08x}" for x in case[1:]) + "\n" for case in cases)
    run = subprocess.run([probe], input=payload, text=True, capture_output=True, timeout=60)
    assert run.returncode == 0, (run.returncode, run.stderr)
    rows = run.stdout.splitlines()
    assert len(rows) == len(cases)
    counts = {op: [0, 0, 0, 0, 0, 0, 0] for op in OPS}
    first = {}
    discriminator = {}
    for case, row in zip(cases, rows, strict=True):
        op, word, a, b, acc, prior, latch = case
        fields = row.split()
        assert len(fields) == 4 and all(len(field) == 8 for field in fields), row
        actual = tuple(int(field, 16) for field in fields)
        want = staged(op, a, b, acc, prior, latch)
        c = counts[op]
        c[0] += 1
        for i in range(4):
            c[i+1] += actual[i] != want[i]
        if actual != want and op not in first:
            first[op] = (case, want, actual)
        # Explicit non-overflow ACC only, and nonzero-root RSQRT only.
        # Direct mathematical alternatives are NOT hardware expectations.
        ideal = ideal_rsqrt(a, b) if op == "rsqrt" else (
            ideal_fused(op, a, b, acc) if latch == 1 else None)
        if ideal is not None:
            c[5] += 1
            c[6] += ideal != want[0]
            if ideal != want[0] and op not in discriminator:
                discriminator[op] = (case, want[0], ideal)
    for op, (n, words, fcr, accs, latches, compared, different) in counts.items():
        print(f"{op}: cases={n} word_mismatches={words} flag_mismatches={fcr} "
              f"acc_mismatches={accs} latch_mismatches={latches} "
              f"ideal_comparisons={compared} ideal_differences={different}")
    for op, witness in discriminator.items():
        print(op, "first mathematical discriminator", witness)
    for op, witness in first.items():
        print(op, "first contract disagreement", witness)
    assert not first, first
    assert all(c[6] for c in counts.values())
    for bad in ("", "460208dc 00000000 00000000\n",
                "460208dc 00000000 00000000 00000000 00000000 00000002\n",
                "460208dc 00000000 00000000 00000000 00000000 00000003\n"):
        rejected = subprocess.run([probe], input=bad, text=True, capture_output=True, timeout=10)
        assert rejected.returncode != 0 and not rejected.stdout


if __name__ == "__main__":
    main(sys.argv[1])
