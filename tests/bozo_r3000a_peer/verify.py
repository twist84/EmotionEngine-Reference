"""Original deterministic input matrix and byte/integer oracle for peer helpers."""
import argparse
from collections import Counter
from pathlib import Path

MASK = (1 << 32) - 1
WORDS = (
    0, 1, 2, 3, 7, 0x7FFFFFFE, 0x7FFFFFFF, 0x80000000,
    0x80000001, 0xFFFFFFFE, 0xFFFFFFFF, 0x01234567,
    0x89ABCDEF, 0x55AA55AA, 0xAA55AA55, 0x01020304,
)
OPS = ("lwl", "lwr", "swl", "swr", "load_lr", "load_rl", "store_lr", "store_rl")


def cases():
    for op in OPS:
        for offset in range(4):
            for i, first in enumerate(WORDS):
                for j, value in enumerate(WORDS):
                    second = WORDS[(i + 3 * j + 5) % len(WORDS)]
                    yield op, offset, first, second, value
    for op in ("div", "divu"):
        for first in WORDS:
            for second in WORDS:
                yield op, 0, first, second, 0xDEADBEEF


def signed(value):
    return value if value < 1 << 31 else value - (1 << 32)


def expected(case):
    op, offset, first, second, value = case
    memory = bytearray(first.to_bytes(4, "little") + second.to_bytes(4, "little"))
    register = bytearray(value.to_bytes(4, "little"))
    hi, lo = 0x12345678, 0x87654321
    if op == "lwl":
        register[3 - offset:] = memory[:offset + 1]
    elif op == "lwr":
        register[:4 - offset] = memory[offset:4]
    elif op == "swl":
        memory[:offset + 1] = register[3 - offset:]
    elif op == "swr":
        memory[offset:4] = register[:4 - offset]
    elif op in ("load_lr", "load_rl"):
        register[:] = memory[offset:offset + 4]
    elif op in ("store_lr", "store_rl"):
        memory[offset:offset + 4] = register
    else:
        a, b = (signed(first), signed(second)) if op == "div" else (first, second)
        if b == 0:
            hi, lo = first, (1 if a < 0 else MASK)
        else:
            quotient = abs(a) // abs(b)
            if (a < 0) != (b < 0):
                quotient = -quotient
            hi, lo = (a - quotient * b) & MASK, quotient & MASK
    return (*case, int.from_bytes(register, "little"),
            int.from_bytes(memory[:4], "little"), int.from_bytes(memory[4:], "little"),
            hi, lo, 0xA5, 0x5A)


def row(values):
    return "\t".join(map(str, values))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=("generate", "verify"))
    parser.add_argument("path", type=Path)
    args = parser.parse_args()
    matrix = list(cases())
    if len(matrix) != 8704 or len(set(matrix)) != len(matrix):
        raise ValueError("unexpected input inventory")
    if args.mode == "generate":
        args.path.write_text("".join(row(case) + "\n" for case in matrix), encoding="ascii")
        return
    rows = args.path.read_text(encoding="ascii").splitlines()
    if len(rows) != len(matrix):
        raise ValueError(f"row count {len(rows)} != {len(matrix)}")
    for index, (case, actual) in enumerate(zip(matrix, rows), 1):
        want = row(expected(case))
        if actual != want:
            raise ValueError(f"row {index}: expected {want!r}, observed {actual!r}")
    counts = Counter(case[0] for case in matrix)
    print(f"Verified {len(matrix)} exact helper rows: {dict(counts)}")


if __name__ == "__main__":
    main()
