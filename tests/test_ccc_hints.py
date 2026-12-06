"""Synthetic ELF and CCC symbol candidate tests."""
import importlib.util
from pathlib import Path
import struct

SPEC = importlib.util.spec_from_file_location(
    "ccc_hints", Path(__file__).resolve().parents[1] / "integrations/ccc/function_hints.py")
adapter = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(adapter)


def fixture():
    image = bytearray(256)
    image[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", image, 16, 2, 8, 1, 0x1000, 52, 0, 0,
                     52, 32, 1, 0, 0, 0)
    struct.pack_into("<8I", image, 52, 1, 128, 0x1000, 0x1000, 64, 96, 5, 4)
    return image


def main():
    image = fixture()
    database = {"format": "CCC Symbol Database", "version": 15, "functions": [
        {"name": "start", "address": 0x1000, "size": 8, "stack_frame_size": 32},
        {"name": "alias", "address": 0x1000},
        {"name": "past_file", "address": 0x1040},
        {"name": "cross_boundary", "address": 0x103c, "size": 8},
        {"name": "unaligned", "address": 0x1001},
        {"name": "bad_size", "address": 0x1004, "size": -1},
        {"name": "unlocated"},
        {"address": 0x103c}
    ]}
    result = adapter.hints(image, database)
    assert [x["symbol_index"] for x in result["hints"]] == [0, 1, 7]
    assert result["hints"][0]["file_offset"] == 128
    assert result["hints"][0]["stack_frame_size"] == 32
    assert result["hints"][1]["size"] is None
    assert result["rejected"] == {"not_unique_executable_file_range": 2,
                                  "invalid_address": 2, "invalid_size": 1}
    assert result["association"] == "caller_supplied_unverified"
    struct.pack_into("<H", image, 44, 2)
    struct.pack_into("<8I", image, 84, 1, 132, 0x1004, 0x1004, 4, 4, 5, 4)
    result = adapter.hints(image, database)
    assert [x["symbol_index"] for x in result["hints"]] == [1, 7]
    # A non-executable BSS-only overlap is still an ambiguous mapping.
    struct.pack_into("<8I", image, 84, 1, 132, 0x1004, 0x1004, 0, 4, 4, 4)
    result = adapter.hints(image, database)
    assert [x["symbol_index"] for x in result["hints"]] == [1, 7]
    database["version"] = 14
    try:
        adapter.hints(image, database)
    except ValueError:
        pass
    else:
        raise AssertionError("old version accepted")
    print("CCC v15 function hints: OK")


if __name__ == "__main__":
    main()
