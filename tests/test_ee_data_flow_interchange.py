"""Independent linked ELF fixtures for version-1 low-word data-flow."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def fixture(words, overlap=None, mem_extra=0, file_type=2, flags=5):
    data = bytearray(256 + len(words) * 4)
    data[:7] = bytes((127, 69, 76, 70, 1, 1, 1))
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, file_type, 8, 1, 0x1000,
                     52, 0, 0, 52, 32, 1 if overlap is None else 2, 0, 0, 0)
    struct.pack_into("<8I", data, 52, 1, 256, 0x1000, 0x1000,
                     len(words) * 4, len(words) * 4 + mem_extra, flags, 4)
    if overlap is not None:
        # Deliberately non-executable and not file backed.
        struct.pack_into("<8I", data, 84, 1, 0, overlap, overlap, 0, 4, 6, 4)
    struct.pack_into("<" + "I" * len(words), data, 256, *words)
    return data


def main(tool):
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "fixture.elf"

        def run(payload, *args, success=True):
            path.write_bytes(payload)
            p = subprocess.run([tool, str(path), *args], capture_output=True, timeout=30)
            if not success:
                assert p.returncode != 0 and not p.stdout and p.stderr
                return None
            assert p.returncode == 0, p.stderr
            j = json.loads(p.stdout)
            assert j["kind"] == "ee_linked_low_word_data_flow"
            assert j["interchange_version"] == 1
            assert j["coordinate_space"] == "linked_virtual_bytes"
            return j

        def nodes(j):
            return {n["pc"]: n for n in j["nodes"]}

        def regs(node):
            return {r["reg"]: r for r in node["incoming"]}

        words = [0x10850004, 0, 0x24081234, 0x08000406, 0,
                 0x24081234, 0xad090004, 0x03e00008, 0xaf880004]
        j = run(fixture(words), "0x1000", "0x8000")
        n = nodes(j)
        assert j["entry"] == 0x1000 and j["gp_seed"] == 0x8000
        assert j["mapping_work"] == len(j["mappings"]) == 9
        assert j["work"] >= len(n) * 2
        assert regs(n[0x1018])[8] == {"reg": 8, "low_word": 0x1234, "defining_pc": None}
        assert n[0x1018]["address"] == {"access": "store", "base": 8, "reg": 9,
            "width_bytes": 4, "address_low_word": 0x1238, "instruction_pc": 0x1018,
            "partial": False}
        assert n[0x101c]["delay_address"]["address_low_word"] == 0x8004
        assert n[0x101c]["delay_address"]["instruction_pc"] == 0x1020
        assert j["mappings"][-1] == {"pc": 0x1020, "word": words[-1],
            "program": 0, "file_offset": 288, "status": "mapped"}
        words[5] = 0x24081235
        n = nodes(run(fixture(words), "4096"))
        assert 8 not in regs(n[0x1018]) and n[0x1018]["address"] is None
        assert n[0x101c]["delay_address"] is None

        # A likely branch executes its slot only on the taken path.
        likely = [0x50850003, 0x24080007, 0x03e00008, 0, 0x03e00008, 0]
        n = nodes(run(fixture(likely), "0x1000"))
        assert 8 not in regs(n[0x1008]) and regs(n[0x1010])[8]["low_word"] == 7
        assert [e["executes_delay"] for e in n[0x1000]["successors"]] == [True, False]

        # Call target remains an observation, continuation kills constants.
        call = [0x24080009, 0x0c000408, 0x24090005, 0x03e00008, 0]
        j = run(fixture(call), "0x1000", "0")
        n = nodes(j)
        assert j["gp_seed"] == 0
        assert n[0x1004]["successors"] == [
            {"target": 0x1020, "kind": "call_target", "executes_delay": True, "traversed": False},
            {"target": 0x100c, "kind": "call_return_candidate", "executes_delay": True, "traversed": True}]
        assert 0x1020 not in n and 0x1020 not in {m["pc"] for m in j["mappings"]}
        assert set(regs(n[0x100c])) == {0}

        # A mapped return with an ambiguous delay is not explored.
        ret = [0x03e00008, 0]
        j = run(fixture(ret, overlap=0x1004), "0x1000")
        assert j["mapping_work"] == 4
        assert j["mappings"][1] == {"pc": 0x1004, "word": None, "program": None,
                                     "file_offset": None, "status": "ambiguous"}
        assert j["nodes"][0]["boundary"] == "missing_delay"
        assert not j["nodes"][0]["successors"] and j["nodes"][0]["delay_address"] is None

        j = run(fixture([0], mem_extra=4), "0x1000")
        assert nodes(j)[0x1004]["boundary"] == "missing"
        assert j["mappings"][-1]["status"] == "not_executable"
        j = run(fixture([0x03e00008, 0x08000400]), "0x1000")
        assert j["nodes"][0]["boundary"] == "complex_delay"
        assert not j["nodes"][0]["successors"]

        for payload, entry in [(fixture(ret, overlap=0x1000), "0x1000"),
                               (fixture(ret, flags=6), "0x1000"),
                               (fixture(ret, file_type=1), "0x1000"),
                               (fixture(ret), "0x1001"), (fixture(ret), "0x1008"),
                               (fixture(ret), "0x100000000"), (b"bad", "0x1000"),
                               (fixture([0] * 4097), "0x1000")]:
            run(payload, entry, success=False)
        run(fixture(ret), "0x1000", "bad", success=False)


if __name__ == "__main__":
    main(sys.argv[1])
