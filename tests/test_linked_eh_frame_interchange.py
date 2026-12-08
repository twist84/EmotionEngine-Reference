"""Original synthetic linked ELF32 fixture and actual unwind JSON CLI contract."""
import json
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()


def fixture():
    data = bytearray(768)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0x1000,
                     52, 116, 0x20920021, 52, 32, 2, 40, 5, 1)
    struct.pack_into("<8I", data, 52, 1, 400, 0x1000, 0, 32, 32, 5, 4)
    struct.pack_into("<8I", data, 84, 1, 480, 0x2000, 0, 84, 84, 4, 4)
    names = b"\0.eh_frame\0.text\0.vutext\0"
    data[640:640 + len(names)] = names
    sections = [
        (0, 3, 0, 0, 640, len(names)),
        (1, 1, 2, 0x2000, 480, 84),
        (11, 1, 6, 0x1000, 400, 16),
        (17, 1, 6, 0x1010, 416, 16),
    ]
    for i, section in enumerate(sections, 1):
        struct.pack_into("<10I", data, 116 + 40 * i, *section, 0, 0, 4, 0)
    struct.pack_into("<2I", data, 480, 16, 0)
    data[488:500] = bytes([1, 122, 82, 0, 1, 124, 31, 1, 0, 0, 0, 0])
    for i, start in enumerate([0x1000, 0x1010, 0x3000]):
        at = 500 + i * 20
        struct.pack_into("<4I", data, at, 16, at + 4 - 480, start, 8)
    return data


with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "sample.elf"

    def run(data, success=True, diagnostic=None):
        path.write_bytes(data)
        process = subprocess.run([str(exe), "--eh-frame-json", str(path)],
                                 capture_output=True, text=True, check=False)
        assert (process.returncode == 0) == success, process.stderr
        if not success:
            assert not process.stdout
            assert diagnostic in process.stderr, process.stderr
            return None
        report = json.loads(process.stdout)
        assert report["kind"] == "ee_linked_eh_frame"
        assert report["interchange_version"] == 1
        assert report["coordinate_space"] == "linked_virtual_bytes"
        return report

    data = fixture()
    report = run(data)
    assert run(data) == report
    assert report["state"] == "observed"
    assert report["profile"]["kind"] == "abi2_executable"
    assert report["profile"]["raw_flags"] == 0x20920021
    assert report["section_index"] == 2 and report["program_index"] == 1
    frame = report["frame"]
    assert frame["section_file_offset"] == "480"
    assert frame["section_address"] == 0x2000
    assert frame["terminator_offset"] == 80
    assert frame["uninterpreted_trailing_bytes"] == 0
    cie, = frame["cies"]
    assert cie["augmentation"] == "z_r" and cie["data_alignment"] == -4
    assert cie["raw_personality"] is None and cie["return_register"] == 31
    assert [row["record_offset"] for row in frame["fdes"]] == [20, 40, 60]
    assert [row["start"] for row in frame["fdes"]] == [0x1000, 0x1010, 0x3000]
    assert [row["end"] for row in frame["fdes"]] == [0x1008, 0x1018, 0x3008]
    assert all(row["raw_range"] == 8 and row["raw_lsda"] is None
               and row["cie_offset"] == 0 for row in frame["fdes"])
    mappings = report["mappings"]
    assert [row["fde_index"] for row in mappings] == [0, 1, 2]
    assert [row["section_scope"] for row in mappings] == [
        "ee_text_hint", "vu_text_hint", "no_overlap"]
    assert [row["file_offset"] for row in mappings] == ["400", "416", None]
    assert mappings[2]["mapping_error"] == "not_executable"
    assert mappings[2]["program_index"] is None

    data = fixture()
    struct.pack_into("<I", data, 36, 0x20924000)
    run(data, False, "frame_error=unsupported_encoding")
    data[496] = 3  # Fixed 32-bit encoding does not depend on native width.
    assert run(data)["profile"]["kind"] == "eabi64_executable"
    struct.pack_into("<I", data, 196, 0)
    missing = run(data)
    assert missing["state"] == "missing_section" and missing["frame"] is None
    assert missing["mappings"] == [] and missing["section_index"] is None

    data = fixture()
    struct.pack_into("<H", data, 50, 0)
    assert run(data)["state"] == "unavailable_names"
    data = fixture()
    data[488] = 2
    run(data, False, "frame_error=unsupported_version section_offset=8")
    data = fixture()
    struct.pack_into("<I", data, 212, 484)
    run(data, False, "offset_mismatch")
    data = fixture()
    struct.pack_into("<I", data, 36, 0x20920000)
    run(data, False, "unsupported_profile")
