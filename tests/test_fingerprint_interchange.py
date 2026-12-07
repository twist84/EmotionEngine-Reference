"""Actual JSON CLI contract against an independent small ELF32 fixture."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

def fixture(raw, addend):
    b = bytearray(336)
    b[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", b, 16, 1, 8, 1, 0, 0, 52, 0, 52, 0, 0, 40, 5, 0)
    def section(index, kind, flags, offset, size, link=0, info=0, align=1, stride=0):
        struct.pack_into("<10I", b, 52 + 40 * index, 0, kind, flags, 0, offset,
                         size, link, info, align, stride)
    section(1, 1, 6, 252, 12, align=4)
    section(2, 3, 0, 264, 4)
    section(3, 2, 0, 268, 32, 2, 1, 4, 16)
    section(4, 4, 0, 300, 12, 3, 1, 4, 12)
    struct.pack_into("<3I", b, 252, raw, 0x24020001, 0x03e00008)
    b[264:268] = b"\x00x\xff\x00"
    struct.pack_into("<IIIBBH", b, 284, 1, 0, 0, 0x10, 0, 0)
    struct.pack_into("<IIi", b, 300, 0, 0x104, addend)
    return b

def run(tool, path, *args):
    return subprocess.run([tool, str(path), *args], capture_output=True, check=False)

def fnv(values):
    h = 14695981039346656037
    for value in values:
        for byte in struct.pack("<I", value):
            h = ((h ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return f"{h:016x}"

def main(tool):
    with tempfile.TemporaryDirectory() as d:
        path = Path(d) / "fixture.o"
        results = []
        for word, addend in ((0x0c000040, -4), (0x0c001234, 128)):
            path.write_bytes(fixture(word, addend))
            r = run(tool, path, "1", "0x0", "12")
            assert r.returncode == 0, r.stderr
            j = json.loads(r.stdout)
            assert j["kind"] == "function_range_fingerprint"
            assert j["interchange_version"] == 1
            assert j["coordinate_space"] == "section_relative_bytes"
            assert j["raw_hash"] == fnv([3, word, 0x24020001, 0x03e00008])
            assert j["shape_hash"] == fnv([3, 0x0c000000, 0x03ffffff, 4,
                                           0x24020001, 0, 0, 0x03e00008, 0, 0])
            w = j["words"][0]
            assert w["raw"] == word and w["normalized"] == 0x0c000000
            assert w["relocation"]["symbol_name_hex"] == "78ff"
            assert w["relocation"]["explicit_addend"] == addend
            assert j["words"][1]["relocation"] is None
            results.append(j)
        assert results[0]["raw_hash"] != results[1]["raw_hash"]
        assert results[0]["shape_hash"] == results[1]["shape_hash"]
        for args in (("1", "0", "0"), ("1", "2", "4"), ("1", "0", "13"),
                     ("2", "0", "4"), ("1", "0x", "4"), ("1", "-1", "4")):
            bad = run(tool, path, *args)
            assert bad.returncode != 0 and not bad.stdout
        broken = fixture(0x0c000040, 0)
        struct.pack_into("<I", broken, 304, 0x102)
        path.write_bytes(broken)
        bad = run(tool, path, "1", "0", "12")
        assert bad.returncode != 0 and not bad.stdout
        # An unsupported earlier relocation is never silently discarded.
        bad = run(tool, path, "1", "4", "8")
        assert bad.returncode != 0 and not bad.stdout

if __name__ == "__main__":
    main(sys.argv[1])
