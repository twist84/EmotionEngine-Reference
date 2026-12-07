"""Original synthetic seed corpus for the optional reference libFuzzer run."""
import argparse
import hashlib
import json
from pathlib import Path
import struct


def words(*values):
    return struct.pack("<" + "I" * len(values), *values)


def seeds():
    elf = bytearray(100)
    elf[:7] = b"\x7fELF\x01\x01\x01"
    for offset, value in ((16, 0x00080002), (20, 1), (28, 52),
                          (40, 0x00200034), (44, 1), (52, 1), (56, 84),
                          (60, 0x1000), (68, 16), (72, 16), (76, 5), (80, 4)):
        struct.pack_into("<I", elf, offset, value)
    yield "elf", 0, bytes(elf)
    yield "elf-truncated", 0, bytes(elf[:51])
    yield "dwarf", 1, words(12) + b"\x01\x00\x06\x00" + words(0x12345678) + words(4)
    yield "dwarf-string", 1, words(12) + b"\x01\x00\x08\x00abc\x00"
    md = bytearray(160)
    md[:2] = b"\x09\x70"
    struct.pack_into("<II", md, 24, 1, 96)
    yield "mdebug", 2, words(0, 96) + md
    yield "vif", 3, words(0x01000201, 0x6c030000, 1, 2, 3, 4, 5, 6, 7, 8, 0)
    yield "vif-mpg", 3, words(0x4a0207ff, 1, 2, 3, 4, 0)
    yield "gif", 4, words(0x8003, 0x34000000, 0, 0) + bytes(80)
    yield "gif-packed", 4, words(0x8001, 0x10000000, 0, 0) + bytes(16)
    dma = bytearray(96)
    for offset, value in ((0, 0x50000000), (4, 0x120), (16, 0x70000000),
                          (32, 0x50000000), (36, 0x140), (48, 0x60000000),
                          (64, 0x60000000)):
        struct.pack_into("<I", dma, offset, value)
    yield "dma", 5, words(0x100, 0x100) + b"\x00" + dma
    trace = b"VUTR\x03\x00\x00\x00R" + bytes(67 * 16) + b"M" + bytes(16384)
    trace += b"I" + bytes(16384) + b"P"
    yield "vutrace", 6, trace + b"m\xfc\x3f\x01\x02\x03\x04P"
    yield "vutrace-short", 6, trace[:9]
    yield "gdb", 7, b"0123456789abcdef" * 90
    yield "gdb-invalid", 7, b"x" + b"0" * 1439
    for mode in range(8):
        yield f"empty-{mode}", mode, b""


def main():
    p = argparse.ArgumentParser()
    p.add_argument("directory", type=Path)
    p.add_argument("manifest", type=Path)
    args = p.parse_args()
    args.directory.mkdir(parents=True, exist_ok=False)
    entries = []
    for name, mode, data in seeds():
        payload = bytes([mode]) + data
        (args.directory / name).write_bytes(payload)
        entries.append({"name": name, "mode": mode, "bytes": len(payload),
                        "sha256": hashlib.sha256(payload).hexdigest()})
    args.manifest.write_text(json.dumps(entries, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
