"""Validate EE flow JSON using synthetic executable mapping."""
import json
import subprocess
import sys
import struct
import tempfile
from pathlib import Path


def main():
    tool, image = map(Path, sys.argv[1:])
    result = json.loads(subprocess.check_output([str(tool.resolve()), "--ee-flow-json",
                                                str(image), "0x1000"], timeout=30))
    assert result["kind"] == "ee_flow_candidates"
    assert result["interchange_version"] == 1
    assert result["gp_seed"] is None
    nodes = {n["pc"]: n for n in result["nodes"]}
    assert nodes[0x1000]["transfer"] == "call"
    assert nodes[0x1000]["direct_target"] == 0x1008
    # The synthetic discovery fixture has a JAL in the delay slot:
    # keep it as complex evidence, not an executed edge.
    assert nodes[0x1000]["boundary"] == "complex_delay"
    assert nodes[0x1000]["successors"] == []
    assert len(nodes) == 1
    with tempfile.TemporaryDirectory() as directory:
        modified = Path(directory) / "call.elf"
        data = bytearray(image.read_bytes())
        struct.pack_into("<8I", data, 320, 0x0c000406, 0, 0x03e00008, 0,
                         0, 0, 0x03e00008, 0)
        modified.write_bytes(data)
        def run(mode):
            return json.loads(subprocess.check_output(
                [str(tool.resolve()), mode, str(modified), "0x1000"], timeout=30))
        direct = run("--ee-flow-json")
        assert [n["pc"] for n in direct["nodes"]] == [0x1000, 0x1018]
        assert "traversed" not in direct["nodes"][0]["successors"][0]
        intra = run("--ee-intraprocedural-json")
        assert intra["kind"] == "ee_intraprocedural_candidates"
        assert intra["interchange_version"] == 1
        assert [n["pc"] for n in intra["nodes"]] == [0x1000, 0x1008]
        assert intra["nodes"][0]["successors"] == [
            {"target": 0x1018, "kind": "call_target", "executes_delay": True, "traversed": False},
            {"target": 0x1008, "kind": "call_return_candidate", "executes_delay": True, "traversed": True}]
        assert intra["nodes"][1]["successors"] == []
    print("EE flow interchange: OK")


if __name__ == "__main__":
    main()
