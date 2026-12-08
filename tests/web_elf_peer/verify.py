"""Original bounded ELF fixtures and independent expected mapping/envelope checks."""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile

PINS = {
    "old": ("d6721a760b82454409d533e87d36711f0e3b04ca", "5d85d077faaa12d403f26d1f776d3e51f277184b"),
    "new": ("64a4b5ab2825b2a5152d1921a7ee52146ba45f52", "5d85d077faaa12d403f26d1f776d3e51f277184b"),
}


def fixture(case):
    data = bytearray(768)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0x1000, 52, 128,
                     0x20920021, 52, 32, 2, 40, 4, 1)
    # Two disjoint file-backed executable regions with an unmapped gap.
    struct.pack_into("<8I", data, 52, 1, 384, 0x1000, 0x1000, 16, 16, 5, 4)
    struct.pack_into("<8I", data, 84, 1, 416, 0x2000, 0x2000, 16, 16, 5, 4)
    names = b"\0.shstrtab\0.init\0.fini\0.text\0"
    data[512:512 + len(names)] = names
    struct.pack_into("<10I", data, 168, 1, 3, 0, 0, 512, len(names), 0, 0, 1, 0)
    first = [11, 1, 6, 0x1000, 384, 16, 0, 0, 4, 0]
    second = [17, 1, 6, 0x2000, 416, 16, 0, 0, 4, 0]
    if case == "named":
        first[0] = 23
    elif case == "empty":
        second[5] = 0
    elif case == "nonexec":
        struct.pack_into("<I", data, 108, 4)
    elif case == "extent":
        struct.pack_into("<I", data, 104, 32)
        second[5] = 32
    elif case == "offset":
        second[4] = 420
    elif case == "unallocated":
        second[2] = 4
    elif case == "overlap":
        struct.pack_into("<8I", data, 84, 1, 416, 0x1008, 0x1008, 0, 8, 4, 4)
        second[5] = 0
    struct.pack_into("<10I", data, 208, *first)
    struct.pack_into("<10I", data, 248, *second)
    return data


# mapping enum: not examined 0, mapped 1, rejected 2, offset mismatch 3.
# Peer text interval is an envelope, not executable coverage of its interior.
EXPECTED = {
    "disjoint": ((1, 1), (0, 0), (0x1000, 0x2010)),
    "named": ((1, 1), (0x1000, 0x1010), (0x1000, 0x1010)),
    "empty": ((1, 0), (0, 0), (0x1000, 0x1010)),
    "nonexec": ((1, 2), (0, 0), (0x1000, 0x1010)),
    "extent": ((1, 2), (0, 0), (0x1000, 0x2020)),
    "offset": ((1, 3), (0, 0), (0x1000, 0x2010)),
    "unallocated": ((1, 0), (0, 0), (0x1000, 0x2010)),
    "overlap": ((2, 0), (0, 0), (0x1000, 0x1010)),
}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=("native", "old", "new"))
    parser.add_argument("tool", type=Path)
    parser.add_argument("--source", type=Path)
    args = parser.parse_args()
    if args.mode != "native":
        if args.source is None:
            raise ValueError("peer source identity required")
        for name, expected in zip(("elf.cpp", "elf.hpp"), PINS[args.mode], strict=True):
            data = (args.source / name).read_bytes()
            if hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest() != expected:
                raise ValueError(f"wrong {name} blob")
    with tempfile.TemporaryDirectory() as temp:
        for case, (native, old, new) in EXPECTED.items():
            path = Path(temp) / (case + ".elf")
            path.write_bytes(fixture(case))
            actual = tuple(map(int, subprocess.check_output([args.tool.resolve(), path], timeout=10).split()))
            expected = native if args.mode == "native" else native + (old if args.mode == "old" else new) + (0,)
            if actual != expected:
                raise ValueError(f"{case}: {actual} != {expected}")
            print(case, hashlib.sha256(path.read_bytes()).hexdigest(), *actual)


if __name__ == "__main__":
    main()
