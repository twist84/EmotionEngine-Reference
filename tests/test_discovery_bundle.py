"""Exercise the real native tool and independently paired CCC evidence."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    tool, image = map(Path, sys.argv[1:])
    script = Path(__file__).resolve().parents[1] / "integrations/discovery_bundle.py"
    with tempfile.TemporaryDirectory() as temp:
        ccc = Path(temp) / "symbols.json"
        ccc.write_text(json.dumps({"format": "CCC Symbol Database", "version": 15,
                                   "functions": [{"name": "debug_alias", "address": 0x1008},
                                                 {"name": "not_code", "address": 0x1020}]}),
                       encoding="utf-8")
        result = json.loads(subprocess.check_output(
            [sys.executable, str(script), "--elf-tool", str(tool), "--elf", str(image),
             "--ccc", str(ccc), "--calls"], timeout=60))
        assert result["kind"] == "discovery_hints"
        assert result["image_sha256"] == hashlib.sha256(image.read_bytes()).hexdigest()
        assert result["sources"][1]["sha256"] == hashlib.sha256(ccc.read_bytes()).hexdigest()
        assert result["sources"][1]["association"] == "caller_supplied_unverified"
        assert len(result["hints"]) == 5
        assert [x["address"] for x in result["hints"]] == [0x1000] + [0x1008] * 4
        assert result["hints"][-1]["name"] == "debug_alias"
        assert result["hints"][-1]["evidence"] == "debug_symbol_candidate"
    print("Discovery bundle interchange: OK")


if __name__ == "__main__":
    main()
