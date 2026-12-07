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

with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "debug.elf"
    data = bytearray(380)
    data[:16] = ordinary[:16]
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0, 0, 52, 0,
                     52, 0, 0, 40, 3, 1)
    names = b"\0.mdebug\0"
    struct.pack_into("<10I", data, 92, 0, 3, 0, 0, 172, len(names), 0, 0, 1, 0)
    struct.pack_into("<10I", data, 132, 1, 1, 0, 0, 184, 96, 0, 0, 4, 0)
    data[172:172 + len(names)] = names
    struct.pack_into("<HH", data, 184, 0x7009, 0x100)
    struct.pack_into("<2I", data, 184 + 24, 1, 280)
    struct.pack_into("<2I", data, 184 + 32, 1, 332)
    struct.pack_into("<2I", data, 184 + 88, 1, 344)
    struct.pack_into("<2I", data, 280, 0x100000, 0)
    struct.pack_into("<IHH", data, 280 + 32, 64, 29, 31)
    bits = (0x8f324 << 12) | (1 << 6) | 6
    struct.pack_into("<3I", data, 332, 4, 0x100000, bits)
    struct.pack_into("<4I", data, 344, 0xfeedface, 8, 0x1234, 0x123000)
    path.write_bytes(data)
    records = run(path, mode="--mdebug-jsonl", summary="mdebug_summary")
    header, procedure, local, external, summary = records
    assert header["kind"] == "mdebug_header" and header["magic"] == 0x7009
    assert header["section_size"] == 96 and header["version_stamp"] == 0x100
    tables = {t["name"]: t for t in header["tables"]}
    assert tables["procedures"]["file_offset"] == 280 and tables["procedures"]["bytes"] == 52
    assert tables["optimization"]["stride"] is None and tables["optimization"]["bytes"] is None
    assert procedure["record_hex"] == data[280:332].hex()
    assert procedure["frame_register_raw"] == 29 and procedure["return_register_raw"] == 31
    assert local["table"] == "locals" and local["bits_raw"] == bits and local["stabs_code"] == 0x24
    assert local["record_hex"] == data[332:344].hex()
    assert external["table"] == "externals" and external["record_hex"] == data[344:360].hex()
    assert external["stabs_code"] is None and external["file_offset"] == 344
    assert summary["procedures"] == summary["locals"] == summary["externals"] == 1
    # Invalid absolute table offset: never repair it relative to the section.
    struct.pack_into("<I", data, 184 + 28, 0xfffffff0)
    path.write_bytes(data)
    run(path, success=False, mode="--mdebug-jsonl", summary="mdebug_summary")

# Ordinary ET_REL halfword association, independent from the Sony fixture.
with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "halves.o"
    data = bytearray(384)
    data[:16] = ordinary[:16]
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 1, 8, 1, 0, 0, 52, 0,
                     52, 0, 0, 40, 5, 0)
    data[252:266] = b"\0foo\0_gp_disp\0"
    struct.pack_into("<10I", data, 92, 0, 3, 0, 0, 252, 14, 0, 0, 1, 0)
    struct.pack_into("<10I", data, 132, 0, 2, 0, 0, 272, 32, 1, 0, 4, 16)
    struct.pack_into("<I", data, 272, 1)
    struct.pack_into("<I", data, 288, 5)
    struct.pack_into("<10I", data, 172, 0, 9, 0, 0, 336, 48, 2, 4, 4, 8)
    struct.pack_into("<10I", data, 212, 0, 1, 6, 0, 304, 24, 0, 0, 4, 0)
    struct.pack_into("<6I", data, 304, 0x3c080001, 0x2508ffff,
                     0x25088000, 0x3c090002, 0x3c1c0000, 0x279c0000)
    struct.pack_into("<12I", data, 336, 0, 5, 4, 6, 8, 6,
                     12, 5, 16, 0x105, 20, 0x106)

    def halves(image, success=True, mode="--mips-rel-halves-json"):
        path.write_bytes(image)
        result = subprocess.run([str(exe), mode, str(path)],
                                capture_output=True, check=False)
        assert (result.returncode == 0) == success, result.stderr
        if not success:
            assert not result.stdout
            return None
        return json.loads(result.stdout)

    result = halves(data)
    assert result["kind"] == "mips_rel_half_observations" and result["interchange_version"] == 1
    assert result["address_space"] == "elf_section_relative_byte"
    assert result["pairs"] == 1 and result["examined"] == 6
    rows = result["records"]
    assert [r["association"] for r in rows] == [
        "adjacent_pair", "adjacent_pair", "orphan_lo", "unmatched_hi",
        "special_gp_disp", "special_gp_disp"]
    assert rows[0]["ahl"] == rows[1]["ahl"] == 0xffff
    assert rows[0]["partner_index"] == 1 and rows[1]["partner_index"] == 0
    assert rows[0]["file_offset"] == 304 and rows[2]["ahl"] is None
    def gp_disp(image, section=4, base=0x1000, gp=0x9020, success=True):
        path.write_bytes(image)
        run_result = subprocess.run([str(exe), "--mips-gp-disp-json", str(path),
                                     str(section), hex(base), hex(gp)],
                                    capture_output=True, check=False)
        assert (run_result.returncode == 0) == success, run_result.stderr
        if not success:
            assert not run_result.stdout
            return None
        return json.loads(run_result.stdout)

    gp_report = gp_disp(data)
    assert gp_report["kind"] == "mips_gp_disp_observations" and gp_report["interchange_version"] == 1
    assert gp_report["placement_source"] == "caller_supplied" and not gp_report["unresolved"]
    pair, = gp_report["pairs"]
    assert pair["hi_index"] == 4 and pair["lo_index"] == 5
    assert pair["hi_place"] == 0x1010 and pair["lo_place"] == 0x1014
    assert pair["value"] == 0x8010 and pair["projected_hi"] == 0x3c1c0001
    assert pair["projected_lo"] == 0x279c8010
    gp_disp(data, base=0xfffffff0, success=False)
    gp_disp(data, section=99, success=False)
    gp_disp(ordinary, success=False)
    gp_disp(sony, success=False)
    separated = bytearray(data)
    struct.pack_into("<I", separated, 376, 12)
    gp_report = gp_disp(separated)
    assert not gp_report["pairs"] and len(gp_report["unresolved"]) == 2
    duplicate_gp = bytearray(data)
    struct.pack_into("<I", duplicate_gp, 336, 16)
    gp_report = gp_disp(duplicate_gp)
    assert not gp_report["pairs"] and len(gp_report["unresolved"]) == 2
    def local_got(image, success=True, slot=0x8000, slot_value=0x12350000):
        path.write_bytes(image)
        result = subprocess.run([str(exe), "--mips-local-got-json", str(path),
                                 "3", "0", "0x12348000", "0x10000", hex(slot), hex(slot_value)],
                                capture_output=True, check=False)
        assert (result.returncode == 0) == success, result.stderr
        if not success:
            assert not result.stdout
            return None
        return json.loads(result.stdout)

    got_image = bytearray(data)
    # Local section symbol; GOT16 and LO16 need adjacent relocation records,
    # not adjacent instructions.
    struct.pack_into("<BBH", got_image, 284, 3, 0, 4)
    struct.pack_into("<I", got_image, 340, 9)
    struct.pack_into("<I", got_image, 344, 8)
    struct.pack_into("<I", got_image, 352, 4)
    struct.pack_into("<I", got_image, 304, 0x8f880001)
    struct.pack_into("<I", got_image, 312, 0x2508ffff)
    got = local_got(got_image)
    assert got["kind"] == "mips_local_got_projection" and got["interchange_version"] == 1
    assert got["got_offset"] == 0 and got["lo_offset"] == 8 and got["ahl"] == 0xffff
    assert got["projected_got"] == 0x8f888000 and got["projected_lo"] == 0x25088000
    assert got["page_matches"] and got["slot_aligned"] and got["delta_fits_signed16"]
    got = local_got(got_image, slot=0x18001, slot_value=0x12340000)
    assert not got["page_matches"] and not got["slot_aligned"] and not got["delta_fits_signed16"]
    bad_got = bytearray(got_image)
    struct.pack_into("<I", bad_got, 352, 8)
    local_got(bad_got, success=False)
    bad_got = bytearray(got_image)
    struct.pack_into("<I", bad_got, 348, 0x106)
    local_got(bad_got, success=False)
    local_got(data, success=False)
    local_got(ordinary, success=False)
    local_got(sony, success=False)
    extended_mode = "--mips-rel-extended-halves-json"
    repeated = bytearray(data)
    struct.pack_into("<4I", repeated, 304, 0x3c080001, 0x3c090002, 0x2508ffff, 0x25088000)
    struct.pack_into("<I", repeated, 348, 5)
    struct.pack_into("<I", repeated, 364, 6)
    ext = halves(repeated, mode=extended_mode)
    assert ext["kind"] == "mips_rel_extended_half_observations"
    assert ext["repeated_runs"] == 1 and ext["repeated_highs"] == 2
    e = [r["extended"] for r in ext["records"]]
    assert e[0]["ahl"] == 0xffff and e[1]["ahl"] == 0x1ffff
    assert e[2]["high_indices"] == [0, 1] and e[2]["ahl"] is None
    assert e[3]["status"] == "orphan_ambiguous_high" and e[3]["signed_low"] == -32768
    # Preserve every strict record byte-for-byte in the extended projection.
    strict = halves(repeated)
    assert [{k: v for k, v in r.items() if k != "extended"} for r in ext["records"]] == strict["records"]
    struct.pack_into("<I", repeated, 308, 0x3c090001)
    e = [r["extended"] for r in halves(repeated, mode=extended_mode)["records"]]
    assert e[3]["status"] == "orphan_prior_high" and e[3]["ahl"] == 0x8000
    duplicate_orphan = bytearray(repeated)
    struct.pack_into("<I", duplicate_orphan, 360, 8)
    e = [r["extended"] for r in halves(duplicate_orphan, mode=extended_mode)["records"]]
    assert e[3]["status"] == "orphan_unknown_high" and e[3]["ahl"] is None
    gap = bytearray(repeated)
    struct.pack_into("<I", gap, 348, 2)
    ext = halves(gap, mode=extended_mode)
    assert ext["repeated_runs"] == 0
    assert ext["records"][0]["extended"]["status"] == "unresolved"
    assert ext["records"][1]["extended"]["status"] == "orphan_unknown_high"
    struct.pack_into("<I", repeated, 348, 0x105)
    ext = halves(repeated, mode=extended_mode)
    assert ext["rejected_runs"] >= 1 and ext["records"][0]["extended"]["status"] == "rejected_high_run"
    struct.pack_into("<I", repeated, 348, 5)
    struct.pack_into("<I", repeated, 344, 0)
    ext = halves(repeated, mode=extended_mode)
    assert ext["records"][0]["extended"]["status"] == "rejected_high_run"
    struct.pack_into("<I", data, 340, 0x205)
    halves(data, success=False)
    struct.pack_into("<I", data, 340, 5)
    struct.pack_into("<I", data, 344, 3)
    result = halves(data)
    assert result["pairs"] == 0 and result["records"][1]["association"] == "invalid_site"
    halves(ordinary, success=False)
    halves(sony, success=False)

# Standalone field projection: terms are explicit, no ELF or linker state.
def field(kind, raw, symbol=0, place=0, ea=0, got=0, literal=0, model="external", success=True):
    result = subprocess.run([str(exe), "--mips-field-json",
                             *map(hex, (kind, raw, symbol, place, ea, got, literal)), model],
                            capture_output=True, check=False)
    assert (result.returncode == 0) == success, result.stderr
    if not success:
        assert not result.stdout
        return None
    report = json.loads(result.stdout)
    assert report["kind"] == "mips_field_projection" and report["terms_source"] == "caller_supplied"
    return report

assert field(0, 0xdeadbeef)["projected"] == 0xdeadbeef
assert field(1, 0xffff, symbol=1)["projected"] == 0
assert field(1, 0x7fff, symbol=1)["fits_signed16"] is False
assert field(2, 0xffffffff, symbol=1)["projected"] == 0
assert field(3, 1, symbol=4, ea=8)["projected"] == 0xfffffffd
jump = field(4, 0x0bffffff, symbol=4, place=0x0ffffffc)
assert jump["projected"] == 0x08000000 and jump["jump_region_matches"] is False
assert jump["decoded_jump_target"] == 0x10000000
assert field(4, 0x08000000, symbol=4, place=0x10000000, model="local")["decoded_jump_target"] == 0x10000004
assert field(4, 0x08000000, symbol=3)["aligned"] is False
assert field(8, 0xc780ffff, literal=4, model="local")["projected"] == 0xc7800003
for kind in (9, 11):
    assert field(kind, 0x8f990001, got=0xffff8000)["projected"] == 0x8f998000
for kind in (21, 30):
    assert field(kind, 0x3c080001, got=0x8000)["projected"] == 0x3c080002
for kind in (22, 31):
    assert field(kind, 0x25080000, got=0x1234abcd)["projected"] == 0x2508abcd
assert field(10, 0x1000ffff, symbol=8, model="pc16-scaled")["projected"] == 0x10000001
assert field(10, 0x1000ffff, symbol=8, model="pc16-unscaled")["projected"] == 0x10000007
assert field(10, 0x10000000, symbol=0x20000, model="pc16-scaled")["fits_signed16"] is False
assert field(10, 0x10000000, symbol=3, model="pc16-scaled")["aligned"] is False
field(1, 0x10000, success=False)
field(9, 0, model="local", success=False)
field(10, 0, success=False)
field(250, 0, success=False)
