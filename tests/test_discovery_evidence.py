"""Exercise exact input identity and independently scoped native reports."""
import hashlib
import copy
import json
from pathlib import Path
import subprocess
import struct
import sys
import tempfile


def main():
    tool, image, hw = map(Path, sys.argv[1:])
    script = Path(__file__).resolve().parents[1] / "integrations/discovery_evidence.py"
    with tempfile.TemporaryDirectory() as temp:
        ccc = Path(temp) / "symbols.json"
        ccc.write_text(json.dumps({"format": "CCC Symbol Database", "version": 15,
                                   "functions": [{"name": "alias", "address": 0x1008}]}),
                       encoding="utf-8")
        command = [sys.executable, str(script), "--elf-tool", str(tool), "--elf", str(image),
                   "--calls", "--flow", "0x1000", "--flow", "0x1000",
                   "--gp", "0x1008", "--switches", "--dvp", "--ccc", str(ccc)]
        result = json.loads(subprocess.check_output(command, timeout=90))
        assert result["kind"] == "discovery_evidence" and result["interchange_version"] == 1
        assert result["images"][0] == {"kind": "elf", "size": image.stat().st_size,
                                       "sha256": hashlib.sha256(image.read_bytes()).hexdigest()}
        assert result["images"][1]["sha256"] == hashlib.sha256(ccc.read_bytes()).hexdigest()
        sources = result["sources"]
        assert [s["id"] for s in sources] == list(range(7))
        assert [s["kind"] for s in sources] == [
            "elf_entries", "gp_candidates", "ee_flow", "ee_flow",
            "switch_scan", "dvp_overlays", "ccc_entries"]
        assert sources[2]["records"] == sources[3]["records"]
        assert sources[2]["scope"] == {"entry": 0x1000, "gp_seed": 0x1008}
        assert sources[2]["records"][0]["nodes"][0]["delay_pc"] == 0x1004
        assert sources[4]["records"][-1]["complete"] is True
        assert sources[5]["address_space"] == "elf_file_and_raw_dvp_fields"
        assert sources[5]["records"][-1]["kind"] == "dvp_overlay_summary"
        assert sources[6]["input"] == 1 and sources[6]["image"] == 0
        assert sources[6]["association"] == "caller_supplied_unverified"
        assert sources[6]["records"][0]["hints"][0]["name"] == "alias"
        assert all(s["input"] == 0 for s in sources[:-1])
        assert len(sources[0]["records"][0]["hints"]) == 4

        mpg = Path(temp) / "launches.vif"
        mpg.write_bytes(struct.pack("<11I", 0x4a0201ff, 0x8000033c, 0x2ff,
                                    0x8000033c, 0x400002ff, 0x14000000, 0x4a010000,
                                    0x8000033c, 0x2ff, 0x15000200, 0x1700ffff))
        result = json.loads(subprocess.check_output(
            command + ["--hw-tool", str(hw), "--mpg", str(mpg), "--vu-unit", "vu0"], timeout=90))
        stream_id = 2
        assert result["images"][stream_id]["sha256"] == hashlib.sha256(mpg.read_bytes()).hexdigest()
        launches, flows = result["sources"][-2:]
        assert launches["input"] == flows["input"] == stream_id
        assert launches["address_space"] == "vu0_micro_byte"
        refs = launches["scope"]["image_records"]
        assert [x["launch_offset"] for x in refs] == [20, 36, 40, None]
        assert flows["scope"]["image_records"] == refs[:-1]
        first, second, third, final = [result["images"][x["image"]] for x in refs]
        assert first["sha256"] != second["sha256"]
        assert second == third == final
        assert first["known_pairs"] == second["known_pairs"] == 2
        assert flows["records"][-1]["reason"] == "mscnt_requires_tpc"
        mpg_bundle = result
        sys.path.insert(0, str(script.parent))
        from discovery_evidence import sparse_identity
        from test_dvp_vu import fixture as dvp_fixture
        zero = {"pc": 0, "lower": 0, "upper": 0}
        empty = b"ee-reference:sparse-vu:v1" + bytes([0]) + struct.pack("<BI", 0, 512)
        assert sparse_identity("vu0", [])["sha256"] == hashlib.sha256(empty + bytes(512)).hexdigest()
        assert sparse_identity("vu0", [zero])["sha256"] == hashlib.sha256(
            empty + bytes([1]) + bytes(8) + bytes(511)).hexdigest()
        assert sparse_identity("vu0", []) != sparse_identity("vu0", [zero])
        assert sparse_identity("vu0", [zero])["sha256"] != sparse_identity("vu1", [zero])["sha256"]
        try:
            sparse_identity("vu0", [zero, zero])
        except ValueError:
            pass
        else:
            raise AssertionError("duplicate sparse slot accepted")

        overlay = Path(temp) / "overlay.elf"
        overlay.write_bytes(dvp_fixture())
        from discovery_evidence import attach_dvp
        # The fixture has no executable EE segment; test the placement adapter
        # independently of entry/GP discovery.
        from discovery_evidence import image_identity
        raw = overlay.read_bytes()
        placed = {"images": [image_identity(raw, "elf")], "sources": []}
        attach_dvp(placed, tool, raw, [(3, 0, "vu1", 0x100, 0x100),
                                      (3, 0, "vu1", 0x200, 0x200)])
        assert placed["images"][1]["sha256"] != placed["images"][2]["sha256"]
        assert placed["images"][1] == sparse_identity("vu1", [
            {"pc": 0x100, "lower": 0x8000033c, "upper": 0x400002ff},
            {"pc": 0x108, "lower": 0x8000033c, "upper": 0x2ff}])
        assert placed["sources"][0]["input"] == 0 and placed["sources"][0]["image"] == 1
        assert placed["sources"][0]["scope"]["file_offset"] == 400
        assert placed["sources"][0]["association"] == "caller_supplied_placement"
        placed.update(kind="discovery_evidence", interchange_version=1)
        from discovery_evidence import validate_bundle
        assert validate_bundle(placed, raw)

        trace = Path(temp) / "state.vutr"
        code = bytearray(16384)
        code2 = bytearray(code)
        struct.pack_into("<II", code2, 0, 0x8000033c, 0x400002ff)
        trace.write_bytes(b"VUTR" + struct.pack("<I", 3) + b"R" + bytes(67 * 16) +
                          b"M" + bytes(16384) + b"I" + code + b"PP" + b"I" + code2 + b"P" +
                          b"I" + code + b"P")
        result = json.loads(subprocess.check_output(
            command + ["--hw-tool", str(hw), "--vutrace", str(trace)], timeout=90))
        source = result["sources"][-1]
        assert source["kind"] == "vutrace" and source["association"] == "recorded_trace"
        refs = source["scope"]["image_records"]
        assert [ref["snapshot_index"] for ref in refs] == [0, 2, 3]
        first, second, third = [result["images"][ref["image"]] for ref in refs]
        assert first == third and first != second and first["known_pairs"] == 2048
        assert [row["code_image_index"] for row in source["records"]
                if row["kind"] == "vutrace_snapshot_summary"] == [0, 0, 1, 2]
        assert result["images"][source["input"]]["sha256"] == hashlib.sha256(trace.read_bytes()).hexdigest()
        trace.write_bytes(trace.read_bytes()[:-1])
        bad = subprocess.run(command + ["--hw-tool", str(hw), "--vutrace", str(trace)],
                             capture_output=True, check=False)
        assert bad.returncode != 0 and not bad.stdout

        transfers = Path(temp) / "transfers.json"
        transfer_input = {"kind": "ee_transfer_observations", "interchange_version": 1,
                          "elf_sha256": hashlib.sha256(image.read_bytes()).hexdigest(),
                          "transfers": [
                              {"source_pc": 0x1000, "source_word": 0x03e00008,
                               "source_register": 31, "target": 0x1008},
                              {"source_pc": 0x1004, "source_word": 0x0320f809,
                               "source_register": 25, "target": None},
                              {"source_pc": 0x1000, "source_word": 0x03e00008,
                               "source_register": 31, "target": 0x1002}]}
        transfers.write_text(json.dumps(transfer_input), encoding="utf-8")
        result = json.loads(subprocess.check_output(
            command + ["--ee-transfers", str(transfers), "--shared-bodies"], timeout=90))
        source, shared = result["sources"][-2:]
        assert source["association"] == "caller_supplied_unverified"
        observed = source["records"][0]["transfers"]
        assert observed[0]["source_word_matches_elf"] is False
        assert observed[0]["target_mapping"]["status"] == "executable_mapping"
        assert observed[1]["target_mapping"] is None
        assert observed[2]["target_mapping"]["status"] == "invalid_range"
        assert shared["records"][0]["records"] == []  # repeated identical entry is not ownership
        transfer_input["transfers"][0]["source_register"] = 1
        transfers.write_text(json.dumps(transfer_input), encoding="utf-8")
        bad = subprocess.run(command + ["--ee-transfers", str(transfers)], capture_output=True)
        assert bad.returncode != 0 and not bad.stdout

        # Independent linked WAX image: object dispatch, installed table,
        # two different method targets, and writable absolute pointer consumer.
        runtime_image = bytearray(512)
        runtime_image[:7] = b"\x7fELF\x01\x01\x01"
        struct.pack_into("<HHIIIIIHHHHHH", runtime_image, 16, 2, 8, 1, 0x1000, 52, 84,
                         0x00920000, 52, 32, 1, 40, 2, 0)
        struct.pack_into("<8I", runtime_image, 52, 1, 256, 0x1000, 0, 128, 132, 7, 4)
        struct.pack_into("<10I", runtime_image, 124, 0, 1, 7, 0x1000, 256, 128, 0, 0, 4, 0)
        words = [
            0x3c080000, 0x35081060, 0xac880000, 0x8c990000,
            0x8f390004, 0x03200008, 0, 0,
            0x3c080000, 0x35081070, 0xac880000, 0x03e00008, 0,
            0x3c080000, 0x8d191080, 0x03200008, 0,
            0x3c080000, 0x2409102c, 0xad091080, 0,
            0, 0, 0,
            0x1000, 0x102c, 0x1008, 0,
            0x1000, 0x102c, 0x100c, 0,
        ]
        struct.pack_into("<32I", runtime_image, 256, *words)
        runtime_file = Path(temp) / "runtime.elf"
        runtime_file.write_bytes(runtime_image)
        runtime_command = [sys.executable, str(script), "--elf-tool", str(tool),
                           "--elf", str(runtime_file), "--ee-transfers", str(transfers),
                           "--correlate-ee-transfers"]
        event = {"source_pc": 0x1014, "source_word": 0x03200008, "source_register": 25,
                 "target": 0x102c, "receiver": {"register": 4, "value": 0x2000},
                 "memory_reads": [{"load_pc": 0x100c, "address": 0x2000, "value": 0x1060},
                                  {"load_pc": 0x1010, "address": 0x1064, "value": 0x102c}]}
        conflict = copy.deepcopy(event)
        conflict["memory_reads"][1]["value"] = 0x1008
        wrong_word = {**event, "source_word": 0x0320f809}
        absolute = {"source_pc": 0x103c, "source_word": 0x03200008, "source_register": 25,
                    "target": 0x102c, "memory_reads": [
                        {"load_pc": 0x1038, "address": 0x1080, "value": 0x102c}]}
        runtime_input = {"kind": "ee_transfer_observations", "interchange_version": 1,
                         "elf_sha256": hashlib.sha256(runtime_image).hexdigest(),
                         "transfers": [event, conflict, wrong_word, absolute, event]}
        transfers.write_text(json.dumps(runtime_input), encoding="utf-8")
        correlated = json.loads(subprocess.check_output(runtime_command, timeout=90))
        runtime_rows = correlated["sources"][-1]["records"][0]["transfers"]
        assert len(runtime_rows) == 5 and runtime_rows[0]["index"] == 0 and runtime_rows[4]["index"] == 4
        object_result = runtime_rows[0]["static_correlation"]["object_dispatch"]
        assert object_result["receiver_register_matches"] and object_result["first_address_matches"]
        assert object_result["second_address_matches"] and object_result["loaded_target_matches"]
        assert object_result["compatible_linked_slot"]["linked_target_matches_observed"]
        assert object_result["compatible_linked_slot"]["family_relations"]["shared"] == 1
        assert runtime_rows[1]["static_correlation"]["object_dispatch"]["loaded_target_matches"] is False
        assert runtime_rows[2]["static_correlation"]["status"] == "source_not_matched"
        slot_result = runtime_rows[3]["static_correlation"]["pointer_slot"]
        assert slot_result["read_address_matches"] and slot_result["loaded_target_matches"]
        assert slot_result["observed_target_matches_assignment"]
        assert slot_result["linked_raw_matches"] is None
        assert runtime_rows[4]["static_correlation"] == runtime_rows[0]["static_correlation"]
        validate_bundle(correlated, bytes(runtime_image))
        altered = copy.deepcopy(correlated)
        altered["sources"][-1]["records"][0]["transfers"][0]["static_correlation"]["object_dispatch"]["table_base"] = 0
        try:
            validate_bundle(altered, bytes(runtime_image))
        except ValueError:
            pass
        else:
            raise AssertionError("accepted altered correlation")
        for mutation in ("duplicate_read", "bad_register", "bad_identity"):
            malformed = copy.deepcopy(runtime_input)
            if mutation == "duplicate_read":
                malformed["transfers"][0]["memory_reads"].append(event["memory_reads"][0])
            elif mutation == "bad_register":
                malformed["transfers"][0]["receiver"]["register"] = True
            else:
                malformed["elf_sha256"] = "0" * 64
            transfers.write_text(json.dumps(malformed), encoding="utf-8")
            bad = subprocess.run(runtime_command, capture_output=True, check=False, timeout=90)
            assert bad.returncode != 0 and not bad.stdout

        from discovery_evidence import append_shared_body_observations
        graph = {"images": [image_identity(image.read_bytes(), "elf")], "sources": []}
        for i, entry in enumerate((0x1000, 0x1004)):
            graph["sources"].append({"id": i, "kind": "ee_flow", "image": 0,
                "records": [{"entry": entry, "nodes": [
                    {"pc": 0x1008, "word": 0, "delay_pc": 0x100c, "delay_word": 1},
                    {"pc": 0x100c, "word": 1, "delay_pc": None, "delay_word": None}]}]})
        append_shared_body_observations(graph)
        observations = graph["sources"][-1]["records"][0]["records"]
        assert observations[0]["ordinary_entries"] == [0x1000, 0x1004]
        assert observations[1]["ordinary_delay_overlap"] is True
        assert not observations[1]["conflicting_words"]
        assert len(observations[1]["observations"]) == 4

        validator = script.parent / "validate_discovery_evidence.py"
        bundle_file = Path(temp) / "bundle.json"
        bundle_file.write_text(json.dumps(mpg_bundle), encoding="utf-8")
        assert subprocess.run([sys.executable, str(validator), str(bundle_file),
                               "--elf", str(image)], check=False, capture_output=True).returncode == 0
        for mutation in ("version", "source", "digest", "launch"):
            bad_bundle = copy.deepcopy(mpg_bundle)
            if mutation == "version":
                bad_bundle["interchange_version"] = True
            elif mutation == "source":
                bad_bundle["sources"][0]["input"] = 99999
            elif mutation == "digest":
                bad_bundle["images"][bad_bundle["sources"][-2]["scope"]["image_records"][0]["image"]]["sha256"] = "0" * 64
            else:
                bad_bundle["sources"][-1]["scope"]["image_records"][0]["launch_offset"] = 0
            bundle_file.write_text(json.dumps(bad_bundle), encoding="utf-8")
            assert subprocess.run([sys.executable, str(validator), str(bundle_file)],
                                  check=False, capture_output=True).returncode != 0
    print("Scoped discovery evidence: OK")


if __name__ == "__main__":
    main()
