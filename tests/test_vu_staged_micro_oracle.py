"""Independent exact rational staged FMAC and Q publication comparison."""
import subprocess
import sys

from test_cop1_exact_oracle import EDGES, MASK, MAX, SIGN, number, pack, sqrt_word
from test_vu_exact_micro_oracle import VF0, ARITH_LAYOUTS, PRIOR_MAC, PRIOR_STATUS

OPS = (("madd", 0x29), ("msub", 0x2d), ("madda", 0x2bd),
       ("msuba", 0x2fd), ("mula", 0x2be), ("opmula", 0x2fe), ("opmsub", 0x2e))
ACC = ("madda", "msuba", "mula", "opmula")
FDIV = (("div", 0x800003bc), ("sqrt", 0x800003bd), ("rsqrt", 0x800003be))
Q = 0x11223344


def flags(word, cause):
    return int(not number(word)) | (2 if word & SIGN else 0) | (
        4 if cause == 0x4000 else 8 if cause == 0x8000 else 0)


def staged(name, a, b, acc):
    product, cause = pack(number(a) * number(b), bool((a ^ b) & SIGN))
    if name in ("mula", "opmula"):
        return product, flags(product, cause), 0
    pflags = flags(product, cause)
    if name in ("msub", "msuba", "opmsub"):
        product ^= SIGN
    result, cause = pack(number(acc) + number(product), bool(acc & product & SIGN))
    return result, flags(result, cause), pflags


def vector_expected(name, mask, layout, vectors, acc):
    fs, ft, fd = layout
    regs = (VF0, *vectors)
    destination = 3 if name in ACC else fd
    vf, out_acc = list(regs[destination]), list(acc)
    mac = summary = products = 0
    for lane in range(4):
        bit = 8 >> lane
        if not mask & bit:
            continue
        s, t = ((lane+1) % 3, (lane+2) % 3) if name.startswith("opm") else (lane, lane)
        result, final, product = staged(name, regs[fs][s], regs[ft][t], acc[lane])
        if name in ACC:
            out_acc[lane] = result
        elif fd:
            vf[lane] = result
        summary |= final
        products |= product
        for group in range(4):
            if final & (1 << group):
                mac |= bit << (4*group)
    status = (PRIOR_STATUS & 0xff0) | summary | ((summary | products) << 6)
    return (*vf, *out_acc, mac, status, Q)


def scalar_expected(name, a, b):
    x, y = number(a), number(b)
    invalid = zero = False
    if name == "sqrt":
        result = sqrt_word(y)
        invalid = y < 0
    elif not y:
        sign = (a ^ b) & SIGN if name == "div" else a & SIGN
        result = sign | MAX
        invalid, zero = not x, bool(x)
    else:
        divisor = number(sqrt_word(y)) if name == "rsqrt" else y
        sign = bool(a & SIGN) != (bool(b & SIGN) if name == "div" else False)
        result = pack(x / divisor, sign)[0]
        invalid = name == "rsqrt" and y < 0
    current = (16 if invalid else 0) | (32 if zero else 0)
    return result, (PRIOR_STATUS & 0xfcf) | current | (current << 6)


def corpus():
    seed = 0x7ab21369

    def next_word():
        nonlocal seed
        seed ^= (seed << 13) & MASK
        seed ^= seed >> 17
        seed ^= (seed << 5) & MASK
        return seed

    rows = [tuple(tuple(EDGES[(i+3*r+lane) % len(EDGES)] for lane in range(4))
                  for r in range(4)) for i in range(8)]
    rows += [tuple(tuple(next_word() for _ in range(4)) for _ in range(4))
             for _ in range(8)]
    for name, code in OPS:
        for unit in (0, 1):
            for mask in (14,) if name.startswith("opm") else range(16):
                for fs, ft, fd in ARITH_LAYOUTS:
                    for *vectors, acc in rows:
                        word = code | (fs << 11) | (ft << 16) | (mask << 21)
                        if name not in ACC:
                            word |= fd << 6
                        expected = vector_expected(name, mask, (fs, ft, fd), vectors, acc)
                        yield name, (unit, word, *(x for reg in vectors for x in reg), *acc, 0), expected
    pairs = [(a, b) for a in EDGES for b in EDGES]
    pairs += [(next_word(), next_word()) for _ in range(2048)]
    for name, code in FDIV:
        for unit in (0, 1):
            for i, (a, b) in enumerate(pairs):
                s, t = i % 4, (i // 4) % 4
                fs = 0 if name == "sqrt" else 1
                v1, v2 = [0x3f800000]*4, [0x40000000]*4
                v1[s], v2[t] = a, b
                v3, acc = (1, 2, 3, 4), (5, 6, 7, 8)
                word = code | (fs << 11) | (2 << 16) | (t << 23)
                if fs:
                    word |= s << 21
                result, status = scalar_expected(name, a, b)
                yield name, (unit, word, *v1, *v2, *v3, *acc, i % 2), (
                    *v3, *acc, PRIOR_MAC, status, result)


def main(probe):
    assert staged("madd", 0x3f800001, 0x3f7ffffe, 0xbf800000)[0] == 0xb3800000
    assert scalar_expected("div", 0x3f800000, 0)[0] == MAX
    assert scalar_expected("sqrt", 0, 0xc0800000)[0] == 0x40000000
    cases = list(corpus())
    payload = "".join(" ".join(f"{x:08x}" for x in row) + "\n" for _, row, _ in cases)
    run = subprocess.run([probe], input=payload, text=True, capture_output=True, timeout=90)
    assert run.returncode == 0, (run.returncode, len(run.stdout.splitlines()), run.stderr)
    rows = run.stdout.splitlines()
    assert len(rows) == len(cases)
    counts = {}
    first = {}
    for (name, case, expected), row in zip(cases, rows, strict=True):
        fields = row.split()
        assert len(fields) == 11 and all(len(x) == 8 for x in fields)
        actual = tuple(int(x, 16) for x in fields)
        c = counts.setdefault(name, [0, 0, 0, 0])
        c[0] += 1
        c[1] += sum(x != y for x, y in zip(actual[:8], expected[:8], strict=True))
        c[2] += sum(x != y for x, y in zip(actual[8:10], expected[8:10], strict=True))
        c[3] += actual[10] != expected[10]
        if actual != expected and name not in first:
            first[name] = (case, expected, actual)
    for name, (n, lanes, flags, q) in counts.items():
        print(f"{name}: pairs={n} lane_mismatches={lanes} flag_mismatches={flags} q_mismatches={q}")
    for name, witness in first.items():
        print(name, "first disagreement", witness)
    assert not first, first
    for bad in ("", "00000000 800003bc\n",
                "00000002 800003bc " + "00000000 " * 17 + "\n"):
        result = subprocess.run([probe], input=bad, text=True, capture_output=True, timeout=10)
        assert result.returncode != 0 and not result.stdout


if __name__ == "__main__":
    main(sys.argv[1])
