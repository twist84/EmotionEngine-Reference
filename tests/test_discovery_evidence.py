"""Exercise exact input identity and independently scoped native reports."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    tool, image = map(Path, sys.argv[1:])
    script = Path(__file__).resolve().parents[1] / "integrations/discovery_evidence.py"
    with tempfile.TemporaryDirectory() as temp:
        ccc = Path(temp) / "symbols.json"
        ccc.write_text(json.dumps({"format": "CCC Symbol Database", "version": 15,
                                   "functions": [{"name": "alias", "address": 0x1008}]}),
                       encoding="utf-8")
        command = [sys.executable, str(script), "--elf-tool", str(tool), "--elf", str(image),
                   "--calls", "--flow", "0x1000", "--flow", "0x1000",
                   "--gp", "0x1008", "--switches", "--dvp", "--ccc", str(ccc)]
        result = json.loads(subprocess.check_output(command, timeout=90))
        assert result["kind"] == "discovery_evidence" and result["interchange_version"] == 1
        assert result["images"][0] == {"kind": "elf", "size": image.stat().st_size,
                                       "sha256": hashlib.sha256(image.read_bytes()).hexdigest()}
        assert result["images"][1]["sha256"] == hashlib.sha256(ccc.read_bytes()).hexdigest()
        sources = result["sources"]
        assert [s["id"] for s in sources] == list(range(7))
        assert [s["kind"] for s in sources] == [
            "elf_entries", "gp_candidates", "ee_flow", "ee_flow",
            "switch_scan", "dvp_overlays", "ccc_entries"]
        assert sources[2]["records"] == sources[3]["records"]
        assert sources[2]["scope"] == {"entry": 0x1000, "gp_seed": 0x1008}
        assert sources[2]["records"][0]["nodes"][0]["delay_pc"] == 0x1004
        assert sources[4]["records"][-1]["complete"] is True
        assert sources[5]["address_space"] == "elf_file_and_raw_dvp_fields"
        assert sources[5]["records"][-1]["kind"] == "dvp_overlay_summary"
        assert sources[6]["input"] == 1 and sources[6]["image"] == 0
        assert sources[6]["association"] == "caller_supplied_unverified"
        assert sources[6]["records"][0]["hints"][0]["name"] == "alias"
        assert all(s["input"] == 0 for s in sources[:-1])
        assert len(sources[0]["records"][0]["hints"]) == 4
    print("Scoped discovery evidence: OK")


if __name__ == "__main__":
    main()
