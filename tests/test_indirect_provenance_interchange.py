"""Independent linked-image fixtures for opt-in indirect observations."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def fixture(overlap=None):
    data = bytearray(512)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0x1000,
                     52, 0, 0, 52, 32, 2 if overlap is None else 3, 0, 0, 0)
    struct.pack_into("<8I", data, 52, 1, 192, 0x1000, 0x1000, 128, 128, 5, 4)
    struct.pack_into("<8I", data, 84, 1, 320, 0x2000, 0x2000, 64, 64, 6, 4)
    if overlap is not None:
        struct.pack_into("<8I", data, 116, 1, 0, overlap, overlap, 0, 4, 6, 4)
    for off, words in [
        (192, [0x24042000, 0x8c880004, 0x8d090004, 0x01200008, 0]),
        (224, [0x24081040, 0x01000008, 0x24082000]),
        (256, [0x03e00008, 0]),
        (272, [0x8c880004, 0x8d090004, 0x01200008, 0]),
        (324, [0x2020]), (356, [0x1040])]:
        struct.pack_into("<" + "I" * len(words), data, off, *words)
    return data


def main(tool):
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "fixture.elf"

        def run(payload, mode, *args, success=True):
            path.write_bytes(payload)
            command = [tool] + ([mode] if mode else []) + [str(path), *args]
            p = subprocess.run(command, capture_output=True, timeout=30)
            if not success:
                assert p.returncode != 0 and not p.stdout and p.stderr
                return None
            assert p.returncode == 0, p.stderr
            return json.loads(p.stdout)

        data = fixture()
        j = run(data, "--indirect", "0x1000")
        assert j["kind"] == "ee_linked_indirect_provenance" and j["interchange_version"] == 1
        assert j["data_flow"] == run(data, "", "0x1000")
        assert j["additional_mapping_work"] == 6
        site = j["sites"][0]
        assert site["usable"] and site["constant"] is None and site["pc"] == 0x100c
        receiver = site["receiver"]
        assert receiver["root"] == {"low_word": 0x2000, "defining_pc": 0x1000}
        assert receiver["root_register"] == 4
        assert [x["offset"] for x in receiver["dependencies"]] == [4, 4]
        assert receiver["receiver_slot"] == {"address": 0x2004, "word": 0x2020,
            "program": 1, "file_offset": 324, "status": "mapped"}
        assert receiver["method_slot"]["address"] == 0x2024
        assert receiver["target"] == {"address": 0x1040, "word": 0x03e00008,
            "program": 0, "file_offset": 256, "status": "mapped"}
        j = run(data, "--indirect", "0x1020")
        assert j["sites"][0]["constant"]["low_word"] == 0x1040
        assert j["sites"][0]["receiver"] is None
        j = run(data, "--indirect", "0x1050")
        assert j["sites"][0]["receiver"]["root"] is None
        j = run(fixture(0x2024), "--indirect", "0x1000")
        assert j["sites"][0]["receiver"]["method_slot"]["status"] == "ambiguous"
        assert j["sites"][0]["receiver"]["target"] is None
        j = run(fixture(0x1010), "--indirect", "0x1000")
        assert not j["sites"][0]["usable"] and j["sites"][0]["boundary"] == "missing_delay"
        assert j["sites"][0]["receiver"] is None
        j = run(data, "--dependencies", "0x1000", "0x1020", "0x1040", "0x1040", "0x1050")
        assert j["kind"] == "ee_linked_indirect_dependencies" and j["interchange_version"] == 1
        assert len(j["candidates"]) == 5 and all(c["image"] == "0" for c in j["candidates"])
        assert all(c["state"] == "retained" for c in j["candidates"])
        assert j["dependencies"][0] == {"source": 0, "site": 0, "scope": "open",
            "state": "open_unknown", "alternatives": [
                {"candidate": 2, "constant": False, "receiver": True},
                {"candidate": 3, "constant": False, "receiver": True}],
            "retained_alternatives": [2, 3]}
        assert j["dependencies"][1]["alternatives"] == [
            {"candidate": 2, "constant": True, "receiver": False},
            {"candidate": 3, "constant": True, "receiver": False}]
        assert all(not d["alternatives"] for d in j["dependencies"][2:])
        # A known destination outside the supplied inventory remains open.
        j = run(data, "--dependencies", "0x1000")
        assert not j["dependencies"][0]["alternatives"]
        assert j["dependencies"][0]["state"] == "open_unknown"
        for mode, args in [
            ("--indirect", ("0x1001",)), ("--indirect", ("0x1000", "bad")),
            ("--dependencies", ("0x1000", "0x1001")),
            ("--dependencies", ("0x1000", "bad")),
            ("--dependencies", ("0x1000",) * 65)]:
            run(data, mode, *args, success=False)
        run(b"bad", "--indirect", "0x1000", success=False)


if __name__ == "__main__":
    main(sys.argv[1])
