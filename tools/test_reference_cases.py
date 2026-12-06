"""Synthetic regression examples for reference observations, not a guest runtime."""
from validate_reference import read


def sign_extend(value, bits):
    return (value & ((1 << bits) - 1)) - ((value >> (bits - 1) & 1) << bits)


def relocate_pair(high, low, base):
    value = (((high & 0xffff) << 16) + sign_extend(low, 16) + base) & 0xffffffff
    return ((high & 0xffff0000) | (((value + 0x8000) >> 16) & 0xffff),
            (low & 0xffff0000) | (value & 0xffff))


def check():
    lanes = {x["name"]: x for x in read("isa/mmi-lanes.json")["records"]}
    for name, expected in (
        ("pextlw", [10, 20, 11, 21]),
        ("pextuw", [12, 22, 13, 23]),
        ("ppacw", [10, 12, 20, 22]),
        ("prot3w", [11, 12, 10, 13]),
        ("pcpyld", [10, 20]),
        ("pcpyud", [21, 11]),
    ):
        actual = [(10 if register == "rt" else 20) + lane
                  for register, lane in lanes[name]["destination_sources"]]
        assert actual == expected, name
    for high, low, base, expected in (
        (0x3c010000, 0x24217fff, 1, (0x3c010001, 0x24218000)),
        (0x3c010001, 0x24218000, 0, (0x3c010001, 0x24218000)),
        (0x3c010000, 0x2421ffff, 1, (0x3c010000, 0x24210000)),
        (0x3c01ffff, 0x24217fff, 0x10000, (0x3c010000, 0x24217fff)),
        (0x3c010001, 0x2421ffff, 0x8001, (0x3c010002, 0x24218000)),
    ):
        assert relocate_pair(high, low, base) == expected
    print("Synthetic lane and relocation cases: OK (11 cases)")


if __name__ == "__main__":
    check()
