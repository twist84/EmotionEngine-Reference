"""Validate the v1 disassembly interchange from a built CLI, without dependencies."""
import argparse
import json
import subprocess


def invoke(tool, *args):
    return json.loads(subprocess.check_output([tool, "--json", *args], text=True))


def version(record, kind):
    assert record["interchange_version"] == 1
    assert record["interface_version"] == 1
    assert record["source_schema_version"] == 1
    assert record["reference_version"] == "0.1.0"
    assert record["kind"] == kind


def check(tool):
    branch = invoke(tool, "--pc", "0x1000", "ee", "0x1043ffff")
    version(branch, "instruction")
    assert branch["raw"] == 0x1043ffff
    assert branch["domain"] == "r5900"
    assert branch["pc"] == branch["target"] == 0x1000
    assert branch["mnemonic"] == "beq"
    assert branch["identity"].startswith("r5900:")
    assert branch["source"] == "data/isa/r5900-leaves.json"
    assert branch["status"] == "recognized"
    operand = next(x for x in branch["operands"] if x["name"] == "offset")
    assert operand["raw"] == 65535 and operand["immediate"] == -1
    assert operand["kind"] == "signed_immediate"
    assert operand["first"] == {"lsb": 0, "width": 16}
    unknown = invoke(tool, "ee", "0x4c000000")
    version(unknown, "instruction")
    assert unknown["status"] == "unknown" and unknown["identity"] is None
    assert unknown["domain"] is None and unknown["operands"] == []
    vector = invoke(tool, "ee", "0x4be31040")
    assert vector["domain"] == "cop2_macro" and vector["destination_mask"] == 15
    assert any(x["component"] == "x" for x in vector["operands"])
    pair = invoke(tool, "--pc", "0x100", "vu1", "0x12345678", "0x800002ff")
    version(pair, "vu_pair")
    assert pair["unit"] == "vu1" and pair["pc"] == 0x100
    assert pair["control_bits"] == 16
    version(pair["upper"], "instruction")
    version(pair["lower"], "instruction")
    assert pair["upper"]["domain"] == "vu_upper"
    assert pair["lower"]["status"] == "literal"
    assert pair["lower"]["raw"] == 0x12345678 and pair["lower"]["identity"] is None
    assert pair["upper"]["pc"] == pair["lower"]["pc"] == pair["pc"]
    print("Versioned disassembly interchange: OK")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tool")
    check(parser.parse_args().tool)
