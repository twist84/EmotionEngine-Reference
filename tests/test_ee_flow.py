"""Validate EE flow JSON using synthetic executable mapping."""
import json
import subprocess
import sys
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
    print("EE flow interchange: OK")


if __name__ == "__main__":
    main()
