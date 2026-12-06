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
    entries = report["entries"]
    assert [e["raw"] for e in entries] == words
    assert [e["status"] for e in entries] == [
        "executable_mapping", "executable_mapping", "invalid_range",
        "not_executable", "not_executable", "executable_mapping"]
    assert entries[0]["target_file_offset"] == 160 and entries[0]["target_program"] == 0
    assert entries[4]["target_file_offset"] is None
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
