"""Collect scoped discovery observations from immutable input snapshots.

This optional adapter composes native JSON, not human output. Each source
retains its original report; evidence is never merged into ownership.
"""
import argparse
import hashlib
import json
import subprocess
import struct
import tempfile
from pathlib import Path

from ccc.function_hints import executable_ranges, hints, read_bounded

MAX_REPORT = 256 * 1024 * 1024
MAX_SOURCES = 64


def image_identity(raw, kind):
    return {"kind": kind, "sha256": hashlib.sha256(raw).hexdigest(), "size": len(raw)}


def uint32(value):
    if type(value) is not int or not 0 <= value <= 0xffffffff:
        raise ValueError("expected uint32")
    return value


def parse_address(text):
    return uint32(int(text, 16 if text.lower().startswith("0x") else 10))


def native_report(tool, snapshot, mode, args, kinds, budget, summary=None, *, prefix=(), lines=False):
    report = snapshot.parent / "report.json"
    with report.open("wb") as output:
        subprocess.run([str(tool.resolve(strict=True)), *prefix, mode, str(snapshot), *map(str, args)],
                       stdout=output, check=True, timeout=120)
    size = report.stat().st_size
    if size > budget[0]:
        raise ValueError("aggregate native report exceeds limit")
    budget[0] -= size
    raw = report.read_bytes()
    records = ([json.loads(line) for line in raw.splitlines()] if summary or lines else [json.loads(raw)])
    if any(not isinstance(row, dict) or type(row.get("interchange_version")) is not int or
           row["interchange_version"] != 1 for row in records):
        raise ValueError("unexpected native interchange version")
    if summary:
        if not records or records[-1]["kind"] != summary or any(
                row["kind"] not in kinds for row in records[:-1]):
            raise ValueError("missing or unexpected native summary")
        if summary == "ee_switch_scan_summary" and (
                records[-1].get("complete") is not True or
                records[-1].get("sites") != len(records) - 1):
            raise ValueError("incomplete switch scan")
        if summary == "dvp_overlay_summary" and (
                records[-1].get("tables") != sum(row["kind"] == "dvp_overlay_table" for row in records[:-1]) or
                records[-1].get("records") != sum(row["kind"] == "dvp_overlay_record" for row in records[:-1])):
            raise ValueError("inconsistent DVP summary")
    elif any(row["kind"] not in kinds for row in records) or (not lines and len(records) != 1):
        raise ValueError("unexpected native discovery report")
    return records


def append_source(bundle, kind, image, space, scope, records, association="embedded_input", input_id=None):
    if len(bundle["sources"]) >= MAX_SOURCES:
        raise ValueError("source count exceeds limit")
    bundle["sources"].append({"id": len(bundle["sources"]), "kind": kind,
                              "image": image, "input": image if input_id is None else input_id,
                              "address_space": space, "association": association,
                              "scope": scope, "records": records})


def collect_elf(tool, image, ccc_raw=None, calls=False, flows=(), gp=None,
                switches=False, dvp=False):
    if len(flows) > MAX_SOURCES - 5:
        raise ValueError("too many flow requests")
    if gp is not None:
        uint32(gp)
    bundle = {"kind": "discovery_evidence", "interchange_version": 1,
              "images": [image_identity(image, "elf")], "sources": []}
    space = "ee_linked_virtual_byte"
    budget = [MAX_REPORT]
    with tempfile.TemporaryDirectory(prefix="ee-evidence-") as temp:
        snapshot = Path(temp) / "image.elf"
        snapshot.write_bytes(image)

        def collect(kind, mode, args, kinds, scope, address_space=space, summary=None):
            rows = native_report(tool, snapshot, mode, args, kinds, budget, summary)
            append_source(bundle, kind, 0, address_space, scope, rows)

        collect("elf_entries", "--calls-json" if calls else "--entries-json", (),
                ("elf_function_hints",), {"calls": calls})
        collect("gp_candidates", "--gp-json", (), ("ee_gp_candidates",), {"selection": "none"})
        for entry in flows:
            entry = uint32(entry)
            collect("ee_flow", "--ee-flow-json", (entry,) if gp is None else (entry, gp),
                    ("ee_flow_candidates",), {"entry": entry, "gp_seed": gp})
            row = bundle["sources"][-1]["records"][0]
            if row.get("entry") != entry or row.get("gp_seed") != gp:
                raise ValueError("EE flow scope mismatch")
        if switches:
            collect("switch_scan", "--scan-switches-jsonl", () if gp is None else (gp,),
                    ("ee_jump_table_candidates",), {"gp_seed": gp, "scan": "executable_sections"},
                    summary="ee_switch_scan_summary")
        if dvp:
            collect("dvp_overlays", "--dvp-jsonl", (),
                    ("dvp_overlay_table", "dvp_overlay_record"), {"placement": "unresolved"},
                    "elf_file_and_raw_dvp_fields", "dvp_overlay_summary")
    if ccc_raw is not None:
        bundle["images"].append(image_identity(ccc_raw, "ccc_database"))
        record = hints(image, json.loads(ccc_raw))
        append_source(bundle, "ccc_entries", 0, space, {"format_version": 15}, [record],
                      "caller_supplied_unverified", 1)
    return bundle



def sparse_identity(unit, slots):
    """Canonical sparse identity includes unit and unknown/known state."""
    count = {"vu0": 512, "vu1": 2048}[unit]
    if not isinstance(slots, list) or len(slots) > count:
        raise ValueError("invalid sparse VU slots")
    known = {}
    for row in slots:
        pc = uint32(row["pc"])
        if pc % 8 or pc // 8 >= count or pc in known:
            raise ValueError("invalid or duplicate sparse VU slot")
        known[pc] = (uint32(row["lower"]), uint32(row["upper"]))
    digest = hashlib.sha256()
    digest.update(b"ee-reference:sparse-vu:v1" + bytes([0]))
    digest.update(struct.pack("<BI", 0 if unit == "vu0" else 1, count))
    for index in range(count):
        pair = known.get(index * 8)
        digest.update(bytes([0]) if pair is None else bytes([1]) + struct.pack("<II", *pair))
    return {"kind": "sparse_vu_image", "unit": unit, "slot_count": count,
            "known_pairs": len(known), "sha256": digest.hexdigest()}


def attach_mpg(bundle, tool, raw, unit, cycle=None):
    if unit not in ("vu0", "vu1") or len(raw) > 64 * 1024 * 1024:
        raise ValueError("invalid MPG capture")
    if cycle is not None and (len(cycle) != 2 or any(type(x) is not int or not 1 <= x <= 256 for x in cycle)):
        raise ValueError("invalid initial VIF cycle")
    if len(bundle["sources"]) + 2 > MAX_SOURCES:
        raise ValueError("source count exceeds limit")
    input_id = len(bundle["images"])
    bundle["images"].append(image_identity(raw, "vif_stream"))
    budget = [MAX_REPORT]
    args = (unit,) if cycle is None else (unit, *cycle)
    with tempfile.TemporaryDirectory(prefix="ee-vu-evidence-") as temp:
        snapshot = Path(temp) / "capture.vif"
        snapshot.write_bytes(raw)
        launches = native_report(tool, snapshot, "mpg-launches", args,
                                 ("static_mpg_launch", "static_mpg_image"), budget,
                                 "device_stream_summary", prefix=("--json",))
        flows = native_report(tool, snapshot, "mpg-flow", args,
                              ("vu_flow_candidates", "vu_flow_unresolved_launch"), budget, lines=True)
    if (len(launches) < 2 or launches[-2]["kind"] != "static_mpg_image" or
            any(row["kind"] != "static_mpg_launch" for row in launches[:-2]) or
            launches[-1].get("entries") != len(launches) - 2 or len(flows) != len(launches) - 2):
        raise ValueError("inconsistent MPG launch summary")
    identities = []
    previous = -1
    for index, row in enumerate(launches[:-1]):
        identity = sparse_identity(unit, row["slots"])
        if (row.get("unit") != unit or row.get("slot_count") != identity["slot_count"] or
                row.get("known_pairs") != identity["known_pairs"]):
            raise ValueError("inconsistent MPG image metadata")
        image_id = len(bundle["images"])
        bundle["images"].append(identity)
        if index == len(flows):
            identities.append({"image": image_id, "record": index, "launch_offset": None})
            continue
        offset = uint32(row["command_offset"])
        if offset <= previous or offset % 4 or offset + 4 > len(raw):
            raise ValueError("invalid MPG launch offset")
        previous = offset
        flow = flows[index]
        if flow.get("launch_offset") != offset:
            raise ValueError("MPG flow launch mismatch")
        if row["candidate_pc"] is None:
            if flow["kind"] != "vu_flow_unresolved_launch" or flow.get("reason") != "mscnt_requires_tpc":
                raise ValueError("unexpected unresolved launch")
        elif (flow["kind"] != "vu_flow_candidates" or flow.get("unit") != unit or
              flow.get("entry") != row["candidate_pc"]):
            raise ValueError("MPG flow entry mismatch")
        if flow["kind"] == "vu_flow_candidates":
            check_vu_words(flow, row["slots"])
        identities.append({"image": image_id, "record": index, "launch_offset": offset})
    scope = {"unit": unit, "initial_cycle": cycle, "image_records": identities}
    append_source(bundle, "mpg_launches", input_id, unit + "_micro_byte", scope, launches)
    append_source(bundle, "mpg_flow", input_id, unit + "_micro_byte",
                  {"unit": unit, "initial_cycle": cycle, "image_records": identities[:-1]}, flows)


def check_vu_words(graph, slots):
    known = {slot["pc"]: (slot["lower"], slot["upper"]) for slot in slots}
    for node in graph["nodes"]:
        for pc_key, words_key in (("pc", "words"), ("delay_pc", "delay_words")):
            pc, words = node[pc_key], node[words_key]
            expected = known.get(pc)
            actual = None if words is None else (uint32(words["lower"]), uint32(words["upper"]))
            if actual != expected:
                raise ValueError("VU flow words disagree with sparse image")


def attach_dvp(bundle, tool, image, requests):
    if len(requests) > MAX_SOURCES - len(bundle["sources"]):
        raise ValueError("too many DVP requests")
    if image_identity(image, "elf") != bundle["images"][0]:
        raise ValueError("DVP input identity mismatch")
    budget = [MAX_REPORT]
    with tempfile.TemporaryDirectory(prefix="ee-dvp-evidence-") as temp:
        snapshot = Path(temp) / "image.elf"
        snapshot.write_bytes(image)
        for table, record, unit, base, entry in requests:
            table, record, base, entry = map(uint32, (table, record, base, entry))
            count = {"vu0": 512, "vu1": 2048}[unit]
            rows = native_report(tool, snapshot, "--dvp-flow-json",
                                 (table, record, unit, base, entry), ("dvp_vu_candidate",), budget)
            row = rows[0]
            if (row.get("table_section"), row.get("record_index"), row.get("unit"),
                    row.get("base"), row.get("placement")) != (
                    table, record, unit, base, "caller_supplied_byte_base"):
                raise ValueError("DVP placement scope mismatch")
            offset, size = uint32(row["file_offset"]), uint32(row["size"])
            if (not size or size % 8 or base % 8 or offset + size > len(image) or
                    base + size > count * 8 or entry % 8 or not base <= entry < base + size):
                raise ValueError("invalid DVP payload range")
            slots = [{"pc": base + i * 8, "lower": lower, "upper": upper}
                     for i, (lower, upper) in enumerate(struct.iter_unpack("<II", image[offset:offset + size]))]
            graph = row["flow"]
            if (graph.get("kind"), graph.get("interchange_version"), graph.get("unit"),
                    graph.get("entry"), graph.get("launch_offset")) != (
                    "vu_flow_candidates", 1, unit, entry, None):
                raise ValueError("DVP flow scope mismatch")
            check_vu_words(graph, slots)
            image_id = len(bundle["images"])
            bundle["images"].append(sparse_identity(unit, slots))
            append_source(bundle, "dvp_flow", image_id, unit + "_micro_byte",
                          {"table_section": table, "record_index": record, "unit": unit,
                           "base": base, "entry": entry, "placement": "caller_supplied_byte_base",
                           "file_offset": offset, "size": size}, rows,
                          "caller_supplied_placement", 0)



def attach_vutrace(bundle, tool, raw):
    if len(raw) > 64 * 1024 * 1024 or len(bundle["sources"]) >= MAX_SOURCES:
        raise ValueError("trace input or source count exceeds limit")
    budget = [MAX_REPORT]
    with tempfile.TemporaryDirectory(prefix="ee-vutrace-evidence-") as temp:
        snapshot = Path(temp) / "capture.vutr"
        snapshot.write_bytes(raw)
        rows = native_report(tool, snapshot, "vutrace-images", (),
                             ("vutrace_snapshot_summary", "vutrace_code_image"), budget,
                             "device_stream_summary", prefix=("--json",))
    if rows[-1].get("stream") != "vutrace-images":
        raise ValueError("unexpected trace summary")
    input_id = len(bundle["images"])
    bundle["images"].append(image_identity(raw, "vutrace_v3"))
    refs = []
    previous = -1
    snapshot_index = 0
    active_image = None
    active_code = None
    pending_image = False
    for index, row in enumerate(rows[:-1]):
        if row.get("unit") != "vu1" or row.get("trace_version") != 3:
            raise ValueError("invalid VUTR unit/version")
        if row["kind"] == "vutrace_code_image":
            if (pending_image or row["image_index"] != len(refs) or
                    row["snapshot_index"] != snapshot_index):
                raise ValueError("invalid trace code image order")
            code_hex = row["code_hex"]
            if not isinstance(code_hex, str) or len(code_hex) != 32768:
                raise ValueError("invalid trace code length")
            code = bytes.fromhex(code_hex)
            if len(code) != 16384 or code == active_code:
                raise ValueError("invalid or duplicate consecutive trace code image")
            active_code = code
            slots = [{"pc": i * 8, "lower": lower, "upper": upper}
                     for i, (lower, upper) in enumerate(struct.iter_unpack("<II", code))]
            active_image = len(bundle["images"])
            bundle["images"].append(sparse_identity("vu1", slots))
            refs.append({"image": active_image, "record": index,
                         "snapshot_index": snapshot_index, "code_image_index": row["image_index"]})
            pending_image = True
            continue
        offset = uint32(row["packet_offset"])
        pc = uint32(row["pc"])
        if (active_code is None or row["index"] != snapshot_index or
                row["code_image_index"] != len(refs) - 1 or offset <= previous or
                offset >= len(raw) or raw[offset] != ord("P") or pc % 8 or pc >= 16384 or
                struct.unpack_from("<II", active_code, pc) != (row["lower"], row["upper"])):
            raise ValueError("invalid trace snapshot association")
        pending_image = False
        previous = offset
        snapshot_index += 1
    if pending_image or rows[-1].get("entries") != snapshot_index:
        raise ValueError("inconsistent trace snapshot count")
    append_source(bundle, "vutrace", input_id, "vu1_micro_byte",
                  {"trace_version": 3, "image_records": refs,
                   "snapshot_semantics": "recorded_state_not_retirement"}, rows,
                  "recorded_trace")



def linked_word(image, ranges, address):
    """Return the raw word and location only for a unique executable mapping."""
    address = uint32(address)
    end = address + 4
    if address % 4 or end > 1 << 32:
        return {"status": "invalid_range"}
    overlaps = [row for row in ranges if row[0] < end and address < row[1]]
    if len(overlaps) > 1:
        return {"status": "ambiguous"}
    if not overlaps:
        return {"status": "unmapped"}
    start, _, file_end, offset, segment, flags = overlaps[0]
    if address < start or end > file_end:
        return {"status": "not_file_backed"}
    if not flags & 1:
        return {"status": "not_executable"}
    location = offset + address - start
    return {"status": "executable_mapping", "program": segment, "file_offset": location,
            "word": struct.unpack_from("<I", image, location)[0]}


TRANSFER_STATIC_MODES = {
    "dispatch": ("--object-dispatch-json", "ee_object_dispatch"),
    "tables": ("--vtable-evidence-json", "ee_vtable_evidence"),
    "families": ("--vtable-families-json", "ee_vtable_families"),
    "assignments": ("--pointer-assignments-json", "ee_pointer_assignments"),
}


def transfer_observations(event):
    """Optional values reported by a caller, not sampled by the adapter."""
    result = {}
    if "receiver" in event:
        receiver = event["receiver"]
        if not isinstance(receiver, dict) or set(receiver) != {"register", "value"}:
            raise ValueError("invalid receiver observation")
        register = uint32(receiver["register"])
        if register > 31:
            raise ValueError("invalid receiver register")
        value = receiver["value"]
        result["receiver"] = {"register": register, "value": None if value is None else uint32(value)}
    if "memory_reads" in event:
        reads = event["memory_reads"]
        if not isinstance(reads, list) or len(reads) > 16:
            raise ValueError("invalid transfer memory reads")
        seen = set()
        result["memory_reads"] = []
        for read in reads:
            if not isinstance(read, dict) or set(read) != {"load_pc", "address", "value"}:
                raise ValueError("invalid memory read observation")
            pc, address = uint32(read["load_pc"]), uint32(read["address"])
            if pc % 4 or address % 4 or pc in seen:
                raise ValueError("unaligned or duplicate memory read")
            seen.add(pc)
            value = read["value"]
            result["memory_reads"].append({"load_pc": pc, "address": address,
                                          "value": None if value is None else uint32(value)})
    return result


def transfer_static_reports(tool, image):
    with tempfile.TemporaryDirectory(prefix="ee-transfer-correlation-") as temp:
        snapshot = Path(temp) / "image.elf"
        snapshot.write_bytes(image)
        budget = [MAX_REPORT]
        return {key: native_report(tool, snapshot, mode, (), (kind,), budget)[0]
                for key, (mode, kind) in TRANSFER_STATIC_MODES.items()}


def correlate_transfers(events, reports):
    """Exact linked PC/word and observed address/value joins; no runtime proof."""
    if not isinstance(reports, dict) or set(reports) != set(TRANSFER_STATIC_MODES):
        raise ValueError("invalid transfer static report set")
    for key, (_, kind) in TRANSFER_STATIC_MODES.items():
        row = reports[key]
        if (not isinstance(row, dict) or row.get("kind") != kind or
                type(row.get("interchange_version")) is not int or row["interchange_version"] != 1):
            raise ValueError("invalid transfer static report")
    work = 16000000

    def charge(count=1):
        nonlocal work
        work -= count
        if work < 0:
            raise ValueError("transfer correlation work exceeds limit")

    dispatches = {}
    for site in reports["dispatch"]["sites"]:
        charge()
        pc = uint32(site["jump_pc"])
        if pc in dispatches:
            raise ValueError("duplicate dispatch PC")
        dispatches[pc] = site
    shapes = {}
    for index, shape in enumerate(reports["tables"]["shapes"]):
        for pc in shape["jump_pcs"]:
            charge()
            if pc in shapes:
                raise ValueError("duplicate dispatch shape PC")
            shapes[pc] = index
    stores = reports["tables"]["stores"]
    compatible = {}
    for slot in reports["tables"]["slots"]:
        charge()
        store_index, shape_index = slot["store_index"], slot["shape_index"]
        if (type(store_index) is not int or not 0 <= store_index < len(stores) or
                type(shape_index) is not int or not 0 <= shape_index < len(reports["tables"]["shapes"])):
            raise ValueError("invalid table slot reference")
        store = stores[store_index]
        key = (shape_index, store["table_address"], slot["slot_address"])
        item = compatible.setdefault(key, {"linked_target": slot["linked_target"], "store_count": 0})
        if item["linked_target"] != slot["linked_target"]:
            raise ValueError("conflicting linked slot contents")
        item["store_count"] += 1
    layouts = reports["families"]["layouts"]
    family_counts = {}
    for relation in reports["families"]["relations"]:
        first, second = relation["first"], relation["second"]
        if (type(first) is not int or type(second) is not int or
                not 0 <= first < second < len(layouts)):
            raise ValueError("invalid family relation reference")
        for index in (first, second):
            base = layouts[index]["base"]
            for kind in ("shared_offsets", "different_offsets"):
                for offset in relation[kind]:
                    charge()
                    counts = family_counts.setdefault((base, offset), {"shared": 0, "different": 0})
                    counts["shared" if kind == "shared_offsets" else "different"] += 1
    assignments = {}
    for slot in reports["assignments"]["slots"]:
        charge()
        values = set()
        for store in slot["stores"]:
            charge()
            if store["executable_candidate"] and store["value"] is not None:
                values.add(uint32(store["value"]["value"]))
        for consumer in slot["consumers"]:
            charge()
            pc = uint32(consumer["jump_pc"])
            if pc in assignments:
                raise ValueError("duplicate pointer consumer PC")
            assignments[pc] = (slot, consumer, values)

    def equal(observed, expected):
        return None if observed is None or expected is None else observed == expected

    def address(base, offset):
        return None if base is None else (base + offset) & 0xffffffff

    results = []
    for event in events:
        charge()
        result = {"status": "source_not_matched", "object_dispatch": None, "pointer_slot": None}
        results.append(result)
        if event["source_word_matches_elf"] is not True:
            continue
        result["status"] = "linked_source_matched"
        pc, word, register, target = (event[k] for k in
                                      ("source_pc", "source_word", "source_register", "target"))
        observations = transfer_observations(event)
        reads = {read["load_pc"]: read for read in observations.get("memory_reads", [])}
        receiver = observations.get("receiver")
        site = dispatches.get(pc)
        if site is not None and site["jump_word"] == word and site["source_register"] == register:
            loads = [step for step in site["dependencies"] if step["kind"] == "load32"]
            if len(loads) != 2:
                raise ValueError("invalid object dispatch dependencies")
            first, second = loads
            first_read, second_read = reads.get(first["pc"]), reads.get(second["pc"])
            receiver_matches = None if receiver is None else receiver["register"] == site["root_register"]
            receiver_value = receiver["value"] if receiver_matches else None
            table_base = first_read["value"] if first_read else None
            slot_address = address(table_base, second["offset"])
            first_address_matches = equal(first_read["address"] if first_read else None,
                                          address(receiver_value, first["offset"]))
            second_address_matches = equal(second_read["address"] if second_read else None, slot_address)
            target_matches = equal(second_read["value"] if second_read else None, target)
            compatible_slot = None
            if table_base is not None and slot_address is not None and pc in shapes:
                shape_index = shapes[pc]
                shape = reports["tables"]["shapes"][shape_index]
                if (shape["receiver_offset"], shape["table_offset"]) != (first["offset"], second["offset"]):
                    raise ValueError("dispatch shape mismatch")
                observed_slot = compatible.get((shape_index, table_base, slot_address))
                if observed_slot is not None:
                    compatible_slot = {**observed_slot,
                        "linked_target_matches_observed": equal(observed_slot["linked_target"], target),
                        "family_relations": family_counts.get((table_base, second["offset"]),
                                                              {"shared": 0, "different": 0})}
            result["object_dispatch"] = {
                "root_register": site["root_register"], "receiver_offset": first["offset"],
                "table_offset": second["offset"], "first_load_pc": first["pc"],
                "second_load_pc": second["pc"], "receiver_register_matches": receiver_matches,
                "first_address_matches": first_address_matches, "table_base": table_base,
                "expected_slot_address": slot_address, "second_address_matches": second_address_matches,
                "loaded_target_matches": target_matches, "compatible_linked_slot": compatible_slot}
        assignment = assignments.get(pc)
        if assignment is not None:
            slot, consumer, values = assignment
            if consumer["jump_word"] == word and consumer["source_register"] == register:
                read = reads.get(consumer["load_pc"])
                result["pointer_slot"] = {
                    "address": slot["address"], "load_pc": consumer["load_pc"],
                    "read_address_matches": equal(read["address"] if read else None, slot["address"]),
                    "loaded_target_matches": equal(read["value"] if read else None, target),
                    "linked_raw_matches": equal(slot["linked_raw"], target),
                    "observed_target_matches_assignment": None if target is None else target in values,
                    "distinct_values": len(slot["distinct_values"]),
                    "unknown_values": slot["unknown_values"], "store_count": len(slot["stores"])}
    return results


def validate_transfer_events(events, image=None):
    if not isinstance(events, list) or len(events) > 1000000:
        raise ValueError("invalid transfer observations")
    ranges = executable_ranges(image) if image is not None else None
    if ranges is not None and 2 * len(events) * len(ranges) > 16000000:
        raise ValueError("transfer mapping work exceeds limit")
    for index, event in enumerate(events):
        if not isinstance(event, dict) or type(event["index"]) is not int or event["index"] != index:
            raise ValueError("invalid transfer index")
        pc, word, register = (uint32(event[k]) for k in ("source_pc", "source_word", "source_register"))
        target = event["target"]
        if target is not None:
            uint32(target)
        if (pc % 4 or register > 31 or register != (word >> 21) & 31 or
                not ((word & 0xfc1fffff) == 8 or (word & 0xfc1f07ff) == 9)):
            raise ValueError("invalid indirect transfer selector or register")
        transfer_observations(event)
        match = event["source_word_matches_elf"]
        if match is not None and type(match) is not bool:
            raise ValueError("invalid source match")
        if ranges is not None:
            source = linked_word(image, ranges, pc)
            expected_match = source["word"] == word if source["status"] == "executable_mapping" else None
            if (event["source_mapping"] != source or match is not expected_match or
                    event["target_mapping"] != (None if target is None else linked_word(image, ranges, target))):
                raise ValueError("transfer mapping mismatch")


def attach_ee_transfers(bundle, image, raw, tool=None):
    """Import caller-supplied normalized JR/JALR observations, not an execution log parser."""
    if image_identity(image, "elf") != bundle["images"][0]:
        raise ValueError("transfer subject ELF identity mismatch")
    report = json.loads(raw)
    if (not isinstance(report, dict) or report.get("kind") != "ee_transfer_observations" or
            type(report.get("interchange_version")) is not int or report["interchange_version"] != 1 or
            report.get("elf_sha256") != bundle["images"][0]["sha256"] or
            not isinstance(report.get("transfers"), list)):
        raise ValueError("invalid transfer input or declared ELF identity")
    transfers = report["transfers"]
    ranges = executable_ranges(image)
    if len(transfers) > 1000000 or 2 * len(transfers) * len(ranges) > 16000000:
        raise ValueError("transfer mapping work exceeds limit")
    results = []
    for index, event in enumerate(transfers):
        if not isinstance(event, dict):
            raise ValueError("invalid transfer event")
        observations = transfer_observations(event)
        pc = uint32(event["source_pc"])
        word = uint32(event["source_word"])
        register = uint32(event["source_register"])
        target = event["target"]
        if target is not None:
            target = uint32(target)
        if (pc % 4 or register > 31 or register != (word >> 21) & 31 or
                not ((word & 0xfc1fffff) == 8 or (word & 0xfc1f07ff) == 9)):
            raise ValueError("invalid indirect transfer selector or register")
        source = linked_word(image, ranges, pc)
        match = (source["word"] == word if source["status"] == "executable_mapping" else None)
        results.append({"index": index, "source_pc": pc, "source_word": word,
                        "source_register": register, "target": target,
                        "source_mapping": source, "source_word_matches_elf": match,
                        "target_mapping": None if target is None else linked_word(image, ranges, target),
                        **observations})
    record = {"kind": "ee_transfer_evidence", "interchange_version": 1, "transfers": results}
    if tool is not None:
        reports = transfer_static_reports(tool, image)
        record["static_reports"] = reports
        for event, correlation in zip(results, correlate_transfers(results, reports)):
            event["static_correlation"] = correlation
    input_id = len(bundle["images"])
    bundle["images"].append(image_identity(raw, "ee_transfer_input"))
    append_source(bundle, "ee_transfers", 0, "ee_linked_virtual_byte",
                  {"declared_elf_sha256": report["elf_sha256"],
                   "runtime_image_identity": "unverified", "order": "input_order"},
                  [record], "caller_supplied_unverified", input_id)


def append_shared_body_observations(bundle):
    """Report ordinary-entry graph overlap, not inferred function ownership."""
    observations = {}
    visits = 0
    for source in bundle["sources"]:
        if source["kind"] != "ee_flow":
            continue
        graph = source["records"][0]
        for index, node in enumerate(graph["nodes"]):
            for role, pc, word in (("ordinary", node["pc"], node["word"]),
                                   ("delay", node["delay_pc"], node["delay_word"])):
                if pc is None or word is None:
                    continue
                visits += 1
                if visits > 1000000:
                    raise ValueError("shared-body observation work exceeds limit")
                key = (source["image"], uint32(pc))
                observations.setdefault(key, []).append(
                    {"source": source["id"], "node": index, "entry": graph["entry"],
                     "role": role, "word": uint32(word)})
    records = []
    for (image_id, pc), refs in sorted(observations.items()):
        entries = sorted({ref["entry"] for ref in refs if ref["role"] == "ordinary"})
        roles = {ref["role"] for ref in refs}
        if len(entries) > 1 or len(roles) > 1:
            records.append({"image": image_id, "pc": pc, "ordinary_entries": entries,
                            "ordinary_delay_overlap": len(roles) > 1,
                            "conflicting_words": len({ref["word"] for ref in refs}) > 1,
                            "observations": refs})
    append_source(bundle, "shared_body_candidates", 0, "ee_linked_virtual_byte",
                  {"basis": "selected_ee_flow_graphs", "ownership": "not_inferred"},
                  [{"kind": "ee_shared_body_observations", "interchange_version": 1,
                    "records": records}], "derived_static_observations")



def validate_bundle(bundle, elf_bytes=None):
    """Validate version-1 envelope, source references and retained sparse identities.

    Raw input hashes are claims unless the original input is supplied. Native
    payload semantics remain governed by their individual interchange contracts.
    """
    def require(condition, message):
        if not condition:
            raise ValueError(message)

    def integer(value, upper):
        return type(value) is int and 0 <= value < upper

    require(isinstance(bundle, dict) and bundle.get("kind") == "discovery_evidence" and
            type(bundle.get("interchange_version")) is int and bundle["interchange_version"] == 1,
            "invalid discovery envelope version")
    images, sources = bundle["images"], bundle["sources"]
    require(isinstance(images, list) and 1 <= len(images) <= 16384 and
            isinstance(sources, list) and len(sources) <= MAX_SOURCES, "invalid envelope counts")
    for image in images:
        digest = image["sha256"]
        require(isinstance(digest, str) and len(digest) == 64 and
                all(ch in "0123456789abcdef" for ch in digest), "invalid image SHA-256")
        if image["kind"] == "sparse_vu_image":
            count = {"vu0": 512, "vu1": 2048}.get(image["unit"])
            require(count is not None and image["slot_count"] == count and
                    integer(image["known_pairs"], count + 1), "invalid sparse image metadata")
        else:
            require(image["kind"] in ("elf", "ccc_database", "vif_stream", "vutrace_v3", "ee_transfer_input")
                    and integer(image["size"], MAX_REPORT + 1), "invalid input image metadata")
    require(images[0]["kind"] == "elf", "missing primary ELF identity")
    if elf_bytes is not None:
        require(images[0] == image_identity(elf_bytes, "elf"), "supplied ELF identity mismatch")

    single = {"elf_entries": "elf_function_hints", "gp_candidates": "ee_gp_candidates",
              "ee_flow": "ee_flow_candidates", "ccc_entries": "ccc_function_hints",
              "dvp_flow": "dvp_vu_candidate", "ee_transfers": "ee_transfer_evidence",
              "shared_body_candidates": "ee_shared_body_observations"}
    streams = {"switch_scan": ({"ee_jump_table_candidates"}, "ee_switch_scan_summary"),
               "dvp_overlays": ({"dvp_overlay_table", "dvp_overlay_record"}, "dvp_overlay_summary"),
               "mpg_launches": ({"static_mpg_launch", "static_mpg_image"}, "device_stream_summary"),
               "vutrace": ({"vutrace_code_image", "vutrace_snapshot_summary"}, "device_stream_summary")}
    for sid, source in enumerate(sources):
        require(type(source["id"]) is int and source["id"] == sid and
                integer(source["image"], len(images)) and integer(source["input"], len(images)),
                "invalid source reference")
        kind, scope, rows = source["kind"], source["scope"], source["records"]
        require(isinstance(scope, dict) and isinstance(rows, list) and
                all(isinstance(row, dict) and type(row.get("interchange_version")) is int and
                    row["interchange_version"] == 1 for row in rows), "invalid source records")
        if kind in single:
            require(len(rows) == 1 and rows[0]["kind"] == single[kind], "invalid single report")
        elif kind in streams:
            allowed, summary = streams[kind]
            require(bool(rows) and rows[-1]["kind"] == summary and
                    all(row["kind"] in allowed for row in rows[:-1]), "invalid stream report")
        else:
            require(kind == "mpg_flow" and all(row["kind"] in (
                "vu_flow_candidates", "vu_flow_unresolved_launch") for row in rows), "invalid source kind")
        subject, origin = images[source["image"]], images[source["input"]]
        expected_association = {"ccc_entries": "caller_supplied_unverified",
                                "ee_transfers": "caller_supplied_unverified",
                                "dvp_flow": "caller_supplied_placement",
                                "vutrace": "recorded_trace",
                                "shared_body_candidates": "derived_static_observations"}.get(kind, "embedded_input")
        require(source["association"] == expected_association, "invalid source association")
        if kind not in ("dvp_flow", "mpg_flow", "mpg_launches", "vutrace"):
            require(source["image"] == 0 and source["address_space"] ==
                    ("elf_file_and_raw_dvp_fields" if kind == "dvp_overlays" else "ee_linked_virtual_byte"),
                    "invalid EE source scope")
            expected_input = {"ccc_entries": "ccc_database", "ee_transfers": "ee_transfer_input"}.get(kind, "elf")
            require(origin["kind"] == expected_input and
                    (expected_input != "elf" or source["input"] == 0), "invalid EE source input")
        if kind == "ee_flow":
            require(rows[0]["entry"] == scope["entry"] and rows[0]["gp_seed"] == scope["gp_seed"],
                    "EE flow scope mismatch")
        if kind == "ee_transfers":
            require(scope["declared_elf_sha256"] == images[0]["sha256"] and
                    scope["runtime_image_identity"] == "unverified" and scope["order"] == "input_order",
                    "invalid transfer provenance")
            events = rows[0]["transfers"]
            validate_transfer_events(events, elf_bytes)
            if "static_reports" in rows[0]:
                correlations = correlate_transfers(events, rows[0]["static_reports"])
                require(all(event.get("static_correlation") == correlation
                            for event, correlation in zip(events, correlations)),
                        "transfer correlation mismatch")
            else:
                require(all("static_correlation" not in event for event in events),
                        "missing transfer static reports")
        if kind == "switch_scan":
            require(rows[-1]["complete"] is True and rows[-1]["sites"] == len(rows) - 1,
                    "incomplete switch summary")
        if kind == "dvp_overlays":
            require(rows[-1]["tables"] == sum(row["kind"] == "dvp_overlay_table" for row in rows[:-1]) and
                    rows[-1]["records"] == sum(row["kind"] == "dvp_overlay_record" for row in rows[:-1]),
                    "inconsistent DVP summary")
        if kind == "dvp_flow":
            row = rows[0]
            unit, base, entry = scope["unit"], scope["base"], scope["entry"]
            require(subject["kind"] == "sparse_vu_image" and subject["unit"] == unit and
                    source["input"] == 0 and source["address_space"] == unit + "_micro_byte" and
                    scope["placement"] == "caller_supplied_byte_base" and
                    all(row[key] == scope[key] for key in ("table_section", "record_index", "unit",
                                                           "base", "placement", "file_offset", "size")),
                    "invalid placed DVP scope")
            size, offset = uint32(scope["size"]), uint32(scope["file_offset"])
            require(type(base) is int and type(entry) is int and 0 <= base <= entry < base + size and
                    size > 0 and size % 8 == 0 and base % 8 == 0 and entry % 8 == 0 and
                    base + size <= subject["slot_count"] * 8 and offset + size <= origin["size"] and
                    subject["known_pairs"] == size // 8 and row["flow"]["entry"] == entry and
                    row["flow"]["unit"] == unit, "invalid placed DVP range")
            if elf_bytes is not None:
                slots = [{"pc": base + i * 8, "lower": lower, "upper": upper}
                         for i, (lower, upper) in enumerate(struct.iter_unpack("<II", elf_bytes[offset:offset + size]))]
                require(subject == sparse_identity(unit, slots), "DVP sparse identity mismatch")
                check_vu_words(row["flow"], slots)
        if kind in ("mpg_flow", "mpg_launches", "vutrace"):
            unit = "vu1" if kind == "vutrace" else scope["unit"]
            require(source["image"] == source["input"] and
                    origin["kind"] == ("vutrace_v3" if kind == "vutrace" else "vif_stream") and
                    source["address_space"] == unit + "_micro_byte", "invalid VU input scope")
            refs = scope["image_records"]
            require(isinstance(refs, list) and len(refs) <= 4097, "invalid VU image references")
            for ref in refs:
                require(integer(ref["image"], len(images)) and integer(ref["record"], len(rows)),
                        "invalid VU image reference")
                referenced = images[ref["image"]]
                require(referenced["kind"] == "sparse_vu_image" and referenced["unit"] == unit,
                        "invalid referenced VU image")
                row = rows[ref["record"]]
                if kind == "mpg_launches":
                    require(row["kind"] in ("static_mpg_launch", "static_mpg_image") and
                            row["unit"] == unit and row.get("command_offset") == ref["launch_offset"] and
                            referenced == sparse_identity(unit, row["slots"]), "MPG sparse identity mismatch")
                elif kind == "mpg_flow":
                    require(row["launch_offset"] == ref["launch_offset"], "MPG launch reference mismatch")
                else:
                    require(row["kind"] == "vutrace_code_image" and
                            row["snapshot_index"] == ref["snapshot_index"] and
                            row["image_index"] == ref["code_image_index"], "VUTR image reference mismatch")
                    code = bytes.fromhex(row["code_hex"])
                    require(len(code) == 16384, "invalid VUTR image length")
                    slots = [{"pc": i * 8, "lower": lower, "upper": upper}
                             for i, (lower, upper) in enumerate(struct.iter_unpack("<II", code))]
                    require(referenced == sparse_identity(unit, slots), "VUTR sparse identity mismatch")
            if kind == "mpg_launches":
                require(len(rows) >= 2 and rows[-2]["kind"] == "static_mpg_image" and
                        rows[-1]["entries"] == len(rows) - 2 and
                        [ref["record"] for ref in refs] == list(range(len(rows) - 1)),
                        "invalid MPG summary/reference coverage")
            elif kind == "mpg_flow":
                require([ref["record"] for ref in refs] == list(range(len(rows))), "invalid MPG flow coverage")
                peers = [peer for peer in sources[:sid] if peer["kind"] == "mpg_launches" and
                         peer["input"] == source["input"] and peer["scope"]["unit"] == unit and
                         peer["scope"]["initial_cycle"] == scope["initial_cycle"]]
                require(len(peers) == 1 and peers[0]["scope"]["image_records"][:-1] == refs,
                        "MPG flow has no matching launch evidence")
                for ref, row in zip(refs, rows):
                    launch = peers[0]["records"][ref["record"]]
                    if row["kind"] == "vu_flow_candidates":
                        require(row["entry"] == launch["candidate_pc"] and row["unit"] == unit,
                                "MPG flow entry mismatch")
                        check_vu_words(row, launch["slots"])
                    else:
                        require(launch["candidate_pc"] is None and row["reason"] == "mscnt_requires_tpc",
                                "invalid unresolved MPG launch")
            else:
                require(rows[-1]["entries"] == sum(row["kind"] == "vutrace_snapshot_summary" for row in rows[:-1])
                        and [ref["record"] for ref in refs] ==
                        [i for i, row in enumerate(rows[:-1]) if row["kind"] == "vutrace_code_image"],
                        "invalid VUTR summary/reference coverage")
        if kind == "shared_body_candidates":
            require(scope["ownership"] == "not_inferred", "invalid ownership scope")
            for record in rows[0]["records"]:
                for ref in record["observations"]:
                    require(integer(ref["source"], sid), "invalid shared-body source reference")
                    peer = sources[ref["source"]]
                    require(peer["kind"] == "ee_flow" and peer["image"] == record["image"] and
                            ref["entry"] == peer["scope"]["entry"], "invalid shared-body graph reference")
                    nodes = peer["records"][0]["nodes"]
                    require(integer(ref["node"], len(nodes)) and ref["role"] in ("ordinary", "delay"),
                            "invalid shared-body node reference")
                    node = nodes[ref["node"]]
                    pc, word = (("pc", "word") if ref["role"] == "ordinary" else ("delay_pc", "delay_word"))
                    require(node[pc] == record["pc"] and node[word] == ref["word"],
                            "shared-body observation mismatch")
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf-tool", type=Path, required=True)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--ccc", type=Path)
    parser.add_argument("--calls", action="store_true")
    parser.add_argument("--flow", type=parse_address, action="append", default=[])
    parser.add_argument("--gp", type=parse_address)
    parser.add_argument("--switches", action="store_true")
    parser.add_argument("--dvp", action="store_true")
    parser.add_argument("--dvp-flow", nargs=5, action="append", default=[],
                        metavar=("TABLE", "RECORD", "UNIT", "BASE", "ENTRY"))
    parser.add_argument("--hw-tool", type=Path)
    parser.add_argument("--mpg", type=Path)
    parser.add_argument("--vutrace", type=Path)
    parser.add_argument("--ee-transfers", type=Path)
    parser.add_argument("--correlate-ee-transfers", action="store_true")
    parser.add_argument("--shared-bodies", action="store_true")
    parser.add_argument("--vu-unit", choices=("vu0", "vu1"))
    parser.add_argument("--cycle", nargs=2, type=int)
    args = parser.parse_args()
    try:
        image = read_bounded(args.elf)
        result = collect_elf(args.elf_tool, image,
                             read_bounded(args.ccc) if args.ccc else None,
                             args.calls, args.flow, args.gp, args.switches, args.dvp)
        if args.dvp_flow:
            requests = [(parse_address(t), parse_address(r), u, parse_address(b), parse_address(e))
                        for t, r, u, b, e in args.dvp_flow]
            attach_dvp(result, args.elf_tool, image, requests)
        if args.mpg is not None:
            if args.hw_tool is None or args.vu_unit is None:
                raise ValueError("--mpg requires --hw-tool and --vu-unit")
            attach_mpg(result, args.hw_tool, read_bounded(args.mpg), args.vu_unit, args.cycle)
        elif args.vu_unit is not None or args.cycle is not None:
            raise ValueError("MPG options require --mpg")
        if args.vutrace is not None:
            if args.hw_tool is None:
                raise ValueError("--vutrace requires --hw-tool")
            attach_vutrace(result, args.hw_tool, read_bounded(args.vutrace))
        elif args.hw_tool is not None and args.mpg is None:
            raise ValueError("--hw-tool requires --mpg or --vutrace")
        if args.ee_transfers is not None:
            attach_ee_transfers(result, image, read_bounded(args.ee_transfers),
                                args.elf_tool if args.correlate_ee_transfers else None)
        elif args.correlate_ee_transfers:
            raise ValueError("--correlate-ee-transfers requires --ee-transfers")
        if args.shared_bodies:
            append_shared_body_observations(result)
        validate_bundle(result, image)
        encoded = json.dumps(result, ensure_ascii=True, separators=(",", ":"))
        if len(encoded) > MAX_REPORT:
            raise ValueError("aggregate evidence bundle exceeds limit")
        print(encoded)
    except (OSError, ValueError, KeyError, TypeError, IndexError, AttributeError, RecursionError, subprocess.SubprocessError) as error:
        parser.exit(1, f"error: {error}\n")


if __name__ == "__main__":
    main()
