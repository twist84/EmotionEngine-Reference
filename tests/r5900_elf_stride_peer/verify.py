"""Original valid, bounded ELF32 inspection fixtures and common symbol oracle."""
import argparse
import hashlib
import itertools
import json
from pathlib import Path
import struct
import subprocess

TEXT = 0x120000
SHOFF = 0x400
STROFF = 0x180
SYMOFF = 0x200
NAMES = b"\0entry_alpha\0object_beta\0external_gamma\0"
# Includes ordinary and padded declarations. No invalid input or guest execution.
SYMBOLS = (
    (0, "-", 0, 0, 0, 0),
    (1, "entry_alpha", 0, 12, 0x12, 1),
    (13, "object_beta", 16, 4, 0x11, 1),
    (25, "external_gamma", 0, 0, 0x12, 0),
)


def image(kind, section_stride, symbol_stride, table_kind):
    data = bytearray(2048)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, kind, 8, 1, TEXT, 52, SHOFF,
                     0, 52, 32, 1, section_stride, 4, 0)
    struct.pack_into("<8I", data, 52, 1, 0x100, TEXT, TEXT, 32, 32, 5, 4)
    data[STROFF:STROFF + len(NAMES)] = NAMES
    sections = (
        (0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        (0, 1, 6, TEXT, 0x100, 32, 0, 0, 4, 0),
        (0, 3, 0, 0, STROFF, len(NAMES), 0, 0, 1, 0),
        (0, table_kind, 0, 0, SYMOFF, len(SYMBOLS) * symbol_stride, 2, 1, 4, symbol_stride),
    )
    for index, fields in enumerate(sections):
        struct.pack_into("<10I", data, SHOFF + index * section_stride, *fields)
    expected = [f"{TEXT}\t8\t{len(SYMBOLS)}"]
    for index, (name_offset, name, offset, size, info, shndx) in enumerate(SYMBOLS):
        value = (TEXT if kind == 2 else 0) + offset if shndx else 0
        if index:
            assert NAMES[name_offset:].split(b"\0", 1)[0].decode() == name
        struct.pack_into("<IIIBBH", data, SYMOFF + index * symbol_stride,
                         name_offset, value, size, info, 0, shndx)
        expected.append("\t".join(map(str, (index, name, value, size,
                                             int(info & 15 == 2), int(shndx == 0)))))
    return bytes(data), ("\n".join(expected) + "\n").encode("ascii")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--native", type=Path, required=True)
    p.add_argument("--candidate", type=Path, required=True)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    records = []
    for kind, section_stride, symbol_stride, table_kind in itertools.product(
            (1, 2), (40, 48, 64), (16, 20, 32), (2, 11)):
        name = f"{kind}-{section_stride}-{symbol_stride}-{table_kind}"
        data, expected = image(kind, section_stride, symbol_stride, table_kind)
        path = args.output / (name + ".elf")
        path.write_bytes(data)
        for label, tool in (("native", args.native), ("candidate", args.candidate)):
            proc = subprocess.run([str(tool.resolve()), str(path.resolve())],
                                  capture_output=True, timeout=10, check=False)
            (args.output / (name + "." + label + ".tsv")).write_bytes(proc.stdout)
            if proc.returncode or proc.stdout != expected or proc.stderr:
                raise ValueError(f"{name} {label}: exit={proc.returncode}; "
                                 f"expected={expected!r}; actual={proc.stdout!r}; stderr={proc.stderr!r}")
        records.append({"case": name, "input_sha256": hashlib.sha256(data).hexdigest(),
                        "projection_sha256": hashlib.sha256(expected).hexdigest(),
                        "symbols": len(SYMBOLS)})
    if len(records) != 36:
        raise ValueError("unexpected inventory")
    (args.output / "report.json").write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8")
    print("Verified 36 valid ELF fixtures, 144 symbol projections per implementation")


if __name__ == "__main__":
    main()
