"""Check actual native discovery JSON against the synthetic ELF fixture."""
import json
import subprocess
import sys
import struct
import tempfile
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
    # Independent linked synthetic image: distinct section-name and
    # empty symbol-name tables, with a mapped call and return.
    data = bytearray(512)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0x1000, 52, 84,
                     0x00920000, 52, 32, 1, 40, 5, 1)
    struct.pack_into("<8I", data, 52, 1, 320, 0x1000, 0, 16, 16, 5, 4)
    names = b"\0.shstrtab\0.text\0.symtab\0.strtab\0"
    data[288:288+len(names)] = names
    struct.pack_into("<10I", data, 124, 1, 3, 0, 0, 288, len(names), 0, 0, 1, 0)
    struct.pack_into("<10I", data, 164, 11, 1, 6, 0x1000, 336, 16, 0, 0, 4, 0)
    struct.pack_into("<I", data, 56, 336)
    struct.pack_into("<10I", data, 204, 17, 2, 0, 0, 352, 0, 4, 0, 4, 16)
    struct.pack_into("<10I", data, 244, 25, 3, 0, 0, 352, 0, 0, 0, 1, 0)
    struct.pack_into("<4I", data, 336, 0x0c000402, 0, 0x03e00008, 0)
    with tempfile.TemporaryDirectory() as directory:
        image = Path(directory) / "empty-symbols.elf"
        image.write_bytes(data)
        for mode, count in (("--entries-json", 1), ("--calls-json", 2)):
            report = json.loads(subprocess.check_output(
                [str(tool.resolve()), mode, str(image)], timeout=30))
            assert len(report["hints"]) == count
            assert report["hints"][0]["evidence"] == "elf_entry"
            assert report["rejected_entries"] == 0
            if count == 2:
                assert report["hints"][1]["address"] == 0x1008
                assert report["hints"][1]["evidence"] == "direct_jal"
        # Separate pattern mode; no legacy ELF or call hints are mixed in.
        for words, evidence, source_pc in (
            ((0x27bdffe0, 0xffbf0010, 0x03e00008, 0), "stack_frame", 0x1004),
            ((0x24820001, 0x03e00008, 0, 0), "leaf_return", 0x1004),
            ((0x67bdffe0, 0x7fbf0010, 0x03e00008, 0), "stack_frame", 0x1004),
            ((0x27bdffc0, 0xffb00020, 0, 0x7fbf0030), "stack_frame", 0x100c),
            ((0x27bdffe0, 0x3c020044, 0xffbf0010, 0), "stack_frame", 0x1008),
            ((0x27bdffe0, 0x8c820000, 0x14400001, 0xffbf0010), "stack_frame", 0x100c),
            ((0x27bdffe0, 0x8c820000, 0x54400001, 0xffbf0010), None, None),
            ((0x27bdffe0, 0x3c100044, 0xffbf0010, 0), None, None),
            ((0x27bdffe0, 0x8fbf0000, 0xffbf0010, 0), None, None),
            ((0x27bdffc0, 0xffb00030, 0, 0x7fbf0030), None, None),
            ((0x27bdffc0, 0xffb00020, 0xffb00010, 0x7fbf0030), None, None),
            ((0x27bdffc0, 0xffb00020, 0x27bd0010, 0x7fbf0030), None, None),
            ((0x27bdfff0, 0xffbf0010, 0x03e00008, 0), None, None),
            ((0x10000002, 0x27bdffe0, 0xffbf0010, 0), None, None),
            ((0x2f746573, 0x742e6269, 0x0000006e, 0), None, None),
            ((0x03e00008, 0, 0, 0), None, None),
        ):
            pattern_image = bytearray(data)
            struct.pack_into("<4I", pattern_image, 336, *words)
            image.write_bytes(pattern_image)
            report = json.loads(subprocess.check_output(
                [str(tool.resolve()), "--entry-patterns-json", str(image)], timeout=30))
            assert report["kind"] == "ee_entry_pattern_hints"
            assert report["interchange_version"] == 1 and report["words_examined"] == 4
            assert len(report["hints"]) == (1 if evidence else 0)
            if evidence:
                hint = report["hints"][0]
                assert hint["evidence"] == evidence and hint["address"] == 0x1000
                assert hint["size"] is None and hint["source_pc"] == source_pc
                assert hint["source_word"] == words[(source_pc - 0x1000) // 4]
                assert hint["file_offset"] == 336
            legacy = json.loads(subprocess.check_output(
                [str(tool.resolve()), "--entries-json", str(image)], timeout=30))
            assert legacy["kind"] == "elf_function_hints" and len(legacy["hints"]) == 1
        # Bounded aligned argument-setup tail stub with mapped targets.
        stub = bytearray(data)
        struct.pack_into("<II", stub, 68, 32, 32)
        struct.pack_into("<I", stub, 164+20, 32)
        struct.pack_into("<8I", stub, 336, 0x3c040055, 0x3c050000, 0x24842000,
                         0x24a5101c, 0x24060010, 0x08000407, 0x24070002, 0x03e00008)
        image.write_bytes(stub)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-patterns-json", str(image)], timeout=30))
        assert len(report["hints"]) == 1 and report["hints"][0]["evidence"] == "tail_stub"
        assert report["hints"][0]["source_pc"] == 0x1014
        audit = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-audit-json", str(image)], timeout=30))
        assert audit["records"][0]["tail_stubs"] == 1
        struct.pack_into("<I", stub, 336+12, 0x24a51020)
        image.write_bytes(stub)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-patterns-json", str(image)], timeout=30))
        assert report["hints"] == []
        # Extended bounded leaf: load, shift and store in the return delay.
        leaf = bytearray(data)
        struct.pack_into("<II", leaf, 68, 32, 32)
        struct.pack_into("<I", leaf, 164+20, 32)
        struct.pack_into("<8I", leaf, 336, 0x24820001, 0x03e00008, 0, 0,
                         0x8c820010, 0x00021080, 0x03e00008, 0xaca20000)
        image.write_bytes(leaf)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-patterns-json", str(image)], timeout=30))
        assert [(x["address"], x["evidence"]) for x in report["hints"]] == [
            (0x1000, "leaf_return"), (0x1010, "leaf_return")]
        struct.pack_into("<I", leaf, 336+16, 0x8fa20000)
        image.write_bytes(leaf)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-patterns-json", str(image)], timeout=30))
        assert len(report["hints"]) == 1
        # Short pre-allocation setup and store through a saved argument copy.
        frame = bytearray(data)
        struct.pack_into("<II", frame, 68, 32, 32)
        struct.pack_into("<I", frame, 164+20, 32)
        struct.pack_into("<8I", frame, 336, 0x3c020045, 0x27bdffe0, 0xffb20010,
                         0x00c0902d, 0xae400000, 0xffbf0018, 0, 0)
        image.write_bytes(frame)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-patterns-json", str(image)], timeout=30))
        assert [(x["address"], x["source_pc"]) for x in report["hints"]] == [
            (0x1004, 0x1014), (0x1000, 0x1014)]
        struct.pack_into("<I", frame, 336+12, 0x3c120045)
        image.write_bytes(frame)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-patterns-json", str(image)], timeout=30))
        assert report["hints"] == []
        scalar = bytearray(data)
        struct.pack_into("<II", scalar, 68, 32, 32)
        struct.pack_into("<I", scalar, 164+20, 32)
        struct.pack_into("<8I", scalar, 336, *range(1, 9))
        image.write_bytes(scalar)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-audit-json", str(image)], timeout=30))
        item = next(x for x in report["records"] if x["address"] == 0x1000)
        assert item["small_scalar_words"] == 8 and item["disposition"] == "retain_candidate"
        struct.pack_into("<I", scalar, 364, 0x10000)
        image.write_bytes(scalar)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-audit-json", str(image)], timeout=30))
        assert "small_scalar_words" not in next(x for x in report["records"] if x["address"] == 0x1000)
        # Mapped data source inside an executable segment is not a code section.
        pointer_image = bytearray(data)
        struct.pack_into("<II", pointer_image, 68, 40, 40)
        struct.pack_into("<10I", pointer_image, 204, 17, 1, 2, 0x1010, 352, 24, 0, 0, 4, 0)
        struct.pack_into("<4I", pointer_image, 336, 0x24820001, 0x03e00008, 0, 0)
        struct.pack_into("<6I", pointer_image, 352, 0x1000, 0x1004, 0x1000, 0x1008, 0x1001, 0x2000)
        image.write_bytes(pointer_image)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--pointer-entries-json", str(image)], timeout=30))
        assert report["kind"] == "ee_pointer_entry_hints" and report["interchange_version"] == 1
        assert report["words_examined"] == 6 and report["pointer_runs"] == 1
        assert report["selector_rejected"] == 1 and report["mapping_rejected"] == 1
        assert [hint["address"] for hint in report["hints"]] == [0x1000, 0x1004, 0x1000]
        for i, hint in enumerate(report["hints"]):
            assert hint["source_section"] == 3 and hint["source_program"] == 0
            assert hint["source_address"] == 0x1010 + i * 4
            assert hint["source_file_offset"] == 352 + i * 4
            assert hint["run_address"] == 0x1010 and hint["run_words"] == 3
        struct.pack_into("<I", pointer_image, 356, 0x1001)
        image.write_bytes(pointer_image)
        split = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--pointer-entries-json", str(image)], timeout=30))
        assert len(split["hints"]) == 2 and split["pointer_runs"] == 0
        assert all("run_address" not in hint for hint in split["hints"])
        assert report["families"] == [] and split["families"] == []
        # Registration-like rows with pointers separated by raw metadata.
        struct.pack_into("<6I", pointer_image, 352, 0x1000, 1, 0x1004, 3, 0x1000, 5)
        image.write_bytes(pointer_image)
        rows = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--pointer-entries-json", str(image)], timeout=30))
        assert rows["pointer_runs"] == 0 and len(rows["hints"]) == 3
        assert rows["families"] == [{
            "evidence": "fixed_stride_pointer_family", "source_section": 3,
            "source_program": 0, "first_slot": 0x1010, "first_file_offset": 352,
            "stride_bytes": 8, "rows": 3,
        }]
        struct.pack_into("<I", pointer_image, 360, 0x1001)
        image.write_bytes(pointer_image)
        broken = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--pointer-entries-json", str(image)], timeout=30))
        assert broken["families"] == [] and len(broken["hints"]) == 2
        # Independent audit fixture with embedded text and non-code section targets.
        audit_image = bytearray(data)
        struct.pack_into("<II", audit_image, 68, 56, 56)
        struct.pack_into("<I", audit_image, 164+20, 32)
        struct.pack_into("<10I", audit_image, 204, 17, 1, 2, 0x1020, 368, 24, 0, 0, 4, 0)
        struct.pack_into("<4I", audit_image, 336, 0x0c000404, 0x0c000408, 0, 0)
        audit_image[352:368] = b"asset/test.bin\x00\x00"
        struct.pack_into("<6I", audit_image, 368, 0x1010, 1, 0x1000, 3, 0x1010, 5)
        image.write_bytes(audit_image)
        audit = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-audit-json", str(image)], timeout=30))
        assert audit["kind"] == "ee_entry_audit" and audit["interchange_version"] == 1
        assert (audit["retained"], audit["withheld"], audit["conflicts"]) == (1, 2, 0)
        records = {item["address"]: item for item in audit["records"]}
        assert records[0x1010]["path_bytes"] == 14 and records[0x1010]["calls"] == 1
        assert records[0x1010]["pointers"] == records[0x1010]["family_memberships"] == 2
        assert records[0x1020]["data_sections"] == 1
        assert records[0x1010]["disposition"] == records[0x1020]["disposition"] == "withhold_data_hint"
        struct.pack_into("<I", audit_image, 24, 0x1010)
        image.write_bytes(audit_image)
        conflict = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-audit-json", str(image)], timeout=30))
        assert conflict["conflicts"] == 1 and conflict["withheld"] == 1
        assert next(x for x in conflict["records"] if x["address"] == 0x1010)["disposition"] == "conflicting_evidence"
        # A prose hint is also bounded and validated against the complete range.
        struct.pack_into("<I", audit_image, 24, 0x1000)
        audit_image[352:368] = b"hello world text"  # no NUL in the code section
        image.write_bytes(audit_image)
        # A following pointer starts with 0x10; it is not a string terminator.
        no_text = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-audit-json", str(image)], timeout=30))
        assert "text_bytes" not in next(x for x in no_text["records"] if x["address"] == 0x1010)
        audit_image[352:368] = b"hello world ok\x00\x00"
        image.write_bytes(audit_image)
        prose = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-audit-json", str(image)], timeout=30))
        assert next(x for x in prose["records"] if x["address"] == 0x1010)["text_bytes"] == 14
        audit_image[352:368] = b"Texture_Name123\x00"
        image.write_bytes(audit_image)
        identifier = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-audit-json", str(image)], timeout=30))
        item = next(x for x in identifier["records"] if x["address"] == 0x1010)
        assert item["identifier_bytes"] == 15 and item["disposition"] == "retain_candidate"
        assert "path_bytes" not in item and "text_bytes" not in item
        # Single WAX section contains both code and pointer data.
        wax = bytearray(data)
        struct.pack_into("<II", wax, 68, 32, 32)
        struct.pack_into("<I", wax, 164+8, 7)
        struct.pack_into("<I", wax, 164+20, 32)
        struct.pack_into("<8I", wax, 336, 0x24820001, 0x03e00008, 0,
                         0x1000, 0x1004, 0x1000, 0, 0)
        image.write_bytes(wax)
        normal = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--pointer-entries-json", str(image)], timeout=30))
        assert normal["hints"] == []
        mixed = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--mixed-pointer-entries-json", str(image)], timeout=30))
        assert mixed["kind"] == "ee_mixed_pointer_entry_hints"
        assert [x["address"] for x in mixed["hints"]] == [0x1000, 0x1004, 0x1000]
        assert all(x["source_flags"] == 7 for x in mixed["hints"])
        wax_audit = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--mixed-entry-audit-json", str(image)], timeout=30))
        assert wax_audit["kind"] == "ee_mixed_entry_audit"
        records = {x["address"]: x for x in wax_audit["records"]}
        assert records[0x1000]["mixed_pointers"] == 2 and not records[0x1000]["pointer_only"]
        assert records[0x1004]["mixed_pointers"] == 1 and records[0x1004]["pointer_only"]
        assert records[0x1004]["pointer_flow"] == "return_candidate"
        assert records[0x1004]["pointer_flow_nodes"] == 1 and wax_audit["pointer_returns"] == 1
        for word, expected, counter in (
            (0x01000008, "unresolved_transfer", "pointer_unresolved"),
            (0x0000000c, "incomplete_flow", "pointer_incomplete"),
            (0x08000401, "no_return", "pointer_no_return"),
        ):
            struct.pack_into("<I", wax, 340, word)
            image.write_bytes(wax)
            weak = json.loads(subprocess.check_output(
                [str(tool.resolve()), "--mixed-entry-audit-json", str(image)], timeout=30))
            item = next(x for x in weak["records"] if x["address"] == 0x1004)
            assert item["pointer_flow"] == expected and weak[counter] == 1
            assert item["disposition"] == "retain_candidate"
            boundaries = item["pointer_boundaries"]
            if expected == "incomplete_flow":
                assert boundaries["recognized_stop"] == 1 and boundaries["first_incomplete_pc"] == 0x1004
                assert boundaries["first_incomplete_word"] == word
                assert boundaries["stop_exception_effect"] == 1
                assert boundaries["stop_transfer_fields"] == boundaries["stop_system_context"] == 0
            elif expected == "unresolved_transfer":
                assert boundaries["unresolved"] == 1
            else:
                assert not any(boundaries.values())
        struct.pack_into("<I", wax, 340, 0x03e00008)
        # Reuse the WAX image for independent ordinary and delay membership.
        image.write_bytes(wax)
        relations = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--entry-relationships-json", str(image)], timeout=30))
        assert relations["kind"] == "ee_entry_relationships"
        assert relations["ordinary_pcs"] == 2 and relations["delay_pcs"] == 1
        assert relations["shared_ordinary_pcs"] == 1 and relations["shared_delay_pcs"] == 1
        assert relations["relations"] == [{"from": 0x1000, "to": 0x1004, "kind": "ordinary_entry"}]
        # AX without W remains excluded even in mixed mode.
        struct.pack_into("<I", wax, 164+8, 6)
        image.write_bytes(wax)
        ax = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--mixed-pointer-entries-json", str(image)], timeout=30))
        assert ax["hints"] == []
        image.write_bytes(data)
        gp = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--gp-json", str(image)], timeout=30))
        assert gp["candidates"] == []
        for offset, value in ((204+20, 16), (204+24, 5), (204+36, 0)):
            malformed = bytearray(data)
            struct.pack_into("<I", malformed, offset, value)
            image.write_bytes(malformed)
            for mode in ("--entries-json", "--calls-json", "--gp-json"):
                assert subprocess.run([str(tool.resolve()), mode, str(image)],
                                      capture_output=True, timeout=30).returncode != 0
        # Independent object-dependent dispatch fixture; no asserted runtime target.
        object_image = bytearray(data)
        struct.pack_into("<II", object_image, 68, 24, 24)
        struct.pack_into("<I", object_image, 164+20, 24)
        for intervening, accepted in ((0x24070010, True), (0x24080001, False),
                                      (0x10000001, False), (0xad090000, False)):
            struct.pack_into("<6I", object_image, 336, 0x8c88fffc, intervening,
                             0x01004825, 0x8d390020, 0x0320f809, 0)
            image.write_bytes(object_image)
            report = json.loads(subprocess.check_output(
                [str(tool.resolve()), "--object-dispatch-json", str(image)], timeout=30))
            assert report["kind"] == "ee_object_dispatch" and report["interchange_version"] == 1
            assert len(report["sites"]) == int(accepted)
            if accepted:
                site = report["sites"][0]
                assert site["root_register"] == 4 and site["source_register"] == 25
                assert site["jump_pc"] == 0x1010 and site["link"] and site["target"] is None
                assert [x["kind"] for x in site["dependencies"]] == ["load32", "copy", "load32"]
                assert [x["offset"] for x in site["dependencies"]] == [-4, 0, 32]
        image.write_bytes(b"not an elf")
        assert subprocess.run([str(tool.resolve()), "--object-dispatch-json", str(image)],
                              capture_output=True, timeout=30).returncode != 0
        # Independent WAX pointer run: lexical store plus offset-compatible dispatch.
        vtable_image = bytearray(data)
        struct.pack_into("<II", vtable_image, 68, 48, 48)
        struct.pack_into("<I", vtable_image, 164+8, 7)
        struct.pack_into("<I", vtable_image, 164+20, 48)
        struct.pack_into("<12I", vtable_image, 336, 0x3c080000, 0x35081020,
                         0xac880004, 0x8c990004, 0x8f390004, 0x03200008,
                         0, 0, 0x1000, 0x1004, 0x1008, 0)
        for address, offset, expected_stores, expected_slots in (
            (0x1020, 4, 1, 1), (0x1024, 4, 1, 1),
            (0x1024, 8, 1, 0), (0x1030, 4, 0, 0),
        ):
            struct.pack_into("<II", vtable_image, 340, 0x35080000 | address, 0xac880000 | offset)
            image.write_bytes(vtable_image)
            report = json.loads(subprocess.check_output(
                [str(tool.resolve()), "--vtable-evidence-json", str(image)], timeout=30))
            assert report["kind"] == "ee_vtable_evidence" and report["interchange_version"] == 1
            assert report["pointer_runs"] == 1 and len(report["shapes"]) == 1
            assert len(report["stores"]) == expected_stores and len(report["slots"]) == expected_slots
            if expected_slots:
                assert report["stores"][0]["table_address"] == address
                assert report["slots"][0]["slot_address"] == address + 4
                assert report["slots"][0]["linked_target"] == 0x1004 + address - 0x1020
                assert report["slots"][0]["runtime_target"] is None
        struct.pack_into("<12I", vtable_image, 336, 0x3c080000, 0x3508101c,
                         0xac880004, 0x8c990004, 0x8f390008, 0x03200008,
                         0, 0, 0, 0x1000, 0x1004, 0x1008)
        image.write_bytes(vtable_image)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--vtable-evidence-json", str(image)], timeout=30))
        assert len(report["stores"]) == len(report["slots"]) == 1
        assert report["stores"][0]["prefix_words"] == [0, 0]
        assert report["stores"][0]["table_address"] == 0x101c
        assert report["stores"][0]["run_address"] == 0x1024
        assert report["stores"][0]["table_file_offset"] == 364
        assert report["slots"][0]["linked_target"] == 0x1000
        struct.pack_into("<I", vtable_image, 364, 1)
        image.write_bytes(vtable_image)
        report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--vtable-evidence-json", str(image)], timeout=30))
        assert not report["stores"] and not report["slots"]
        image.write_bytes(b"not an elf")
        assert subprocess.run([str(tool.resolve()), "--vtable-evidence-json", str(image)],
                              capture_output=True, timeout=30).returncode != 0
        # Two independently installed pointer runs, shared methods and a differing slot.
        family_image = bytearray(data)
        struct.pack_into("<II", family_image, 68, 80, 80)
        struct.pack_into("<I", family_image, 164+8, 7)
        struct.pack_into("<I", family_image, 164+20, 80)
        struct.pack_into("<20I", family_image, 336,
                         0x3c080000, 0x35081030, 0xac880000,
                         0x3c080000, 0x35081040, 0xac880000,
                         0x03e00008, 0, 0, 0, 0, 0,
                         0x1000, 0x1004, 0x1008, 0,
                         0x1000, 0x1004, 0x100c, 0)
        image.write_bytes(family_image)
        family_report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--vtable-families-json", str(image)], timeout=30))
        assert family_report["kind"] == "ee_vtable_families"
        assert family_report["interchange_version"] == 1
        assert [x["base"] for x in family_report["layouts"]] == [0x1030, 0x1040]
        assert family_report["relations"] == [{
            "first": 0, "second": 1, "shared": 2, "distinct_shared": 2,
            "different": 1, "shared_offsets": [0, 4], "different_offsets": [8]}]
        # Different receiver field: common targets alone do not qualify.
        struct.pack_into("<I", family_image, 356, 0xac880004)
        image.write_bytes(family_image)
        family_report = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--vtable-families-json", str(image)], timeout=30))
        assert len(family_report["layouts"]) == 2 and not family_report["relations"]
        image.write_bytes(b"not an elf")
        assert subprocess.run([str(tool.resolve()), "--vtable-families-json", str(image)],
                              capture_output=True, timeout=30).returncode != 0
        assignment_image = bytearray(data)
        struct.pack_into("<III", assignment_image, 68, 48, 52, 7)
        struct.pack_into("<I", assignment_image, 164+20, 48)
        struct.pack_into("<12I", assignment_image, 336,
                         0x3c080000, 0x8d08102c, 0x01000008, 0,
                         0x3c090000, 0x240a1008, 0xad2a102c, 0x240a1010,
                         0xad2a102c, 0xad24102c, 0xad2a1030, 0)
        image.write_bytes(assignment_image)
        assignments = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--pointer-assignments-json", str(image)], timeout=30))
        assert assignments["kind"] == "ee_pointer_assignments"
        assert assignments["interchange_version"] == 1
        assert assignments["indirect_slots"] == 1 and assignments["stores"] == 4
        linked, zero_fill = assignments["slots"]
        assert linked["address"] == 0x102c and linked["jump_pcs"] == [0x1008]
        assert linked["linked_raw"] == 0 and linked["runtime_value"] is None
        assert linked["distinct_values"] == [0x1008, 0x1010]
        assert linked["conflicting_values"] and linked["unknown_values"] == 1
        assert linked["stores"][2]["value"] is None
        assert zero_fill["address"] == 0x1030 and zero_fill["file_offset"] is None
        assert zero_fill["linked_raw"] is None and zero_fill["runtime_value"] is None
        struct.pack_into("<I", assignment_image, 76, 5)
        image.write_bytes(assignment_image)
        assignments = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--pointer-assignments-json", str(image)], timeout=30))
        assert not assignments["slots"] and assignments["nonwritable_indirect_slots"] == 1
        image.write_bytes(b"not an elf")
        assert subprocess.run([str(tool.resolve()), "--pointer-assignments-json", str(image)],
                              capture_output=True, timeout=30).returncode != 0
        # Non-file-backed consumer with a copied load result.
        struct.pack_into("<I", assignment_image, 76, 7)
        struct.pack_into("<12I", assignment_image, 336,
                         0x3c080000, 0x8d091030, 0x24070010, 0x0120c825,
                         0x03200008, 0, 0x3c0a0000, 0x240b1010,
                         0xad4b1030, 0x240b1004, 0xad4b1030, 0)
        image.write_bytes(assignment_image)
        assignments = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--pointer-assignments-json", str(image)], timeout=30))
        assert assignments["legacy_indirect_slots"] == 0
        assert assignments["indirect_slots"] == assignments["additional_consumers"] == 1
        slot = assignments["slots"][0]
        assert slot["address"] == 0x1030 and slot["linked_raw"] is None
        assert slot["distinct_values"] == [0x1004, 0x1010] and slot["conflicting_values"]
        consumer = slot["consumers"][0]
        assert consumer["jump_pc"] == 0x1010 and consumer["load_pc"] == 0x1004
        assert consumer["copy_pcs"] == [0x100c] and not consumer["legacy"]
        struct.pack_into("<I", assignment_image, 344, 0x24090010)
        image.write_bytes(assignment_image)
        assignments = json.loads(subprocess.check_output(
            [str(tool.resolve()), "--pointer-assignments-json", str(image)], timeout=30))
        assert assignments["additional_consumers"] == 0 and not assignments["slots"][0]["jump_pcs"]
    print("Native discovery interchange: OK")


if __name__ == "__main__":
    main()
