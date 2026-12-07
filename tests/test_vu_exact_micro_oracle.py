"""Independent exact-rational VU micro-pair arithmetic and conversion checks."""
from fractions import Fraction
import subprocess
import sys

from test_cop1_exact_oracle import EDGES, MASK, SIGN, number, pack, power

WIDTHS = (0, 4, 12, 15)
OPS = [(f"{name}{width}", base + index, width)
       for name, base in (("itof", 0x13c), ("ftoi", 0x17c))
       for index, width in enumerate(WIDTHS)] + [
           ("add", 0x28, None), ("sub", 0x2c, None), ("mul", 0x2a, None),
           ("addx", 0, None), ("addy", 1, None), ("addz", 2, None), ("addw", 3, None)]
VF0 = (0, 0, 0, 0x3f800000)
PRIOR_MAC, PRIOR_STATUS, CLIP = 0x1234, 0x789, 0x654321
# source, second operand, destination; conversion uses only source/destination.
ARITH_LAYOUTS = ((1, 2, 3), (1, 2, 1), (1, 2, 2), (1, 1, 1),
                 (0, 2, 3), (1, 0, 0))
FIXED_LAYOUTS = ((1, 2), (1, 1), (2, 2), (0, 3), (1, 0), (0, 0))


def calculate(name, a, b, width):
    if name.startswith("itof"):
        integer = a - (1 << 32) if a & SIGN else a
        return pack(Fraction(integer) / power(width))
    if name.startswith("ftoi"):
        integer = int(number(a) * power(width))
        return max(-(1 << 31), min((1 << 31) - 1, integer)) & MASK, 0
    x, y = number(a), number(b)
    sa, sb = bool(a & SIGN), bool(b & SIGN)
    if name == "mul":
        return pack(x * y, sa != sb)
    if name == "sub":
        y, sb = -y, not sb
    return pack(x + y, sa and sb)


def expected(name, code, width, mask, layout, vectors):
    regs = (VF0, *vectors)
    if width is not None:
        fs, dest = layout
        ft = 0
    else:
        fs, ft, dest = layout
    result = list(regs[dest])
    mac = summary = 0
    for lane in range(4):
        bit = 8 >> lane
        if not mask & bit:
            continue
        a = regs[fs][lane]
        b = regs[ft][code if name in ("addx", "addy", "addz", "addw") else lane]
        word, cause = calculate(name, a, b, width)
        if dest:
            result[lane] = word
        if width is None:
            flags = (not number(word), bool(word & SIGN),
                     cause == 0x4000, cause == 0x8000)
            for group, active in enumerate(flags):
                if active:
                    mac |= bit << (group * 4)
                    summary |= 1 << group
    status = (PRIOR_STATUS & 0xff0) | summary | (summary << 6)
    if width is not None:
        mac, status = PRIOR_MAC, PRIOR_STATUS
    return (*result, mac, status, CLIP)


def corpus():
    seed = 0x27a61d91

    def next_word():
        nonlocal seed
        seed ^= (seed << 13) & MASK
        seed ^= seed >> 17
        seed ^= (seed << 5) & MASK
        return seed

    vectors = []
    for i in range(8):
        vectors.append(tuple(tuple(EDGES[(i * 2 + r * 3 + lane) % len(EDGES)]
                                   for lane in range(4)) for r in range(3)))
    for _ in range(8):
        vectors.append(tuple(tuple(next_word() for _ in range(4)) for _ in range(3)))
    for name, code, width in OPS:
        for unit in (0, 1):
            for mask in range(16):
                for layout in FIXED_LAYOUTS if width is not None else ARITH_LAYOUTS:
                    if width is not None:
                        fs, dest = layout
                        upper = code | (dest << 16) | (fs << 11) | (mask << 21)
                    else:
                        fs, ft, dest = layout
                        upper = code | (dest << 6) | (fs << 11) | (ft << 16) | (mask << 21)
                    for v in vectors:
                        yield name, code, width, unit, mask, layout, v, upper


def main(probe):
    assert calculate("itof15", 0x80000000, 0, 15)[0] == 0xc7800000
    assert calculate("ftoi4", 0xbf800000, 0, 4)[0] == 0xfffffff0
    assert calculate("ftoi15", 0x7fffffff, 0, 15)[0] == 0x7fffffff
    assert calculate("sub", 0x3f800000, 0x00800000, None)[0] == 0x3f7fffff
    cases = list(corpus())
    payload = "".join(" ".join(f"{x:08x}" for x in (unit, upper, *(x for reg in v for x in reg))) + "\n"
                      for _, _, _, unit, _, _, v, upper in cases)
    run = subprocess.run([probe], input=payload, text=True, capture_output=True, timeout=90)
    assert run.returncode == 0, (run.returncode, len(run.stdout.splitlines()), run.stderr)
    rows = run.stdout.splitlines()
    assert len(rows) == len(cases), (len(rows), len(cases))
    counts = {name: [0, 0, 0] for name, _, _ in OPS}
    first = {}
    for case, row in zip(cases, rows, strict=True):
        name, code, width, _, mask, layout, v, _ = case
        fields = row.split()
        assert len(fields) == 7 and all(len(x) == 8 for x in fields), row
        actual = tuple(int(x, 16) for x in fields)
        want = expected(name, code, width, mask, layout, v)
        c = counts[name]
        c[0] += 1
        c[1] += sum(x != y for x, y in zip(actual[:4], want[:4], strict=True))
        c[2] += sum(x != y for x, y in zip(actual[4:], want[4:], strict=True))
        if actual != want and name not in first:
            first[name] = (case, want, actual)
    for name, (n, lanes, flags) in counts.items():
        print(f"{name}: pairs={n} lane_mismatches={lanes} flag_mismatches={flags}")
    for name, witness in first.items():
        print(name, "first disagreement", witness)
    assert not first, first
    for invalid in ("", "00000000 00000000\n",
                    "00000002 0000013c " + "00000000 " * 12 + "\n",
                    "00000000 ffffffff " + "00000000 " * 12 + "\n"):
        bad = subprocess.run([probe], input=invalid, text=True, capture_output=True, timeout=10)
        assert bad.returncode != 0 and not bad.stdout


if __name__ == "__main__":
    main(sys.argv[1])
