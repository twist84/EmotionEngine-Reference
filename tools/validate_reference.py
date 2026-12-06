"""Validate structure of the provisional reference observations, not hardware accuracy."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "data"


def read(relative):
    with (ROOT / relative).open(encoding="utf-8") as stream:
        data = json.load(stream)
    assert data["schema_version"] == 1, relative
    assert data["evidence"] == "source-inspected", relative
    return data


def unique(items):
    return len(items) == len(set(items))


def validate():
    for path in ("isa/r5900-selectors.json", "isa/vu-selectors.json"):
        records = read(path)["records"]
        assert unique([table["id"] for table in records]), path
        for table in records:
            slots = table["slots"]
            assert len(slots) in (32, 64, 128), table["id"]
            assert [slot["selector"] for slot in slots] == list(range(len(slots)))
            assert all(slot["name"] is None or isinstance(slot["name"], str) for slot in slots)
    regs = read("hardware/mmio-addresses.json")["registers"]
    assert unique([reg["name"] for reg in regs])
    assert all(0 <= int(reg["address"], 16) <= 0xffffffff for reg in regs)
    vif = read("hardware/vif-commands.json")["commands"]
    assert unique([cmd["name"] for cmd in vif])
    assert unique([cmd["command"] for cmd in vif])
    assert all(0 <= cmd["command"] < 0x80 for cmd in vif)
    cop2 = read("isa/cop2-macro.json")["records"]
    assert len(cop2) == 120
    assert unique([(entry["family"], entry["selector"]) for entry in cop2])
    masks = [(int(entry["mask"], 16), int(entry["value"], 16)) for entry in cop2]
    for i, (mask, value) in enumerate(masks):
        assert 0 <= mask <= 0xffffffff and 0 <= value <= 0xffffffff
        assert value & mask == value
        for other_mask, other_value in masks[i + 1:]:
            assert (value ^ other_value) & (mask & other_mask), (i, value, other_value)
    elf = read("formats/elf-values.json")["records"]
    assert unique([(entry["field"], entry["value"]) for entry in elf])
    assert all(0 <= int(entry["value"], 16) <= 0xffffffff for entry in elf)
    print("Reference observation structure: OK")


if __name__ == "__main__":
    validate()
