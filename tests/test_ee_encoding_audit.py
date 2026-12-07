"""Validate opt-in scalar encoding audit; legacy disassembly remains separate."""
import json
import subprocess
import sys


def audit(tool, word):
    record = json.loads(subprocess.check_output(
        [tool, "--encoding-audit-json", "ee", hex(word)], text=True))
    assert record["kind"] == "ee_encoding_audit"
    assert record["interchange_version"] == record["interface_version"] == 1
    assert record["source_schema_version"] == 1
    assert record["raw"] == word
    return record


def check(tool):
    add = audit(tool, 0x00221820)
    assert add["mnemonic"] == "add" and add["fixed_fields"] == "matches"
    assert add["primary"]["manual"] == "EE-ISA"
    assert add["primary"]["printed_page"] == 24
    assert add["primary"]["scope"] == "individual_pattern"
    assert add["coverage"]["unclassified"] == 0
    malformed = audit(tool, 0x00221860)
    assert malformed["fixed_fields"] == "outside"
    branch = audit(tool, 0x07f10000)
    assert branch["fixed_fields"] == "matches"
    assert branch["branch_link_source"] == "outside"
    assert audit(tool, 0x00200809)["register_jump_source"] == "outside"
    assert audit(tool, 0x70000437)["packed_shift_range"] == "outside"
    good = audit(tool, 0x70000030)
    bad = audit(tool, 0x70000170)
    assert good["primary"]["scope"] == "aggregate_common_fields"
    assert good["pmfhl_format"] == 0 and bad["pmfhl_format"] is None
    assert bad["fixed_fields"] == "matches"
    cop0 = audit(tool, 0x4000c802)
    assert cop0["primary"]["scope"] == "aggregate_common_fields"
    assert cop0["cop0_transfer"]["status"] == "outside_fields"
    cop2 = audit(tool, 0x48200001)
    assert cop2["primary"]["manual"] == "EE-VU"
    assert cop2["cop2_interlocked"] is True
    assert audit(tool, 0x48200000)["cop2_interlocked"] is False
    assert audit(tool, 0x48200002)["cop2_interlocked"] is None
    cache = audit(tool, 0xbc1f0000)
    assert cache["primary"]["scope"] == "aggregate_common_fields"
    unknown = audit(tool, 0x4c000000)
    macro = audit(tool, 0x4be31040)
    assert unknown["primary"] is None and unknown["coverage"] is None
    assert macro["domain"] == "cop2_macro" and macro["primary"] is None
    legacy = json.loads(subprocess.check_output(
        [tool, "--json", "ee", "0x00221820"], text=True))
    assert legacy["kind"] == "instruction" and "primary" not in legacy
    for args in [[], ["ee", "0x100000000"], ["vu0", "0"],
                 ["ee", "0", "extra"], ["--pc", "0", "ee", "0"]]:
        result = subprocess.run([tool, "--encoding-audit-json", *args],
                                capture_output=True, check=False)
        assert result.returncode != 0 and not result.stdout
    print("Scalar encoding audit interchange: OK")


if __name__ == "__main__":
    check(sys.argv[1])
