"""Generate original synthetic Phase E fixtures, or verify them with native tools.

No proprietary executable, trace, or upstream implementation is embedded.
The ELF specimens are header-only metadata tests, not loadable modules.
"""
import argparse
import json
from pathlib import Path
import struct
import subprocess
import tempfile

SONY_TYPES = {0xff80: "IRX", 0xff81: "IRX v2", 0xff90: "ERX", 0xff91: "ERX v2"}


def elf_header(kind):
    ident = bytes([127, 69, 76, 70, 1, 1, 1]) + bytes(9)
    return ident + struct.pack("<HHIIIIIHHHHHH", kind, 8, 1, 0, 0, 0,
                               0, 52, 0, 0, 0, 0, 0)


def trace(address):
    return (b"VUTR" + struct.pack("<I", 3) + b"R" + bytes(67 * 16) +
            b"M" + bytes(16384) + b"I" + bytes(16384) + b"P" +
            b"m" + struct.pack("<HI", address, 0x04030201) + b"P")


def fixtures(directory):
    directory.mkdir(parents=True, exist_ok=True)
    for kind in SONY_TYPES:
        (directory / f"sony-{kind:04x}.elf").write_bytes(elf_header(kind))
    for address in (0x3ff8, 0x3ffc, 0x3ffd):
        (directory / f"memory-{address:04x}.vutr").write_bytes(trace(address))
    cases = {
        "bc0": [0x41000001, 0x41010001, 0x41020001, 0x41030001],
        "tlbr": [0x42000001],
        "mmi": [0x70430549],
        "unaligned_valid": [0x88850003, 0x98850000],
        "unaligned_same_side": [0x88850003, 0x88850000],
        "unaligned_wrong_direction": [0x88850000, 0x98850003],
        "unaligned_clobber": [0x88850003, 0x24840001, 0x98850000],
    }
    for name, words in cases.items():
        (directory / f"{name}.bin").write_bytes(struct.pack(f"<{len(words)}I", *words))


def verify(directory, elf_tool, hw_tool):
    for kind, name in SONY_TYPES.items():
        rows = subprocess.check_output([str(elf_tool), "--jsonl",
                                        str(directory / f"sony-{kind:04x}.elf")],
                                       timeout=30).splitlines()
        header = json.loads(rows[0])
        if header["kind"] != "elf_header" or header["type"] != kind or header["file_kind"] != name:
            raise ValueError("Sony header identification mismatch")
        if json.loads(rows[-1])["kind"] != "elf_inspection_summary":
            raise ValueError("missing ELF completion summary")
    for address in (0x3ff8, 0x3ffc, 0x3ffd):
        result = subprocess.run([str(hw_tool), "--json", "vutrace",
                                 str(directory / f"memory-{address:04x}.vutr")],
                                capture_output=True, timeout=30, check=False)
        if address == 0x3ffd:
            if result.returncode == 0:
                raise ValueError("out-of-range memory patch accepted")
        else:
            if result.returncode != 0:
                raise ValueError("in-range memory patch rejected")
            rows = [json.loads(line) for line in result.stdout.splitlines()]
            if rows[-1]["kind"] != "device_stream_summary" or rows[-1]["entries"] != 2:
                raise ValueError("trace completion mismatch")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--elf-tool", type=Path)
    parser.add_argument("--hw-tool", type=Path)
    args = parser.parse_args()
    if bool(args.elf_tool) != bool(args.hw_tool) or not (args.output or args.elf_tool):
        parser.error("supply --output and/or both native tools")
    with tempfile.TemporaryDirectory() as temp:
        directory = args.output or Path(temp)
        fixtures(directory)
        if args.elf_tool:
            verify(directory, args.elf_tool.resolve(strict=True), args.hw_tool.resolve(strict=True))
    print("Synthetic discrepancy fixtures: OK")


if __name__ == "__main__":
    main()
