"""Check the ELF inspection CLI's versioned raw metadata exchange."""
import json
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()
ordinary = pathlib.Path(sys.argv[2]).read_bytes()
sony = pathlib.Path(sys.argv[3]).read_bytes()


def run(path, success=True):
    result = subprocess.run([str(exe), "--jsonl", str(path)],
                            capture_output=True, text=True, check=False)
    assert (result.returncode == 0) == success, result.stderr
    records = [json.loads(line) for line in result.stdout.splitlines()]
    assert all(r["interchange_version"] == 1 and
               r["association"] == "embedded_elf" for r in records)
    assert (bool(records) and records[-1]["kind"] == "elf_inspection_summary") == success
    return records


def only(records, kind):
    return [r for r in records if r["kind"] == kind]


with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "sample.elf"
    path.write_bytes(ordinary)
    records = run(path)
    header = records[0]
    assert header["kind"] == "elf_header" and header["ident_hex"] == ordinary[:16].hex()
    assert header["machine"] == 8 and header["r5900_flag"] is True
    assert header["phnum"] == 0 and header["shnum"] == 5
    sections = only(records, "elf_section_header")
    assert sections[4]["file_backed"] is False and sections[4]["offset"] == 0xfffffff0
    assert sections[2]["entsize"] == 16 and sections[2]["link"] == 1
    symbol, = only(records, "elf_symbol")
    assert bytes.fromhex(symbol["name_hex"]) == b"foo"
    assert symbol["value"] == 0x1234 and symbol["file_offset"] == 260
    relocation, = only(records, "elf_relocation")
    assert relocation["domain"] == "ordinary_elf" and relocation["symbol_table"] == 2
    assert relocation["symbol_index"] == 0 and relocation["explicit_addend"] == -2
    assert relocation["offset_raw"] == 0x1000 and relocation["info_raw"] == 250
    assert records[-1]["symbols"] == records[-1]["relocations"] == 1

    data = bytearray(ordinary)
    data[253:256] = b'\xff"\\'
    struct.pack_into("<I", data, 92, 1)  # Section name also points to these raw bytes.
    path.write_bytes(data)
    records = run(path)
    assert only(records, "elf_symbol")[0]["name_hex"] == "ff225c"
    assert only(records, "elf_section_header")[1]["name_hex"] == "ff225c"

    path.write_bytes(sony)
    records = run(path)
    first, second = only(records, "elf_relocation")
    assert first["domain"] == second["domain"] == "sony_module"
    assert first["symbol_index"] is None and first["symbol_table"] is None
    assert second["offset_raw"] == 0xdeadbeef and second["explicit_addend"] is None

    # Minimal ELF32 with two distinct REGINFO locations (program and section).
    data = bytearray(212)
    data[:16] = ordinary[:16]
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0, 52, 84, 0,
                     52, 32, 1, 40, 2, 0)
    struct.pack_into("<8I", data, 52, 0x70000000, 164, 0, 0, 24, 24, 0, 4)
    struct.pack_into("<10I", data, 124, 0, 0x70000006, 0, 0, 188, 24, 0, 0, 4, 0)
    struct.pack_into("<6I", data, 164, 0xffffffff, 1, 2, 3, 4, 0x12345678)
    struct.pack_into("<6I", data, 188, 0, 4, 3, 2, 1, 0xfedcba98)
    path.write_bytes(data)
    records = run(path)
    program, = only(records, "elf_program_header")
    assert program["filesz"] == 24 and program["offset"] == 164
    first, second = only(records, "elf_reginfo")
    assert first["scope"] == "program" and first["gp_value"] == 0x12345678
    assert first["gprmask"] == 0xffffffff and first["cprmask"] == [1, 2, 3, 4]
    assert second["scope"] == "section" and second["index"] == 1
    assert second["gp_value"] == 0xfedcba98 and records[-1]["reginfos"] == 2
    struct.pack_into("<I", data, 52 + 16, 23)
    path.write_bytes(data)
    run(path, success=False)

    data = bytearray(ordinary)
    struct.pack_into("<I", data, 260, 5)
    path.write_bytes(data)
    run(path, success=False)
    path.write_bytes(ordinary[:51])
    run(path, success=False)
