"""Original synthetic seed corpus for the optional reference libFuzzer run."""
import argparse
import hashlib
import json
from pathlib import Path
import struct


def words(*values):
    return struct.pack("<" + "I" * len(values), *values)


def elf_tables(kind=1, rela=False, dynamic=False):
    # Independent ELF32 sections: null, text, symtab/dynsym, strings,
    # relocation and section names. Extended strides retain padding.
    data = bytearray(512)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, kind, 8, 1, 0, 0, 52,
                     0, 52, 0, 0, 40, 6, 5)
    names = b"\0.text\0.symtab\0.strtab\0.rel.text\0.shstrtab\0"
    strings = b"\0alpha\0\xffname\0"
    def section(index, name, typ, flags, offset, size, link=0, info=0, stride=0):
        struct.pack_into("<10I", data, 52 + index * 40, names.index(name),
                         typ, flags, 0, offset, size, link, info, 4, stride)
    section(1, b".text", 1, 6, 304, 8)
    section(2, b".symtab", 11 if dynamic else 2, 0, 320, 60, 3, 1, 20)
    section(3, b".strtab", 3, 0, 384, len(strings))
    section(4, b".rel.text", 4 if rela else 9, 0, 400, 32 if rela else 24, 2, 1,
            16 if rela else 12)
    section(5, b".shstrtab", 3, 0, 448, len(names))
    struct.pack_into("<IIIBBH", data, 340, 1, 0, 4, 0x12, 0, 1)
    struct.pack_into("<IIIBBH", data, 360, 7, 4, 4, 0x12, 0, 1)
    data[384:384+len(strings)] = strings
    data[448:448+len(names)] = names
    sony = kind in (0xff80, 0xff81, 0xff90, 0xff91)
    struct.pack_into("<II", data, 400, 0, 0xfffffffa if sony else 0x105)
    struct.pack_into("<II", data, 416 if rela else 412, 4, 0x206)
    if rela:
        struct.pack_into("<I", data, 408, 0x80000000)
        struct.pack_into("<I", data, 424, 0x7fffffff)
    return data


def seeds():
    elf = bytearray(100)
    elf[:7] = b"\x7fELF\x01\x01\x01"
    for offset, value in ((16, 0x00080002), (20, 1), (28, 52),
                          (40, 0x00200034), (44, 1), (52, 1), (56, 84),
                          (60, 0x1000), (68, 16), (72, 16), (76, 5), (80, 4)):
        struct.pack_into("<I", elf, offset, value)
    yield "elf", 0, bytes(elf)
    yield "elf-truncated", 0, bytes(elf[:51])
    for kind, label in ((1, "ordinary"), (0xff91, "sony")):
        for rela in (False, True):
            image = elf_tables(kind, rela, rela)
            yield f"elf-{label}-{'rela' if rela else 'rel'}", 0, bytes(image)
    for label, offset, value, fmt in (
            ("bad-symbol-link", 52+2*40+24, 99, "<I"),
            ("bad-symbol-stride", 52+2*40+36, 15, "<I"),
            ("bad-symbol-name", 340, 0xffffffff, "<I"),
            ("extended-symbol-index", 354, 0xffff, "<H"),
            ("bad-symbol-index", 354, 99, "<H"),
            ("bad-relocation-symbol", 404, 0x9905, "<I"),
            ("bad-relocation-target", 52+4*40+28, 99, "<I"),
            ("bad-relocation-stride", 52+4*40+36, 4, "<I"),
            ("bad-string-terminator", 384+12, 0xff, "<B")):
        image = elf_tables()
        struct.pack_into(fmt, image, offset, value)
        yield "elf-" + label, 0, bytes(image)
    yield "dwarf", 1, words(12) + b"\x01\x00\x06\x00" + words(0x12345678) + words(4)
    yield "dwarf-string", 1, words(12) + b"\x01\x00\x08\x00abc\x00"
    md = bytearray(160)
    md[:2] = b"\x09\x70"
    struct.pack_into("<II", md, 24, 1, 96)
    yield "mdebug", 2, words(0, 96) + md
    # Original FDR/PDR/SYMR linked fixture. Two local names and a
    # nonzero file-relative procedure address; raw tables are absolute.
    full = bytearray(256)
    struct.pack_into("<I", full, 0, 0x7009)
    for off, val in ((24, 1), (28, 96), (32, 1), (36, 148),
                     (56, 16), (60, 160), (72, 1), (76, 176),
                     (96, 0x20), (100, 0), (148, 5), (152, 0x1020),
                     (156, 6), (176, 0x1000), (188, 16), (196, 1)):
        struct.pack_into("<I", full, off, val)
    struct.pack_into("<H", full, 218, 1)
    full[160:169] = b"file\0fun\0"
    yield "mdebug-association", 2, words(0, 96) + full
    for label, off, val, fmt in (
            ("name-offset", 180, 0xffffffff, "<I"),
            ("string-range", 184, 0xffffffff, "<I"),
            ("symbol-range", 192, 1, "<I"),
            ("procedure-count", 218, 0x8000, "<H"),
            ("procedure-base", 216, 1, "<H"),
            ("procedure-symbol", 100, 0xffffffff, "<I"),
            ("symbol-name", 148, 16, "<I")):
        image = bytearray(full)
        struct.pack_into(fmt, image, off, val)
        yield "mdebug-" + label, 2, words(0, 96) + image
    # DWARF references to entry, interior, padding, short record,
    # zero tail and outside; distinct raw attributes with known forms.
    for target in (0, 1, 24, 32, 36, 39, 0xffffffff):
        body = struct.pack("<H", 0x11) + struct.pack("<HI", 0x12, target)
        body += struct.pack("<HIHI", 0x111, 0x1000, 0x121, 0x1004)
        yield f"dwarf-reference-{target}", 1, words(4+len(body)) + body + words(8, 0, 4) + bytes(3)
    # Linked executable with non-executable overlapping BSS.
    linked = bytearray(148)
    linked[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", linked, 16, 2, 8, 1, 0x1000, 52, 0,
                     0, 52, 32, 2, 0, 0, 0)
    struct.pack_into("<8I", linked, 52, 1, 116, 0x1000, 0, 16, 16, 5, 4)
    struct.pack_into("<8I", linked, 84, 1, 132, 0x1004, 0, 0, 8, 2, 4)
    yield "elf-mapped-overlap", 0, linked
    struct.pack_into("<I", linked, 92, 0x1010)
    yield "elf-mapped-adjacent", 0, linked
    struct.pack_into("<II", linked, 60, 0xfffffffc, 0)
    yield "elf-mapped-overflow", 0, linked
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
