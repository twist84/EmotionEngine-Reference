"""Actual CLI metadata tests. No private executable or compiler required."""
import json
import pathlib
import struct
import subprocess
import sys
import tempfile

MARKER = b"MW MIPS C Compiler (2.4.1.01)"
NAMES = b"\0.comment\0.shstrtab\0main\0.debug\0.mdebug\0"


def fixture(comments, second=b""):
    # ELF32/MIPS, no program table. Mixed WAX data contains a decoy marker.
    data = bytearray(512)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16,
                     2, 8, 1, 0, 0, 64, 0x20920024, 52, 0, 0, 40, 8, 1)
    data[384:384+len(NAMES)] = NAMES
    data[448:448+len(MARKER)] = MARKER
    data.extend(comments)
    second_offset = len(data)
    data.extend(second)

    def section(index, name, typ, flags, offset, size):
        struct.pack_into("<10I", data, 64+40*index, NAMES.index(name),
                         typ, flags, 0, offset, size, 0, 0, 1, 0)

    section(1, b".shstrtab", 3, 0, 384, len(NAMES))
    section(2, b".comment", 1, 0, 512, len(comments))
    section(3, b"\0", 1, 7, 448, len(MARKER))
    section(4, b"main", 1, 7, 448, len(MARKER))
    section(5, b".debug", 1, 0, 448, 0)
    section(6, b".mdebug", 1, 0, 448, 0)
    section(7, b".comment", 1, 0, second_offset, len(second))
    return data


def main():
    tool = sys.argv[1]
    with tempfile.TemporaryDirectory() as temp:
        path = pathlib.Path(temp) / "sample.elf"

        def run(data, success=True):
            path.write_bytes(data)
            p = subprocess.run([tool, str(path)], capture_output=True, check=False)
            assert (p.returncode == 0) == success, p.stderr
            if not success:
                assert not p.stdout
                return None
            return json.loads(p.stdout)

        comments = b"\0"+MARKER+b"\0PlayStation2\0\xff\0"+MARKER
        report = run(fixture(comments, b"MW MIPS C Compiler (00.1.2.3)\0"))
        assert report["kind"] == "elf_toolchain_observations"
        assert report["interchange_version"] == 1 and report["compiler_version"] is None
        assert [report[x] for x in ("comment_sections", "named_main", "file_backed_wax",
                                   "unnamed_file_backed_wax", "named_debug", "named_mdebug")] == [2,1,2,1,1,1]
        rows = report["comments"]
        assert len(rows) == 6
        assert rows[0]["bytes_hex"] == "" and rows[0]["terminated"]
        assert rows[1] == {"section_index": 2, "file_offset": 513, "bytes_hex": MARKER.hex(),
                           "terminated": True, "classification": "mw_mips_linker_marker_candidate",
                           "marker_version_text": "2.4.1.01"}
        assert rows[2]["classification"] == "ps2_platform_marker"
        assert rows[3]["bytes_hex"] == "ff"
        assert not rows[4]["terminated"] and rows[4]["classification"] == "other"
        assert rows[5]["section_index"] == 7 and rows[5]["marker_version_text"] == "00.1.2.3"
        empty = run(fixture(b""))
        assert not empty["comments"]  # Decoy marker in executable storage is not scanned.
        run(fixture(b"\0"*65537), False)
        run(fixture(b"x"*(1024*1024+1)), False)
        malformed = fixture(MARKER+b"\0")
        struct.pack_into("<I", malformed, 64+2*40+4, 8)  # NOBITS .comment
        run(malformed, False)
        malformed = fixture(b"")
        struct.pack_into("<I", malformed, 64+2*40, 0xffffffff)
        run(malformed, False)
        run(b"\x7fELF", False)
        print("ELF toolchain metadata: bounded sections, raw strings and non-attribution OK")


if __name__ == "__main__":
    main()
