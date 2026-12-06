"""Native DVP-to-VU interchange using a synthetic linked overlay."""
import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path


def fixture():
    data = bytearray(512)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0x1000, 52, 116,
                     0, 52, 32, 1, 40, 5, 1)
    struct.pack_into("<8I", data, 52, 1, 400, 0x1000, 0x8000, 32, 32, 4, 4)
    names = b"\0ovl\0.DVP.ovlytab\0.DVP.ovlystrtab\0"
    data[320:320 + len(names)] = names
    def section(index, name, typ, flags, addr, offset, size):
        struct.pack_into("<10I", data, 116 + index * 40, name, typ, flags, addr,
                         offset, size, 0, 0, 1, 0)
    section(1, 0, 3, 0, 0, 320, len(names))
    section(2, 1, 0x7ffff421, 4, 0, 440, 16)
    section(3, names.index(b".DVP.ovlytab"), 0x7ffff420, 0, 0, 456, 12)
    section(4, names.index(b".DVP.ovlystrtab"), 1, 0, 0x2000, 480, 4)
    struct.pack_into("<4I", data, 400, 0x8000033c, 0x400002ff, 0x8000033c, 0x2ff)
    data[440:456] = b"\x99" * 16
    struct.pack_into("<3I", data, 456, 0x2000, 0x1000, 0x12345678)
    data[480:484] = b"ovl\0"
    return data


def main():
    tool = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp) / "overlay.elf"
        path.write_bytes(fixture())

        def inspect():
            result = subprocess.run([str(tool), "--dvp-jsonl", str(path)],
                                    capture_output=True, text=True, check=True)
            records = [json.loads(line) for line in result.stdout.splitlines()]
            assert all(r["interchange_version"] == 1 for r in records)
            assert records[-1]["kind"] == "dvp_overlay_summary"
            return records

        table, overlay, summary = inspect()
        assert table["section_index"] == 3 and table["file_offset"] == 456
        assert overlay["name_hex"] == "6f766c" and overlay["vma_raw"] == 0x12345678
        assert overlay["payload"] == {"shadow_section": 2, "load_segment": 0,
                                      "file_offset": 400, "size": 16}
        assert overlay["mapping_status"] == "mapped" and summary["mapped"] == 1
        image = fixture()
        struct.pack_into("<H", image, 16, 1)
        path.write_bytes(image)
        _, overlay, summary = inspect()
        assert overlay["mapping_status"] == "not_linked_executable"
        assert overlay["name_hex"] is None and overlay["payload"] is None
        assert summary["unresolved"] == 1
        image = fixture()
        struct.pack_into("<I", image, 460, 0x101c)
        path.write_bytes(image)
        _, overlay, summary = inspect()
        assert overlay["mapping_status"] == "not_file_backed"
        assert overlay["name_hex"] == "6f766c" and overlay["payload"] is None
        image = fixture()
        struct.pack_into("<I", image, 456, 0x3000)
        path.write_bytes(image)
        _, overlay, summary = inspect()
        assert overlay["mapping_status"] == "invalid_strings" and overlay["name_hex"] is None
        image = fixture()
        struct.pack_into("<I", image, 116 + 3 * 40 + 20, 11)
        path.write_bytes(image)
        result = subprocess.run([str(tool), "--dvp-jsonl", str(path)], capture_output=True, text=True)
        assert result.returncode != 0 and "dvp_overlay_summary" not in result.stdout
        path.write_bytes(fixture())
        command = [str(tool), "--dvp-vu-json", str(path), "3", "0", "vu1", "0x100"]
        report = json.loads(subprocess.check_output(command, timeout=30))
        assert report["kind"] == "dvp_vu_candidate"
        assert report["placement"] == "caller_supplied_byte_base"
        assert report["vma_raw"] == 0x12345678
        assert report["file_offset"] == 400 and report["size"] == 16
        assert report["pairs"][0]["pc"] == 0x100
        assert report["pairs"][0]["lower"]["raw"] == 0x8000033c
        command[1] = "--dvp-flow-json"
        report = json.loads(subprocess.check_output(command + ["0x100"], timeout=30))
        assert report["flow"]["nodes"][0]["boundary"] == "end"
        assert report["flow"]["nodes"][0]["delay_pc"] == 0x108
        assert len(report["flow"]["nodes"]) == 1
        command[1] = "--dvp-vu-json"
        assert subprocess.run(command[:-1] + ["0x3ff8"], capture_output=True).returncode != 0
        image = fixture()
        struct.pack_into("<I", image, 116 + 2 * 40 + 8, 0)
        path.write_bytes(image)
        assert subprocess.run(command, capture_output=True).returncode != 0
    print("DVP VU interchange: OK")


if __name__ == "__main__":
    main()
