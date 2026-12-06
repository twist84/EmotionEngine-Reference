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


def run(path, success=True, mode="--jsonl", summary="elf_inspection_summary"):
    result = subprocess.run([str(exe), mode, str(path)],
                            capture_output=True, text=True, check=False)
    assert (result.returncode == 0) == success, result.stderr
    records = [json.loads(line) for line in result.stdout.splitlines()]
    assert all(r["interchange_version"] == 1 and
               r["association"] == "embedded_elf" for r in records)
    assert (bool(records) and records[-1]["kind"] == summary) == success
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

with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "sample.irx"
    path.write_bytes(sony)
    records = run(path, mode="--irx-libraries-jsonl", summary="irx_library_summary")
    library, = only(records, "irx_library_candidate")
    assert library["scope"] == "section" and library["range_index"] == 1
    assert library["file_offset"] == 172 and library["name_hex"] == "737973"
    assert library["magic"] == 0x41e00000 and library["entry_count"] == 1
    assert library["entries"] == [{"index": 0, "file_offset": 192, "ordinal": 7,
                                   "jump": 0x03e00008, "delay_word": 0x24000007}]
    assert records[-1]["accepted"] == 1 and records[-1]["rejected"] == 0

    records = run(path, mode="--sony-chains-jsonl", summary="sony_chain_summary")
    chain, = only(records, "sony_mhi16_chain")
    assert chain["relocation_section"] == 2 and chain["target_section"] == 1
    assert chain["addend_index"] == 1 and chain["addend_raw"] == 0xdeadbeef
    assert chain["links"] == [{"address": 0x1024, "word": 0x3c010001,
                               "file_offset": 208, "step_words": 1},
                              {"address": 0x1028, "word": 0x3c020000,
                               "file_offset": 212, "step_words": 0}]
    assert records[-1]["chains"] == 1 and records[-1]["links"] == 2
    data = bytearray(sony)
    struct.pack_into("<I", data, 212, 0x3c02ffff)
    path.write_bytes(data)
    run(path, success=False, mode="--sony-chains-jsonl", summary="sony_chain_summary")
    struct.pack_into("<I", data, 196, 0xffffffff)
    path.write_bytes(data)
    records = run(path, mode="--irx-libraries-jsonl", summary="irx_library_summary")
    rejected, = only(records, "irx_library_rejected")
    assert rejected["reason"] == "bad_stub" and rejected["file_offset"] == 172
    assert records[-1]["accepted"] == 0 and records[-1]["rejected"] == 1

    # Module records retain both placement provenance and raw names.
    data = bytearray(240)
    data[:16] = ordinary[:16]
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 0xff91, 8, 1, 0, 52, 84, 0,
                     52, 32, 1, 40, 2, 0)
    struct.pack_into("<8I", data, 52, 0x70000080, 164, 0, 0, 28, 28, 0, 4)
    struct.pack_into("<10I", data, 124, 0, 0x70000090, 0, 0, 192, 48, 0, 0, 4, 0)
    struct.pack_into("<6IH", data, 164, 1, 2, 3, 4, 5, 6, 0x102)
    data[190:192] = b'I\0'
    struct.pack_into("<10IH", data, 192, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 0x203)
    data[234:237] = b'\xffE\0'
    path.write_bytes(data)
    records = run(path)
    iop, ee = only(records, "sony_module_metadata")
    assert iop["scope"] == "program" and iop["module_kind"] == "iop"
    assert iop["name_hex"] == "49" and iop["erx"] is None
    assert ee["scope"] == "section" and ee["name_hex"] == "ff45"
    assert ee["version"] == 0x203 and ee["erx"] == {
        "lib_addr": 70, "lib_size": 80, "stub_addr": 90, "stub_size": 100}
    assert records[-1]["modules"] == 2
    data[234:240] = b'XXXXXX'
    path.write_bytes(data)
    run(path, success=False)
