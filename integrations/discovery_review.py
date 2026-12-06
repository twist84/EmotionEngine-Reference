"""Export archive-independent EE discovery evidence and advisory review flags.

Every native audit record is retained, including withheld and conflicting
observations. No ownership, function legality, or calibrated confidence is
asserted. The address-bearing report is for local consumer use.
"""
import argparse
import collections
import json
import re
import subprocess
from pathlib import Path

from discovery_regression import (MODES, address, candidate_evidence_tier,
                                  candidate_review_sets, digest, incoming_entry_context,
                                  keyed, read_bounded, rows, run_reports)

REVIEW_MODES = tuple(mode for mode in MODES if mode[0] in (
    "calls", "patterns", "mixed_pointers", "audit", "relationships"))


def candidate_report(reports):
    audit = keyed(reports["audit"], "records")
    source_union = {address(row["address"]) for mode in ("calls", "patterns", "mixed_pointers")
                    for row in rows(reports[mode]["hints"])}
    if set(audit) != source_union:
        raise ValueError("audit union disagrees with independent source scans")
    dispositions = collections.Counter(row["disposition"] for row in audit.values())
    for field, disposition in (("retained", "retain_candidate"), ("withheld", "withhold_data_hint"),
                               ("conflicts", "conflicting_evidence")):
        if reports["audit"][field] != dispositions[disposition]:
            raise ValueError("audit disposition count mismatch")
    if sum(reports["audit"][key] for key in ("retained", "withheld", "conflicts")) != len(audit):
        raise ValueError("unknown disposition")
    retained = {pc for pc, row in audit.items() if row["disposition"] == "retain_candidate"}
    walks = keyed(reports["relationships"], "walks", "entry")
    if set(walks) != retained:
        raise ValueError("relationship seeds differ from retained audit")
    incoming = incoming_entry_context(reports["relationships"]["relations"], audit)
    review = candidate_review_sets(reports["mixed_pointers"], audit)
    counts = collections.Counter()
    records = []
    for pc, row in sorted(audit.items()):
        item = {"address": pc, "disposition": row["disposition"],
                "review_flags": [key for key in ("selector", "identifier", "storage", "structured_storage", "scalar")
                                 if pc in review[key]],
                "storage_context": [key for key in ("storage_context", "array_context", "family_context")
                                    if pc in review[key]],
                "incoming_context": [key for key in sorted(incoming) if pc in incoming[key]],
                "sources": {key: row.get(key, 0) for key in ("elf_entries", "symbols", "calls", "frames",
                            "leaves", "tail_stubs", "pointers", "array_slots", "family_memberships")},
                "pointer_flow": row["pointer_flow"]}
        for field in ("program_header", "file_offset"):
            if field in row:
                item[field] = row[field]
        if pc in retained:
            tier = candidate_evidence_tier(row, pc in review["combined"])
            item["tier"] = tier
            counts[tier] += 1
        records.append(item)
    return {"kind": "ee_candidate_review", "interchange_version": 1,
            "address_space": "ee_linked_virtual_byte", "records": records,
            "dispositions": dict(dispositions), "tiers": dict(counts),
            "combined_review": len(review["combined"]), "extended_review": len(review["extended"])}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf-tool", required=True, type=Path)
    parser.add_argument("--elf", required=True, type=Path)
    parser.add_argument("--elf-sha256", required=True)
    parser.add_argument("--reference-revision", required=True)
    args = parser.parse_args()
    try:
        if not re.fullmatch(r"[0-9a-fA-F]{40}", args.reference_revision):
            raise ValueError("reference revision must be a full Git SHA")
        image = read_bounded(args.elf)
        image_hash = digest(image)
        if image_hash != args.elf_sha256.lower():
            raise ValueError("pinned input SHA-256 mismatch")
        tool = args.elf_tool.resolve(strict=True)
        tool_hash = digest(read_bounded(tool))
        reports, _ = run_reports(tool, image, REVIEW_MODES)
        if digest(read_bounded(tool)) != tool_hash:
            raise ValueError("native executable changed during review")
        result = candidate_report(reports)
        result.update({"elf_sha256": image_hash, "elf_size": len(image), "tool_sha256": tool_hash,
                       "reference_revision": args.reference_revision.lower(),
                       "revision_association": "caller_attested"})
        print(json.dumps(result, sort_keys=True, separators=(",", ":")))
    except (OSError, ValueError, KeyError, TypeError, RecursionError, subprocess.SubprocessError) as error:
        parser.exit(1, f"error: {error}\n")


if __name__ == "__main__":
    main()
