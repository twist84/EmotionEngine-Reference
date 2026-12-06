"""Private staged EE discovery comparison. No uploads, no inferred ground truth."""
import argparse
import collections
import hashlib
import json
import re
import subprocess
import tempfile
import time
from pathlib import Path

from ccc.function_hints import read_bounded

MODES = (
    ("calls", "--calls-json", "elf_function_hints", "hints"),
    ("patterns", "--entry-patterns-json", "ee_entry_pattern_hints", "hints"),
    ("mixed_pointers", "--mixed-pointer-entries-json", "ee_mixed_pointer_entry_hints", "hints"),
    ("audit", "--mixed-entry-audit-json", "ee_mixed_entry_audit", "records"),
    ("relationships", "--entry-relationships-json", "ee_entry_relationships", "walks"),
    ("indirect", "--indirect-evidence-json", "ee_indirect_evidence", "loads"),
    ("targets", "--indirect-target-audit-json", "ee_indirect_target_audit", "records"),
)
MAX_RECORDS = 1000000


def digest(data):
    return hashlib.sha256(data).hexdigest()


def address(value):
    if isinstance(value, str) and re.fullmatch(r"0x[0-9a-fA-F]{1,8}", value):
        value = int(value, 16)
    if type(value) is not int or not 0 <= value <= 0xffffffff or value % 4:
        raise ValueError("invalid aligned linked address")
    return value


def rows(value):
    if not isinstance(value, list) or len(value) > MAX_RECORDS:
        raise ValueError("invalid or excessive record list")
    return value


def keyed(report, key, field="address"):
    result = {}
    for row in rows(report[key]):
        pc = address(row[field])
        if pc in result:
            raise ValueError("duplicate unique-address record")
        result[pc] = row
    return result


def archived_entries(raw):
    data = json.loads(raw)
    return {address(item) for item in rows(data["discovered_entries"])}


def overlap(candidates, archived):
    matches = len(candidates & archived)
    return {"candidates": len(candidates), "matches": matches,
            "unmatched": len(candidates - archived), "missing": len(archived - candidates),
            "recovery": matches / len(archived) if archived else None,
            "agreement": matches / len(candidates) if candidates else None}


def run_reports(tool, image, modes=MODES):
    reports, timings = {}, {}
    with tempfile.TemporaryDirectory(prefix="ee-private-regression-") as directory:
        snapshot = Path(directory) / "image.elf"
        snapshot.write_bytes(image)
        for name, mode, kind, field in modes:
            output = Path(directory) / "report.json"
            start = time.perf_counter()
            with output.open("wb") as stream:
                subprocess.run([str(tool), mode, str(snapshot)], stdout=stream,
                               check=True, timeout=180)
            timings[name] = round((time.perf_counter() - start) * 1000, 3)
            report = json.loads(read_bounded(output))
            if report.get("kind") != kind or report.get("interchange_version") != 1:
                raise ValueError(f"unexpected interchange: {name}")
            rows(report[field])
            reports[name] = report
    return reports, timings


def selector_stop_review(row):
    """Narrow review flag; not a code/data verdict or an entry deletion."""
    if (row["disposition"] != "retain_candidate" or not row["pointer_only"] or
            row["pointer_flow"] != "incomplete_flow"):
        return False
    boundary = row["pointer_boundaries"]
    return boundary["unknown_selector"] > 0 and not any(boundary[key] for key in (
        "returns", "unresolved", "recognized_stop", "missing", "missing_delay",
        "complex_delay", "undefined_link"))


def identifier_stop_review(row):
    """Identifier-like bytes plus incomplete pointer-only flow; advisory only."""
    if (row["disposition"] != "retain_candidate" or not row["pointer_only"] or
            row["pointer_flow"] != "incomplete_flow" or not row.get("identifier_bytes")):
        return False
    boundary = row["pointer_boundaries"]
    return not boundary["returns"] and not boundary["unresolved"]


def pointer_storage_context(pointer_report, audit):
    """Join candidate mappings to actual accepted source slots, not target values."""
    family_slots = set()
    work = 0
    for family in rows(pointer_report["families"]):
        count, stride = family["rows"], family["stride_bytes"]
        if type(count) is not int or count < 3 or stride not in range(8, 33, 4):
            raise ValueError("invalid pointer family")
        work += count
        if work > 16000000:
            raise ValueError("pointer family correlation work limit")
        for i in range(count):
            pc = address(family["first_slot"] + i * stride)
            family_slots.add((family["source_section"], family["source_program"], pc,
                              family["first_file_offset"] + i * stride))
    storage, arrays, families = set(), set(), set()
    for hint in rows(pointer_report["hints"]):
        pc = address(hint["source_address"])
        candidate = audit.get(pc)
        if (candidate is None or candidate.get("program_header") != hint["source_program"] or
                candidate.get("file_offset") != hint["source_file_offset"]):
            continue
        storage.add(pc)
        if "run_address" in hint:
            arrays.add(pc)
        key = (hint["source_section"], hint["source_program"], pc, hint["source_file_offset"])
        if key in family_slots:
            families.add(pc)
    return storage, arrays, families


def pointer_storage_review(row):
    if (row["disposition"] != "retain_candidate" or not row["pointer_only"] or
            row["pointer_flow"] != "incomplete_flow"):
        return False
    boundary = row["pointer_boundaries"]
    return not boundary["returns"] and not boundary["unresolved"]


def scalar_stop_review(row):
    return row.get("small_scalar_words") == 8 and pointer_storage_review(row)


def incoming_entry_context(relations, audit):
    """Observed roles from independently seeded, retained entry walks."""
    roles = {"ordinary_entry": set(), "delay_entry": set()}
    for relation in rows(relations):
        source, target = address(relation["from"]), address(relation["to"])
        kind = relation["kind"]
        if source not in audit or target not in audit or kind not in roles or source == target:
            raise ValueError("invalid entry relationship")
        row = audit[source]
        if row["disposition"] == "retain_candidate" and not row["pointer_only"]:
            roles[kind].add(target)
    return roles


def candidate_evidence_tier(row, reviewed):
    """Disjoint evidence categories, not calibrated confidence or code verdicts."""
    if row["disposition"] != "retain_candidate":
        raise ValueError("tier requires retained candidate")
    if row["elf_entries"] or row["symbols"] or row["calls"]:
        return "elf_or_direct_call"
    if row["frames"] or row["leaves"] or row.get("tail_stubs", 0):
        return "entry_pattern"
    if row["pointer_only"]:
        flow = row["pointer_flow"]
        if flow == "return_candidate":
            return "pointer_return"
        if flow == "unresolved_transfer":
            return "pointer_unresolved"
        if flow in ("node_limit", "no_return"):
            return "pointer_bounded"
        if flow == "incomplete_flow":
            return "pointer_review" if reviewed else "pointer_incomplete_other"
    return "other_retained"


def candidate_review_sets(pointer_report, audit):
    """Archive-independent observations shared by review and regression."""
    storage, arrays, families = pointer_storage_context(pointer_report, audit)
    selector = {pc for pc, row in audit.items() if selector_stop_review(row)}
    identifier = {pc for pc, row in audit.items() if identifier_stop_review(row)}
    storage_stop = {pc for pc in storage if pointer_storage_review(audit[pc])}
    scalar = {pc for pc, row in audit.items() if scalar_stop_review(row)}
    combined = selector | identifier | storage_stop
    return {"selector": selector, "identifier": identifier, "storage": storage_stop,
            "structured_storage": storage_stop & (arrays | families), "scalar": scalar,
            "combined": combined, "extended": combined | scalar,
            "storage_context": storage, "array_context": arrays, "family_context": families}


def summarise(reports, archived, include_addresses=False):
    def hints(name):
        return {address(row["address"]) for row in rows(reports[name]["hints"])}

    calls = hints("calls")
    patterns = calls | hints("patterns")
    mixed = patterns | hints("mixed_pointers")
    audit = keyed(reports["audit"], "records")
    if set(audit) != mixed:
        raise ValueError("audit union disagrees with independent source scans")
    groups = collections.defaultdict(set)
    flow = collections.defaultdict(set)
    boundaries = collections.defaultdict(set)
    for pc, row in audit.items():
        disposition = row["disposition"]
        if disposition not in ("retain_candidate", "withhold_data_hint", "conflicting_evidence"):
            raise ValueError("unknown disposition")
        groups[disposition].add(pc)
        if row["pointer_only"]:
            flow[row["pointer_flow"]].add(pc)
            for reason, count in row["pointer_boundaries"].items():
                if reason.startswith("first_"):
                    continue
                if type(count) is not int or count < 0:
                    raise ValueError("invalid boundary count")
                if count:
                    boundaries[reason].add(pc)
    retained = groups["retain_candidate"]
    review = candidate_review_sets(reports["mixed_pointers"], audit)
    selector_review, identifier_review = review["selector"], review["identifier"]
    combined_review = selector_review | identifier_review
    storage, arrays, families = (review[key] for key in ("storage_context", "array_context", "family_context"))
    storage_review, structured_review = review["storage"], review["structured_storage"]
    all_review, scalar_review, extended_review = review["combined"], review["scalar"], review["extended"]
    tiers = collections.defaultdict(set)
    for pc in retained:
        tiers[candidate_evidence_tier(audit[pc], pc in all_review)].add(pc)
    unreviewed_incomplete = tiers.get("pointer_incomplete_other", set())
    withheld = groups["withhold_data_hint"]
    conflicts = groups["conflicting_evidence"]
    for field, group in (("retained", retained), ("withheld", withheld), ("conflicts", conflicts)):
        if reports["audit"][field] != len(group):
            raise ValueError("audit disposition count mismatch")
    rel = reports["relationships"]
    walks = keyed(rel, "walks", "entry")
    if set(walks) != retained:
        raise ValueError("relationship seeds differ from retained audit")
    incoming = incoming_entry_context(rel["relations"], audit)
    targets = keyed(reports["targets"], "records")
    indirect = reports["indirect"]
    result = {
        "archived_entries": len(archived),
        "stages": {name: overlap(group, archived) for name, group in
                   (("direct", calls), ("frame_leaf", patterns), ("mixed", mixed),
                    ("retained", retained), ("withheld", withheld), ("conflicts", conflicts))},
        "incremental_archived_matches": {
            "frame_leaf": len((patterns - calls) & archived),
            "mixed": len((mixed - patterns) & archived),
        },
        "review_profiles": {
            "selector_stop_only": {
                "review": overlap(selector_review, archived),
                "remaining": overlap(retained - selector_review, archived),
            },
            "identifier_stop": {
                "review": overlap(identifier_review, archived),
                "remaining": overlap(retained - identifier_review, archived),
            },
            "selector_or_identifier_stop": {
                "review": overlap(combined_review, archived),
                "remaining": overlap(retained - combined_review, archived),
            },
            "pointer_storage_stop": {
                "review": overlap(storage_review, archived),
                "remaining": overlap(retained - storage_review, archived),
            },
            "structured_pointer_storage_stop": {
                "review": overlap(structured_review, archived),
                "remaining": overlap(retained - structured_review, archived),
            },
            "combined_stop_review": {
                "review": overlap(all_review, archived),
                "remaining": overlap(retained - all_review, archived),
            },
        },
        "extended_review_profiles": {
            "scalar_stop": {"review": overlap(scalar_review, archived),
                            "remaining": overlap(retained - scalar_review, archived)},
            "combined_with_scalar": {"review": overlap(extended_review, archived),
                                     "remaining": overlap(retained - extended_review, archived)},
        },
        "pointer_storage_context": {
            "any_slot": overlap(storage & retained, archived),
            "array_slot": overlap(arrays & retained, archived),
            "family_slot": overlap(families & retained, archived),
        },
        "independent_entry_context": {key: overlap(group & retained, archived)
                                      for key, group in sorted(incoming.items())},
        "candidate_evidence_tiers": {key: overlap(group, archived) for key, group in sorted(tiers.items())},
        "unreviewed_incomplete_boundaries": {key: overlap(group & unreviewed_incomplete, archived)
                                            for key, group in sorted(boundaries.items())},
        "pointer_only_flow": {key: overlap(group, archived) for key, group in sorted(flow.items())},
        "pointer_boundary_candidates": {key: overlap(group, archived) for key, group in sorted(boundaries.items())},
        "relationships": {key: rel[key] for key in ("ordinary_pcs", "delay_pcs", "combined_pcs",
            "shared_ordinary_pcs", "shared_delay_pcs", "node_limited")},
        "relation_counts": dict(collections.Counter(row["kind"] for row in rows(rel["relations"]))),
        "thunk_candidates": sum("thunk_transfer" in row for row in walks.values()),
        "indirect": {"static_loads": len(rows(indirect["loads"])),
                     "switch_tables": len(rows(indirect["switches"])),
                     "switch_encodings": dict(collections.Counter(row["encoding"] for row in indirect["switches"])),
                     "mapped_slots": reports["targets"]["mapped_slots"],
                     "invalid_slots": reports["targets"]["invalid_slots"],
                     "targets": overlap(set(targets), archived),
                     "additional_targets": len(set(targets) - mixed),
                     "array_corroborated_targets": sum(row["array_slots"] > 0 for row in targets.values())},
    }
    if include_addresses:
        # No raw instruction words or ELF bytes in this optional local report.
        result["private_residuals"] = {
            "missing_archived": sorted(archived - retained),
            "selector_stop_review": sorted(selector_review),
            "identifier_stop_review": sorted(identifier_review),
            "pointer_storage_stop_review": sorted(storage_review),
            "combined_stop_review": sorted(all_review),
            "scalar_stop_review": sorted(scalar_review),
            "combined_with_scalar_review": sorted(extended_review),
            "unmatched_retained": sorted(retained - archived),
            "withheld_archived": sorted(withheld & archived),
            "conflicting_archived": sorted(conflicts & archived),
            "incomplete_archived": sorted(flow["incomplete_flow"] & archived),
            "additional_indirect_targets": sorted(set(targets) - mixed),
        }
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf-tool", type=Path, required=True)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--archive", type=Path, required=True)
    parser.add_argument("--elf-sha256", required=True)
    parser.add_argument("--archive-sha256", required=True)
    parser.add_argument("--reference-revision", required=True,
                        help="caller-attested full source commit of the local executable")
    parser.add_argument("--include-addresses", action="store_true")
    args = parser.parse_args()
    try:
        if not re.fullmatch(r"[0-9a-fA-F]{40}", args.reference_revision):
            raise ValueError("reference revision must be a full Git SHA")
        image, raw = read_bounded(args.elf), read_bounded(args.archive)
        image_hash, archive_hash = digest(image), digest(raw)
        if image_hash != args.elf_sha256.lower() or archive_hash != args.archive_sha256.lower():
            raise ValueError("pinned input SHA-256 mismatch")
        tool = args.elf_tool.resolve(strict=True)
        tool_hash = digest(read_bounded(tool))
        archived = archived_entries(raw)
        reports, timings = run_reports(tool, image)
        if digest(read_bounded(tool)) != tool_hash:
            raise ValueError("native executable changed during regression")
        result = summarise(reports, archived, args.include_addresses)
        result.update({"kind": "ee_private_discovery_regression", "interchange_version": 1,
                       "reference_revision": args.reference_revision.lower(),
                       "revision_association": "caller_attested",
                       "elf_sha256": image_hash, "elf_size": len(image),
                       "archive_sha256": archive_hash, "tool_sha256": tool_hash,
                       "wall_ms_including_process_io": timings})
        print(json.dumps(result, sort_keys=True, separators=(",", ":")))
    except (OSError, ValueError, KeyError, TypeError, RecursionError, subprocess.SubprocessError) as error:
        parser.exit(1, f"error: {error}\n")


if __name__ == "__main__":
    main()
