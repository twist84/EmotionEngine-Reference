"""Independent ET_REL/ET_EXEC coverage CLI, including rejected observations."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def image(linked=False, ambiguous=False, empty=False):
    b = bytearray(1024)
    b[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", b, 16, 2 if linked else 1, 8, 1,
                     0, 52 if linked else 0, 128, 0, 52,
                     32 if linked else 0, (2 if ambiguous else 1) if linked else 0,
                     40, 5, 0)
    if linked:
        struct.pack_into("<8I", b, 52, 1, 384, 0x1000, 0, 128, 128, 5, 4)
        if ambiguous:
            struct.pack_into("<8I", b, 84, 1, 0, 0x1000, 0, 0, 64, 6, 4)
    entries = [] if empty else [
        (0, 32, 1), (4, 4, 1), (12, 4, 1), (0, 32, 1),
        (40, 4, 1), (36, 0, 1), (0, 8, 2), (0, 4, 0),
        (60, 8, 1)]
    for i, section in enumerate((
        (0, 1, 6, 0x1000 if linked else 0, 384, 64, 0, 0, 4, 0),
        (0, 1, 6, 0x1040 if linked else 0, 448, 64, 0, 0, 4, 0),
        (0, 3, 0, 0, 512, 4, 0, 0, 1, 0),
        (0, 2, 0, 0, 544, (len(entries) + 1) * 16, 3, 1, 4, 16)), 1):
        struct.pack_into("<10I", b, 128 + i * 40, *section)
    b[512:516] = b"\x00x\xff\x00"
    for i, (offset, size, section) in enumerate(entries, 1):
        value = offset + (0x1000 + (section - 1) * 64 if linked and section else 0)
        struct.pack_into("<IIIBBH", b, 544 + i * 16, 1, value, size, 0x12, 0, section)
    return b


def invoke(tool, mode, path):
    return subprocess.run([tool, mode, str(path)], capture_output=True, check=False)


def read(tool, mode, path):
    r = invoke(tool, mode, path)
    assert r.returncode == 0, r.stderr
    return json.loads(r.stdout)


def main(tool):
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "input.elf"
        for linked in (False, True):
            path.write_bytes(image(linked))
            inventory = read(tool, "--symbols", path)
            coverage = read(tool, "--coverage", path)
            assert coverage["kind"] == "symbol_interval_coverage"
            assert coverage["interchange_version"] == 1
            assert coverage["coordinate_space"] == "section_relative_bytes"
            assert coverage["symbol_inventory"] == inventory
            assert coverage["range_records"] == [0, 1, 2, 3, 4, 6]
            assert inventory["records"][5]["status"] == "entry_only"
            assert inventory["records"][7]["status"] == "undefined"
            assert inventory["records"][8]["status"] == "invalid_range"
            assert inventory["records"][0]["name_hex"] == "78ff"
            assert coverage["spaces"] == [
                dict(section=1, begin=0, end=44, covered_bytes=36,
                     overlap_bytes=32, gap_bytes=8, components=2),
                dict(section=2, begin=0, end=8, covered_bytes=8,
                     overlap_bytes=0, gap_bytes=0, components=1)]
            assert coverage["segments"] == [
                dict(section=1, begin=lo, end=hi, members=members)
                for lo, hi, members in [
                    (0, 4, [0, 3]), (4, 8, [0, 1, 3]), (8, 12, [0, 3]),
                    (12, 16, [0, 2, 3]), (16, 32, [0, 3]),
                    (32, 40, []), (40, 44, [4])]] + [
                dict(section=2, begin=0, end=8, members=[5])]
        path.write_bytes(image(True, ambiguous=True))
        coverage = read(tool, "--coverage", path)
        assert coverage["range_records"] == [6]
        assert coverage["spaces"][0]["section"] == 2
        assert coverage["symbol_inventory"]["records"][0]["status"] == "mapping_conflict"
        path.write_bytes(image(empty=True))
        coverage = read(tool, "--coverage", path)
        assert not coverage["range_records"] and not coverage["spaces"] and not coverage["segments"]
        malformed = image()
        struct.pack_into("<I", malformed, 128 + 4 * 40 + 36, 1)
        for bad in (b"bad", malformed):
            path.write_bytes(bad)
            r = invoke(tool, "--coverage", path)
            assert r.returncode != 0 and not r.stdout
        # Existing CLI rejects malformed inputs as before.
        assert invoke(tool, "--symbols", path).returncode != 0


if __name__ == "__main__":
    main(sys.argv[1])
