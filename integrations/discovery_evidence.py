"""Collect scoped discovery observations from immutable input snapshots.

This optional adapter composes native JSON, not human output. Each source
retains its original report; evidence is never merged into ownership.
"""
import argparse
import hashlib
import json
import subprocess
import tempfile
from pathlib import Path

from ccc.function_hints import hints, read_bounded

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


def native_report(tool, snapshot, mode, args, kinds, budget, summary=None):
    report = snapshot.parent / "report.json"
    with report.open("wb") as output:
        subprocess.run([str(tool.resolve(strict=True)), mode, str(snapshot), *map(str, args)],
                       stdout=output, check=True, timeout=120)
    size = report.stat().st_size
    if size > budget[0]:
        raise ValueError("aggregate native report exceeds limit")
    budget[0] -= size
    raw = report.read_bytes()
    records = ([json.loads(line) for line in raw.splitlines()] if summary else [json.loads(raw)])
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
    elif len(records) != 1 or records[0]["kind"] not in kinds:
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
    args = parser.parse_args()
    try:
        result = collect_elf(args.elf_tool, read_bounded(args.elf),
                             read_bounded(args.ccc) if args.ccc else None,
                             args.calls, args.flow, args.gp, args.switches, args.dvp)
        encoded = json.dumps(result, ensure_ascii=True, separators=(",", ":"))
        if len(encoded) > MAX_REPORT:
            raise ValueError("aggregate evidence bundle exceeds limit")
        print(encoded)
    except (OSError, ValueError, KeyError, TypeError, RecursionError, subprocess.SubprocessError) as error:
        parser.exit(1, f"error: {error}\n")


if __name__ == "__main__":
    main()
