"""Validate native VU flow JSON, including ordinary/delay entry distinction."""
import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    tool = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory() as temp:
        raw = Path(temp) / "code.bin"
        raw.write_bytes(struct.pack("<8I", 0x50000002, 0x2ff, 0x8000033c, 0x2ff,
                                    0x8000033c, 0x400002ff, 0x8000033c, 0x2ff))
        graph = json.loads(subprocess.check_output([str(tool), "vu-flow", str(raw), "vu0", "0", "0"]))
        assert graph["kind"] == "vu_flow_candidates"
        assert graph["interchange_version"] == 1
        nodes = {n["pc"]: n for n in graph["nodes"]}
        assert nodes[0]["delay_pc"] == 8 and nodes[0]["successors"] == [24, 16]
        assert nodes[16]["boundary"] == "end" and nodes[16]["delay_pc"] == 24
        assert nodes[24]["successors"] == [32] and nodes[32]["boundary"] == "missing_pair"
        assert 8 not in nodes
        stream = Path(temp) / "vif.bin"
        stream.write_bytes(struct.pack("<I", 0x4a040000) + raw.read_bytes()
                           + struct.pack("<2I", 0x14000000, 0x17000000))
        lines = subprocess.check_output([str(tool), "mpg-flow", str(stream), "vu0"]).splitlines()
        first, second = map(json.loads, lines)
        assert first["launch_offset"] == 36 and first["nodes"] == graph["nodes"]
        assert second["launch_offset"] == 40 and second["reason"] == "mscnt_requires_tpc"
    print("VU flow interchange: OK")


if __name__ == "__main__":
    main()
