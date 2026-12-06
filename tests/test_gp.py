"""Native GP provenance and mapped indirect-target tests."""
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
                     0, 52, 32, 2, 40, 4, 1)
    struct.pack_into("<8I", data, 52, 1, 320, 0x1000, 0, 32, 32, 5, 4)
    struct.pack_into("<8I", data, 84, 0x70000000, 352, 0, 0, 24, 24, 4, 4)
    names = b"\0_gp\0_GP\0"
    data[280:280+len(names)] = names
    struct.pack_into("<10I", data, 156, 0, 3, 0, 0, 280, len(names), 0, 0, 1, 0)
    struct.pack_into("<10I", data, 196, 0, 0x70000006, 0, 0, 376, 24, 0, 0, 4, 0)
    struct.pack_into("<10I", data, 236, 0, 2, 0, 0, 400, 48, 1, 0, 4, 16)
    struct.pack_into("<I", data, 372, 0x1008)
    struct.pack_into("<I", data, 396, 0x1008)
    struct.pack_into("<IIIBBH", data, 416, 1, 0x100c, 0, 0x10, 0, 0xfff1)
    struct.pack_into("<IIIBBH", data, 432, 5, 0x1010, 0, 0x10, 0, 0)
    struct.pack_into("<4I", data, 320, 0x03800008, 0, 0, 0)
    return data


def main():
    tool = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as temp:
        image = Path(temp) / "gp.elf"
        image.write_bytes(fixture())
        def run(*args):
            return json.loads(subprocess.check_output([str(tool), args[0], str(image), *args[1:]], timeout=30))
        report = run("--gp-json")
        assert report["kind"] == "ee_gp_candidates"
        assert report["conflicting_values"] is True
        assert [x["value"] for x in report["candidates"]] == [0x1008, 0x1008, 0x100c]
        assert [x["source"] for x in report["candidates"]] == ["program_reginfo", "section_reginfo", "symbol"]
        assert report["candidates"][2]["name"] == "_gp"
        node = run("--ee-flow-json", "0x1000", "0x1008")["nodes"][0]
        assert node["indirect_low_word_candidate"] == 0x1008
        assert node["indirect_executable_mapping"] is True and node["successors"] == []
        node = run("--ee-flow-json", "0x1000", "0x2000")["nodes"][0]
        assert node["indirect_executable_mapping"] is False
        node = run("--ee-flow-json", "0x1000")["nodes"][0]
        assert node["indirect_executable_mapping"] is None
        malformed = fixture()
        struct.pack_into("<I", malformed, 84 + 16, 20)
        image.write_bytes(malformed)
        assert subprocess.run([str(tool), "--gp-json", str(image)], capture_output=True).returncode != 0
    print("GP provenance and indirect mapping: OK")


if __name__ == "__main__":
    main()
