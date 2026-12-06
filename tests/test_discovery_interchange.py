"""Check actual native discovery JSON against the synthetic ELF fixture."""
import json
import subprocess
import sys
from pathlib import Path


def main():
    tool, path = map(Path, sys.argv[1:])
    for mode, count in (("--entries-json", 3), ("--calls-json", 4)):
        result = json.loads(subprocess.check_output([str(tool.resolve()), mode, str(path)], timeout=30))
        assert result["kind"] == "elf_function_hints"
        assert result["interchange_version"] == 1
        assert len(result["hints"]) == count
        assert result["rejected_entries"] == 1
        assert sum(x["evidence"] == "elf_function_symbol" for x in result["hints"]) == 2
        for hint in result["hints"]:
            if hint["evidence"] == "elf_function_symbol":
                assert bytes.fromhex(hint["name_hex"]) == b"f\xffx"
                assert hint["address"] == 0x1008 and hint["file_offset"] == 328
            if hint["evidence"] == "direct_jal":
                assert hint["source_pc"] == 0x1000 and hint["source_word"] == 0x0c000402
    print("Native discovery interchange: OK")


if __name__ == "__main__":
    main()
