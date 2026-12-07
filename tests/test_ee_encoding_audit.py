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
    assert audit(tool, 0x20000000)["primary"]["appendix_reconciled"] is True
    assert add["primary"]["appendix_reconciled"] is False
    assert audit(tool, 0x44400000)["fcr_index"] == "matches"
    assert audit(tool, 0x44c00000)["fcr_index"] == "outside"
    assert audit(tool, 0x44c0f800)["fcr_index"] == "matches"
    inventory = json.loads(subprocess.check_output(
        [tool, "--encoding-inventory-json"], text=True))
    assert inventory["kind"] == "ee_encoding_inventory"
    assert inventory["interchange_version"] == 1
    assert inventory["scalar_leaves"] == inventory["primary_patterns"] == 267
    assert inventory["individual_patterns"] == 263 and inventory["aggregate_patterns"] == 4
    assert inventory["ee_isa_patterns"] == 257 and inventory["ee_vu_patterns"] == 10
    assert inventory["appendix_reconciled_patterns"] == 1
    for key in ["missing_primary", "selector_conflicts", "unclassified_leaves", "canonical_mismatches"]:
        assert inventory[key] == 0
    records = inventory["records"]
    assert len(records) == len({row["identity"] for row in records}) == 267
    for row in records:
        record = row["audit"]
        assert row["identity"] == record["identity"]
        assert record["domain"] == "r5900" and record["fixed_fields"] == "matches"
        primary = record["primary"]
        assert record["raw"] == primary["value"]
        assert record["raw"] & record["coverage"]["selector"] == row["selector_value"]
    def context(word, *args):
        record = json.loads(subprocess.check_output(
            [tool, "--encoding-context-json", "ee", hex(word), *args], text=True))
        assert record["kind"] == "ee_encoding_context"
        assert record["interchange_version"] == 1 and record["raw"] == word
        return record

    assert context(0xf)["delay_slot_placement"] == "no_observation"
    assert context(0x40f, "--delay-slot", "no")["sync_class"] == "pipeline"
    assert context(0xf, "--delay-slot", "yes")["delay_slot_placement"] == "outside"
    assert context(0x78220000)["memory_address"] is None
    assert context(0x78220000, "--base", "17")["memory_address"] == {
        "effective": 17, "translation_address": 16, "alignment_fault": False}
    assert context(0xd8220000, "--base", "17")["memory_address"] == {
        "effective": 17, "translation_address": 17, "alignment_fault": True}
    for args in [["--encoding-inventory-json", "extra"],
                 ["--encoding-context-json", "ee", "0", "--base"],
                 ["--encoding-context-json", "ee", "0", "--base", "0", "--base", "1"],
                 ["--encoding-context-json", "ee", "0", "--delay-slot", "no", "--delay-slot", "yes"],
                 ["--encoding-context-json", "ee", "0", "--delay-slot", "maybe"],
                 ["--encoding-context-json", "ee", "0", "--base", "0x100000000"]]:
        result = subprocess.run([tool, *args], capture_output=True, check=False)
        assert result.returncode != 0 and not result.stdout
    print("Scalar encoding audit interchange: OK")


if __name__ == "__main__":
    check(sys.argv[1])
