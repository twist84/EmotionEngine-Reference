"""Bridge regression tests with a synthetic IDA byte provider, not live IDA."""
import argparse
import importlib.util
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location(
    "ee_reference_ida", ROOT / "integrations/ida/ee_reference_ida.py")
bridge = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(bridge)


class FakeIdaBytes:
    def __init__(self, data, base):
        self.data = data
        self.base = base

    def nbits(self, address):
        return 8

    def is_loaded(self, address):
        return self.base <= address < self.base + len(self.data)

    def get_db_byte(self, address):
        return self.data[address - self.base]


def rejects(callback):
    try:
        callback()
    except ValueError:
        return
    raise AssertionError("expected rejection")


def check(tool):
    data = struct.pack("<II", 0x1043ffff, 0x4c000000)
    records = bridge.inspect_bytes(tool, data, "ee", 0x1000)
    assert records[0]["target"] == 0x1000 and records[1]["status"] == "unknown"
    assert bridge.inspect_bytes(tool, b"", "ee", 0x1000) == []
    rejects(lambda: bridge.inspect_bytes(tool, b"abc", "ee", 0x1000))
    rejects(lambda: bridge.inspect_bytes(tool, data, "ee", 0xfffffffc))
    rejects(lambda: bridge.validate_record(
        {"interchange_version": 2, "kind": "instruction", "pc": 0}, "instruction", 0))
    rejects(lambda: bridge.validate_instruction(
        {"interchange_version": 1, "kind": "instruction", "pc": 0,
         "raw": 1, "status": "unknown", "text": "", "operands": []}, 0, 2))
    fake = FakeIdaBytes(data, 0x1000)
    assert bridge.read_ida_bytes(0x1000, len(data), fake) == data
    rejects(lambda: bridge.read_ida_bytes(0x1000, len(data) + 1, fake))
    sys.modules["ida_bytes"] = fake
    try:
        assert bridge.inspect_ida_range(tool, 0x1000, 0x1008) == records
        rejects(lambda: bridge.inspect_ida_range(tool, 0x1000, 0x1008, "vu1"))
        sys.modules["ida_bytes"] = FakeIdaBytes(
            struct.pack("<II", 0x12345678, 0x800002ff), 0x80000000)
        pair = bridge.inspect_ida_range(tool, 0x80000000, 0x80000008, "vu1", 0)[0]
        assert pair["pc"] == 0 and pair["lower"]["status"] == "literal"
    finally:
        del sys.modules["ida_bytes"]
    print("Read-only inspection bridge: OK (synthetic IDA provider)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tool")
    check(parser.parse_args().tool)
