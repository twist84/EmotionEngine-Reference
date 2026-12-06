"""Explicit linked table candidates, independent mappings and negative evidence."""
import json
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()


def fixture(words, overlap=None):
    data = bytearray(320)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0x1000, 52, 0, 0,
                     52, 32, 3 if overlap is not None else 2, 0, 0, 0)
    struct.pack_into("<8I", data, 52, 1, 160, 0x1000, 0x9000, 32, 64, 5, 4)
    struct.pack_into("<8I", data, 84, 1, 224, 0x2000, 0xa000, 32, 32, 6, 4)
    if overlap is not None:
        struct.pack_into("<8I", data, 116, 1, 288, overlap, 0, 0, 4, 6, 4)
    struct.pack_into(f"<{len(words)}I", data, 224, *words)
    return data


def run(path, *args, success=True):
    result = subprocess.run([str(exe), "--jump-table-json", str(path), *map(str, args)],
                            capture_output=True, text=True, check=False)
    assert (result.returncode == 0) == success, result.stderr
    if not success:
        assert result.stdout == ""
        return None
    record = json.loads(result.stdout)
    assert record["kind"] == "ee_jump_table_candidates"
    assert record["interchange_version"] == 1 and record["evidence"] == "caller_selected_table"
    return record


with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "tables.elf"
    words = [0x1000, 0x1004, 0x1002, 0x2000, 0x1020, 0x101c]
    path.write_bytes(fixture(words))
    report = run(path, "0x2000", 6, "absolute")
    assert report["table_program"] == 1 and report["table_file_offset"] == 224
    assert report["relative_base"] is None
    assert report["table_program_flags"] == 6 and report["relocation_status"] == "complete"
    assert report["relocations"] == []
    entries = report["entries"]
    assert [e["raw"] for e in entries] == words
    assert [e["status"] for e in entries] == [
        "executable_mapping", "executable_mapping", "invalid_range",
        "not_executable", "not_executable", "executable_mapping"]
    assert entries[0]["target_file_offset"] == 160 and entries[0]["target_program"] == 0
    assert entries[4]["target_file_offset"] is None
    assert entries[0]["target_word"] == 0 and entries[0]["target_selector_status"] == "recognized"
    assert entries[4]["target_word"] is None and entries[4]["target_selector_status"] is None
    assert entries[5]["slot_file_offset"] == 244

    path.write_bytes(fixture(words, 0x1004))
    report = run(path, "0x2000", 6, "absolute")
    assert report["entries"][0]["status"] == "executable_mapping"
    assert report["entries"][1]["status"] == "ambiguous"
    path.write_bytes(fixture(words, 0x2004))
    run(path, "0x2000", 6, "absolute", success=False)

    path.write_bytes(fixture([0xfffffffc, 0, 4, 0x1000, 0x80000000]))
    report = run(path, "0x2000", 5, "relative", "0x1004")
    entries = report["entries"]
    assert [e["displacement"] for e in entries] == [-4, 0, 4, 4096, -2147483648]
    assert [e["target"] for e in entries] == [0x1000, 0x1004, 0x1008, 0x2004, None]
    assert entries[-1]["status"] == "address_overflow"
    run(path, "0x2000", 0, "absolute", success=False)
    run(path, "0x2002", 1, "absolute", success=False)
    run(path, "0x2000", 9, "absolute", success=False)
    run(path, "0x2000", 65537, "absolute", success=False)
    run(path, "0x2000", 1, "relative", success=False)
    run(path, "0x2000", 1, "absolute", 0, success=False)
    run(path, "0xfffffffc", 2, "absolute", success=False)
    data = fixture(words)
    struct.pack_into("<H", data, 16, 1)
    path.write_bytes(data)
    run(path, "0x2000", 1, "absolute", success=False)


    def indexed_fixture(gp=False, post=False):
        data = fixture([0x1000, 0x1004, 0x2000])
        # Expand code into unused gap; guard branches to executable +0x30.
        struct.pack_into("<II", data, 52 + 16, 64, 64)
        code = [0x2c820003, 0x1040000a]  # sltiu v0,a0,3; beq v0,zero,+10
        if post:
            code.append(0)
        code += [0x00041880, 0x27852000 if gp else 0x3c050000,
                 0x00653021, 0x8cc70000 if gp else 0x8cc72000,
                 0x00e00008, 0]
        struct.pack_into(f"<{len(code)}I", data, 160, *code)
        return data, code

    def switch(*args, success=True):
        result = subprocess.run([str(exe), "--indexed-switch-json", str(path), "0x1000",
                                 *map(str, args)], capture_output=True, text=True, check=False)
        assert (result.returncode == 0) == success, result.stderr
        if success:
            return json.loads(result.stdout)
        assert not result.stdout

    for post in (False, True):
        data, code = indexed_fixture(post=post)
        path.write_bytes(data)
        report = switch()
        assert report["evidence"] == "indexed_guard_pattern"
        assert report["source_words"] == code and report["fallback"] == 0x1030
        assert report["table_address"] == 0x2000 and report["caller_gp"] is None
        assert report["jump_pc"] == (0x101c if post else 0x1018)
        assert report["entries"][2]["status"] == "not_executable"
        data, code = indexed_fixture(gp=True, post=post)
        path.write_bytes(data)
        switch(success=False)
        report = switch(0)
        assert report["caller_gp"] == 0 and report["table_address"] == 0x2000
        # Incorrect scale register and non-NOP jump delay must reject.
        struct.pack_into("<I", data, 160 + (12 if post else 8), 0x00051880)
        path.write_bytes(data)
        switch(0, success=False)
        data, code = indexed_fixture(post=post)
        struct.pack_into("<I", data, 160 + (len(code) - 1) * 4, 0x24020001)
        path.write_bytes(data)
        switch(success=False)


    def indirect_evidence():
        return json.loads(subprocess.check_output(
            [str(exe), "--indirect-evidence-json", str(path)], timeout=30))

    # Allocated executable section with static LUI/LW/JR and writable slot.
    for extended in (False, True):
        data = fixture([0x1018])
        data.extend(bytes(120))
        struct.pack_into("<I", data, 32, 320)
        struct.pack_into("<HHH", data, 46, 40, 3, 0)
        struct.pack_into("<10I", data, 360, 0, 1, 6, 0x1000, 160, 32, 0, 0, 4, 0)
        struct.pack_into("<10I", data, 400, 0, 1, 3, 0x2000, 224, 32, 0, 0, 4, 0)
        code = [0x3c080000]
        if extended:
            code.append(0x25082000)
        code += [0x8d080000 if extended else 0x8d082000, 0x01000008, 0]
        struct.pack_into(f"<{len(code)}I", data, 160, *code)
        struct.pack_into("<I", data, 184, 0x03e00008)
        path.write_bytes(data)
        evidence = indirect_evidence()
        assert evidence["kind"] == "ee_indirect_evidence"
        assert len(evidence["loads"]) == 1 and evidence["switches"] == []
        load = evidence["loads"][0]
        assert load["start"] == 0x1000 and load["jump_pc"] == (0x100c if extended else 0x1008)
        assert load["slot"]["target"] == 0x1018 and load["slot"]["recognized_selector"]
        assert load["table_program_flags"] == 6 and not load["link"]
        correlation = json.loads(subprocess.check_output(
            [str(exe), "--indirect-target-audit-json", str(path)], timeout=30))
        assert correlation["kind"] == "ee_indirect_target_audit"
        assert correlation["mapped_slots"] == 1 and correlation["invalid_slots"] == 0
        assert correlation["existing_entries"] == 1 and correlation["retained_entries"] == 1
        assert correlation["additional_targets"] == 0
        target = correlation["records"][0]
        assert target["address"] == 0x1018 and target["loaded_slots"] == 1
        assert target["raw_pointer_slots"] == 1 and target["entry_disposition"] == "retain_candidate"
        struct.pack_into("<I", data, 160 + (12 if extended else 8), 0x0100f809)
        path.write_bytes(data)
        assert indirect_evidence()["loads"][0]["link"]
        struct.pack_into("<I", data, 160 + (12 if extended else 8), 0x01200008)
        path.write_bytes(data)
        assert indirect_evidence()["loads"] == []

    # Ordinary linked R_MIPS_32 with an explicit target section.
    data = fixture([0x1000, 0x1004, 0x2000])
    data.extend(bytes(400))
    struct.pack_into("<I", data, 32, 320)
    struct.pack_into("<HHH", data, 46, 40, 5, 0)
    def section(i, *words):
        struct.pack_into("<10I", data, 320 + i * 40, *words)
    section(1, 0, 1, 3, 0x2000, 224, 32, 0, 0, 4, 0)
    section(2, 0, 3, 0, 0, 520, 1, 0, 0, 1, 0)
    section(3, 0, 2, 0, 0, 528, 32, 2, 1, 4, 16)
    section(4, 0, 9, 0, 0, 560, 24, 3, 1, 4, 8)
    struct.pack_into("<6I", data, 560, 0x2000, 0x102, 0x2004, 0x104, 0x2010, 0x102)
    path.write_bytes(data)
    report = run(path, "0x2000", 3, "absolute")
    assert report["relocation_status"] == "complete" and report["relocations_examined"] == 3
    assert report["relocations"] == [{"slot_address": 0x2000, "relocation_section": 4,
        "relocation_index": 0, "target_section": 1, "symbol_table": 3,
        "info": 0x102, "symbol_index": 1, "type": 2, "explicit_addend": None}]
    assert [(x["slot_address"], x["type"]) for x in report["other_relocations"]] == [(0x2004, 4)]
    # Section-to-segment mapping disagreement prevents correlation.
    struct.pack_into("<I", data, 320 + 40 + 16, 228)
    path.write_bytes(data)
    report = run(path, "0x2000", 3, "absolute")
    assert report["relocations"] == [] and report["other_relocations"] == []
    # Malformed symbol index must not yield a misleading partial result.
    struct.pack_into("<I", data, 320 + 40 + 16, 224)
    struct.pack_into("<I", data, 580, 0x902)
    path.write_bytes(data)
    report = run(path, "0x2000", 3, "absolute")
    assert report["relocation_status"] == "malformed" and report["relocations"] == []
    assert report["other_relocations"] == []


    def scan_switches(*args):
        result = subprocess.run([str(exe), "--scan-switches-jsonl", str(path),
                                 *map(str, args)], capture_output=True, text=True, check=True)
        records = [json.loads(line) for line in result.stdout.splitlines()]
        assert records[-1]["kind"] == "ee_switch_scan_summary"
        assert records[-1]["complete"] is True
        return records

    data, code = indexed_fixture()
    # No section table: intentionally no speculative segment scan.
    path.write_bytes(data)
    assert scan_switches()[-1]["sites"] == 0
    data.extend(bytes(160))
    struct.pack_into("<I", data, 32, 320)
    struct.pack_into("<HHH", data, 46, 40, 3, 0)
    struct.pack_into("<10I", data, 360, 0, 1, 6, 0x1000, 160, 64, 0, 0, 4, 0)
    struct.pack_into("<10I", data, 400, 0, 1, 6, 0x1000, 160, 64, 0, 0, 4, 0)
    path.write_bytes(data)
    records = scan_switches()
    assert len(records) == 2 and records[0]["source_words"] == code
    assert records[-1]["sites"] == 1 and records[-1]["entries"] == 3
    assert records[-1]["words_examined"] == 32
    combined = indirect_evidence()
    assert len(combined["switches"]) == 1
    assert [x["target"] for x in combined["switches"][0]["slots"]] == [0x1000, 0x1004, 0x2000]
    assert "relocations" not in records[0]
    # Conflicting section-to-segment offset and non-executable section.
    struct.pack_into("<I", data, 360 + 16, 164)
    struct.pack_into("<I", data, 400 + 8, 2)
    path.write_bytes(data)
    assert scan_switches()[-1]["sections_rejected"] == 1
    assert scan_switches()[-1]["sites"] == 0


    # Relative dispatch uses the still-live base register, not the slot address.
    for post in (False, True):
        for use_gp in (False, True):
            data, code = indexed_fixture(gp=use_gp, post=post)
            # addu a3,a3,a1 before jr a3
            code.insert(-2, 0x00e53821)
            raw = [0xfffff000, 0xfffff004, 0] if use_gp else [0x1000, 0x1004, 0x2000]
            struct.pack_into("<3I", data, 224, *raw)
            struct.pack_into(f"<{len(code)}I", data, 160, *code)
            path.write_bytes(data)
            args = (0,) if use_gp else ()
            report = switch(*args)
            assert report["encoding"] == "signed_relative32"
            assert report["relative_base"] == (0x2000 if use_gp else 0)
            assert report["source_words"] == code
            assert report["jump_pc"] == (0x1020 if post else 0x101c)
            assert [e["target"] for e in report["entries"]] == [0x1000, 0x1004, 0x2000]
            data.extend(bytes(160))
            struct.pack_into("<I", data, 32, 320)
            struct.pack_into("<HHH", data, 46, 40, 2, 0)
            struct.pack_into("<10I", data, 360, 0, 1, 6, 0x1000, 160, 64, 0, 0, 4, 0)
            path.write_bytes(data)
            assert scan_switches(*args)[0]["encoding"] == "signed_relative32"
            # Wrong base operand in final ADDU.
            struct.pack_into("<I", data, 160 + (len(code) - 3) * 4, 0x00e63821)
            path.write_bytes(data)
            switch(*args, success=False)
            # Base clobbered by address ADDU (and used by LW).
            code[-3] = 0x00e53821
            scale_index = 3 if post else 2
            code[scale_index + 2] = 0x00652821
            code[scale_index + 3] = (code[scale_index + 3] & ~(31 << 21)) | (5 << 21)
            struct.pack_into(f"<{len(code)}I", data, 160, *code)
            path.write_bytes(data)
            switch(*args, success=False)


    # Independent overlapping section evidence: never convert it to code proof.
    data = fixture([0x1000, 0x1004, 0x2000])
    data.extend(bytes(320))
    struct.pack_into("<I", data, 32, 320)
    struct.pack_into("<HHH", data, 46, 40, 6, 0)
    struct.pack_into("<10I", data, 360, 0, 1, 2, 0x2000, 224, 32, 0, 0, 4, 0)
    struct.pack_into("<10I", data, 400, 0, 1, 6, 0x1000, 160, 32, 0, 0, 4, 0)
    struct.pack_into("<10I", data, 440, 0, 1, 2, 0x1000, 164, 32, 0, 0, 4, 0)
    struct.pack_into("<10I", data, 480, 0, 8, 3, 0x1004, 0, 4, 0, 0, 4, 0)
    struct.pack_into("<10I", data, 520, 0, 1, 2, 0x2004, 228, 4, 0, 0, 4, 0)
    path.write_bytes(data)
    report = run(path, "0x2000", 3, "absolute")
    assert report["section_status"] == "complete"
    observations = report["section_observations"]
    assert [(x["slot_address"], x["section"], x["relation"]) for x in observations] == [
        (None, 1, "consistent"), (None, 5, "partial_overlap"),
        (0x2000, 2, "consistent"), (0x2000, 3, "file_disagreement"),
        (0x2004, 2, "consistent"), (0x2004, 3, "file_disagreement"),
        (0x2004, 4, "non_file_backed")]
    assert observations[2]["flags"] == 6 and observations[3]["flags"] == 2
    assert report["entries"][0]["status"] == "executable_mapping"


    # LUI/ADDIU materialization and symmetric BEQ operands.
    for post in (False, True):
        for relative in (False, True):
            data, code = indexed_fixture(post=post)
            scale_index = 3 if post else 2
            code[1] = 0x1002000a  # beq zero,v0,+10
            code.insert(scale_index + 2, 0x24a52000)  # addiu a1,a1,0x2000
            code[scale_index + 4] = 0x8cc70000
            if relative:
                code.insert(-2, 0x00e53821)
                struct.pack_into("<3I", data, 224, 0xfffff000, 0xfffff004, 0)
            struct.pack_into(f"<{len(code)}I", data, 160, *code)
            path.write_bytes(data)
            report = switch()
            assert report["table_address"] == 0x2000
            assert report["source_words"] == code
            assert report["relative_base"] == (0x2000 if relative else None)
            assert [e["target"] for e in report["entries"]] == [0x1000, 0x1004, 0x2000]
            data.extend(bytes(160))
            struct.pack_into("<I", data, 32, 320)
            struct.pack_into("<HHH", data, 46, 40, 2, 0)
            struct.pack_into("<10I", data, 360, 0, 1, 6, 0x1000, 160, 64, 0, 0, 4, 0)
            path.write_bytes(data)
            assert scan_switches()[0]["source_words"] == code
            # ADDIU from a different register cannot materialize this base.
            struct.pack_into("<I", data, 160 + (scale_index + 2) * 4, 0x24852000)
            path.write_bytes(data)
            switch(success=False)


    # RELA: preserve raw non-R_MIPS_32 types and signed explicit addends.
    data = fixture([0x1000, 0x1004, 0x2000])
    data.extend(bytes(400))
    struct.pack_into("<I", data, 32, 320)
    struct.pack_into("<HHH", data, 46, 40, 5, 0)
    section(1, 0, 1, 3, 0x2000, 224, 32, 0, 0, 4, 0)
    section(2, 0, 3, 0, 0, 520, 1, 0, 0, 1, 0)
    section(3, 0, 2, 0, 0, 528, 32, 2, 1, 4, 16)
    section(4, 0, 4, 0, 0, 560, 48, 3, 1, 4, 12)
    struct.pack_into("<12I", data, 560, 0x2000, 0x103, 0xfffffffc,
                     0x2004, 0x10c, 8, 0x2008, 0x102, 16, 0x2000, 0x100, 0)
    path.write_bytes(data)
    report = run(path, "0x2000", 3, "absolute")
    assert [(x["type"], x["explicit_addend"]) for x in report["relocations"]] == [(2, 16)]
    assert [(x["type"], x["explicit_addend"]) for x in report["other_relocations"]] == [(3, -4), (12, 8)]
    assert [x["raw"] for x in report["entries"]] == [0x1000, 0x1004, 0x2000]
    # Unscoped relocation sections are not silently associated with a table.
    struct.pack_into("<I", data, 480 + 28, 0)
    path.write_bytes(data)
    report = run(path, "0x2000", 3, "absolute")
    assert report["relocations"] == [] and report["other_relocations"] == []


    # Lexical evidence in both executable and non-executable mappings.
    data = fixture([0x1010, 0x2010, 0x1002, 0x1020])
    path_bytes = b"asset/test.bin\x00"
    data[176:176 + len(path_bytes)] = path_bytes
    data[240:240 + len(path_bytes)] = path_bytes
    path.write_bytes(data)
    report = run(path, "0x2000", 4, "absolute")
    assert report["data_status"] == "complete"
    observations = report["target_data_observations"]
    assert [x["path_like_bytes"] for x in observations] == [14, 14, None, None]
    assert [x["program_flags"] for x in observations] == [5, 6, None, None]
    assert [x["mapping_error"] for x in observations] == [None, None, "invalid_range", "not_file_backed"]
    assert [x["file_offset"] for x in observations] == [176, 240, None, None]
    assert [x["status"] for x in report["entries"]] == [
        "executable_mapping", "not_executable", "invalid_range", "not_executable"]
    # First word is unique, but a later byte overlaps a BSS mapping.
    data = fixture([0x1010], 0x1014)
    data[176:176 + len(path_bytes)] = path_bytes
    path.write_bytes(data)
    report = run(path, "0x2000", 1, "absolute")
    assert report["target_data_observations"][0]["path_like_bytes"] is None
    assert report["entries"][0]["status"] == "executable_mapping"
    # A path without a terminator or with no directory separator is not a hint.
    for value in (b"asset/test.binXX", b"just_a_file.bin\x00", b"asset/test.b!n\x00"):
        data = fixture([0x1010])
        data[176:192] = value.ljust(16, b"X")
        path.write_bytes(data)
        assert run(path, "0x2000", 1, "absolute")["target_data_observations"][0]["path_like_bytes"] is None
