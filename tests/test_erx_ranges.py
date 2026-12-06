"""Synthetic EEMOD-to-section correlation; no runtime relocation."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()
data = bytearray(512)
data[:16] = bytes([127, 69, 76, 70, 1, 1, 1]) + bytes(9)
struct.pack_into("<HHIIIIIHHHHHH", data, 16, 0xff91, 8, 1, 0, 52, 84, 0,
                 52, 32, 1, 40, 6, 1)
struct.pack_into("<8I", data, 52, 0x70000090, 400, 0, 0, 44, 44, 0, 4)
names = b"\x00.shstrtab\x00.eemod\x00.erx.lib\x00.erx.stub\x00"
data[324:324+len(names)] = names
def section(index, name, kind, addr, offset, size):
    struct.pack_into("<10I", data, 84+index*40, names.index(name), kind, 0, addr,
                     offset, size, 0, 0, 1, 0)
section(1, b".shstrtab", 3, 0, 324, len(names))
section(2, b".eemod", 0x70000090, 0, 400, 44)
section(3, b".erx.lib", 1, 0x1000, 448, 16)
section(4, b".erx.stub", 1, 0x2000, 464, 16)
struct.pack_into("<10I", data, 400, 0, 0, 0, 0, 0, 0, 0x1000, 16, 0x2000, 16)
data[442:444] = b"x\x00"
with tempfile.TemporaryDirectory() as temp:
    path = Path(temp) / "module.erx"
    def run(scope="section", index=2, ok=True):
        path.write_bytes(data)
        proc = subprocess.run([str(exe), "--erx-ranges-json", str(path), scope, str(index)],
                              capture_output=True, check=False)
        assert (proc.returncode == 0) == ok, proc.stderr
        return json.loads(proc.stdout) if ok else None
    report = run()
    assert report["library"] == {"address_raw": 0x1000, "size": 16,
                                  "status": "section_match", "section": 3, "file_offset": 448}
    assert report["stub"]["section"] == 4
    assert run("program", 0)["library"] == report["library"]
    struct.pack_into("<I", data, 428, 12)
    assert run()["library"]["status"] == "inconsistent_section"
    struct.pack_into("<II", data, 424, 0xffffffff, 0)
    assert run()["library"]["status"] == "absent"
    struct.pack_into("<I", data, 428, 4)
    assert run()["library"]["status"] == "inconsistent_sentinel"
    struct.pack_into("<II", data, 424, 0xfffffffc, 8)
    assert run()["library"]["status"] == "overflow"
    struct.pack_into("<II", data, 424, 0x1000, 16)
    section(5, b".erx.lib", 1, 0x1000, 480, 16)
    assert run()["library"]["status"] == "ambiguous_section"
    data[284:324] = bytes(40)
    section(3, b".erx.lib", 8, 0x1000, 448, 16)
    assert run()["library"]["status"] == "non_file_backed"
    run("section", 1, False)
    struct.pack_into("<H", data, 16, 0xff81)
    run(ok=False)
