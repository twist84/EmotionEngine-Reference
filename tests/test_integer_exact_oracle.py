"""Independent Python arbitrary-precision integer and packed lane oracle."""
import random
import subprocess
import sys

M64 = (1 << 64) - 1
M128 = (1 << 128) - 1
SCALAR = {"addu": 0x21, "subu": 0x23, "daddu": 0x2d, "dsubu": 0x2f,
          "and": 0x24, "or": 0x25, "xor": 0x26, "nor": 0x27,
          "slt": 0x2a, "sltu": 0x2b}
PACKED = {"paddw": 0x70000008, "psubw": 0x70000048,
          "paddh": 0x70000108, "psubh": 0x70000148,
          "paddb": 0x70000208, "psubb": 0x70000248,
          "paddsw": 0x70000408, "psubsw": 0x70000448,
          "paddsh": 0x70000508, "psubsh": 0x70000548,
          "paddsb": 0x70000608, "psubsb": 0x70000648,
          "padduw": 0x70000428, "psubuw": 0x70000468,
          "padduh": 0x70000528, "psubuh": 0x70000568,
          "paddub": 0x70000628, "psubub": 0x70000668,
          "pand": 0x70000489, "por": 0x700004a9,
          "pxor": 0x700004c9, "pnor": 0x700004e9}
OPS = SCALAR | PACKED
LAYOUTS = ((1, 2, 3), (1, 2, 1), (1, 2, 2), (1, 1, 1), (0, 2, 3), (1, 0, 0))


def signed(value, width):
    return value - (1 << width) if value >= (1 << (width - 1)) else value


def logic(op, a, b):
    return {"and": lambda: a & b, "or": lambda: a | b,
            "xor": lambda: a ^ b, "nor": lambda: ~(a | b)}[op]()


def expected(name, a, b, previous):
    if name in SCALAR:
        a, b = a & M64, b & M64
        if name in ("addu", "subu"):
            raw = (a + b if name == "addu" else a - b) & 0xffffffff
            low = signed(raw, 32)
        elif name == "daddu":
            low = a + b
        elif name == "dsubu":
            low = a - b
        elif name == "slt":
            low = int(signed(a, 64) < signed(b, 64))
        elif name == "sltu":
            low = int(a < b)
        else:
            low = logic(name, a, b)
        return (previous & (M64 << 64)) | (low & M64)
    if name in ("pand", "por", "pxor", "pnor"):
        return logic(name[1:], a, b) & M128
    width = {"b": 8, "h": 16, "w": 32}[name[-1]]
    mask = (1 << width) - 1
    mode = name[4:-1]
    result = 0
    for shift in range(0, 128, width):
        x, y = (a >> shift) & mask, (b >> shift) & mask
        if mode == "s":
            x, y = signed(x, width), signed(y, width)
        v = x + y if name.startswith("padd") else x - y
        if mode == "s":
            v = min((1 << (width-1))-1, max(-(1 << (width-1)), v))
        elif mode == "u":
            v = min(mask, max(0, v))
        result |= (v & mask) << shift
    return result


def case(name, layout, regs):
    rs, rt, rd = layout
    word = OPS[name] | (rs << 21) | (rt << 16) | (rd << 11)
    values = (0, *regs)
    result = expected(name, values[rs], values[rt], values[rd]) if rd else 0
    return name, word, regs, result


def general():
    rng = random.Random(0x619ba72c)
    patterns = [0, M128, 1, 1 << 127, 0x7fffffff, 0x80000000,
                M64, 1 << 63]
    for width in (8, 16, 32):
        for value in (1, (1 << (width-1))-1, 1 << (width-1), (1 << width)-1):
            patterns.append(sum(value << i for i in range(0, 128, width)))
    snapshots = [(patterns[i % len(patterns)], patterns[(i//len(patterns)+i) % len(patterns)],
                  patterns[(i*7+3) % len(patterns)]) for i in range(128)]
    snapshots += [tuple(rng.getrandbits(128) for _ in range(3)) for _ in range(128)]
    for name in OPS:
        for layout in LAYOUTS:
            for regs in snapshots:
                yield case(name, layout, regs)


def byte_exhaustive():
    for name in ("paddb", "psubb", "paddsb", "psubsb", "paddub", "psubub"):
        for a in range(256):
            lhs = int.from_bytes(bytes([a])*16, "little")
            for b in range(0, 256, 16):
                rhs = int.from_bytes(bytes(range(b, b+16)), "little")
                yield case(name, (1, 2, 3), (lhs, rhs, M128))


def run(probe, cases):
    cases = list(cases)
    lines = []
    for _, word, regs, _ in cases:
        values = [word, *(limb for reg in regs for limb in (reg & M64, reg >> 64))]
        lines.append(" ".join(f"{v:016x}" for v in values))
    result = subprocess.run([probe], input="\n".join(lines)+"\n", text=True,
                            capture_output=True, timeout=90)
    assert result.returncode == 0, (result.returncode, result.stderr)
    rows = result.stdout.splitlines()
    assert len(rows) == len(cases)
    counts = {}
    first = None
    for (name, word, regs, want), row in zip(cases, rows, strict=True):
        actual_name, low, high = row.split()
        assert len(low) == len(high) == 16
        actual = int(low, 16) | (int(high, 16) << 64)
        c = counts.setdefault(name, [0, 0])
        c[0] += 1
        c[1] += actual != want or actual_name != name
        if c[1] and first is None:
            first = (name, word, regs, want, row)
    for name, (n, failures) in counts.items():
        print(f"{name}: retirements={n} mismatches={failures}")
    assert first is None, first


def main(probe):
    assert expected("addu", 0x7fffffff, 1, 0) == 0xffffffff80000000
    assert expected("paddsb", 0x7f, 1, 0) == 0x7f
    assert expected("psubub", 0, 1, M128) == 0
    assert expected("paddb", 0xff, 1, 0) == 0
    run(probe, general())
    run(probe, byte_exhaustive())
    # Unsupported trapping arithmetic and invalid reserved shift field
    # leave all 32 stored GPRs untouched, even for a discarded destination.
    payload = "".join(f"{word:016x} " + "0000000000000000 "*6 + "\n"
                      for word in (0x00221820, 0x00221861, 0x00220061, 0xffffffff))
    result = subprocess.run([probe], input=payload, text=True, capture_output=True, timeout=10)
    assert result.returncode == 0
    assert result.stdout.splitlines() == ["unsupported", "invalid_fields", "invalid_fields", "unsupported"]
    for bad in ("", "0000000000000021\n", "not-hex " + "0000000000000000 "*6 + "\n"):
        result = subprocess.run([probe], input=bad, text=True, capture_output=True, timeout=10)
        assert result.returncode != 0 and not result.stdout


if __name__ == "__main__":
    main(sys.argv[1])
