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


def attach_ee_transfers(bundle, image, raw):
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
                        "target_mapping": None if target is None else linked_word(image, ranges, target)})
    input_id = len(bundle["images"])
    bundle["images"].append(image_identity(raw, "ee_transfer_input"))
    append_source(bundle, "ee_transfers", 0, "ee_linked_virtual_byte",
                  {"declared_elf_sha256": report["elf_sha256"],
                   "runtime_image_identity": "unverified", "order": "input_order"},
                  [{"kind": "ee_transfer_evidence", "interchange_version": 1,
                    "transfers": results}], "caller_supplied_unverified", input_id)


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
            attach_ee_transfers(result, image, read_bounded(args.ee_transfers))
        if args.shared_bodies:
            append_shared_body_observations(result)
        encoded = json.dumps(result, ensure_ascii=True, separators=(",", ":"))
        if len(encoded) > MAX_REPORT:
            raise ValueError("aggregate evidence bundle exceeds limit")
        print(encoded)
    except (OSError, ValueError, KeyError, TypeError, RecursionError, subprocess.SubprocessError) as error:
        parser.exit(1, f"error: {error}\n")


if __name__ == "__main__":
    main()
