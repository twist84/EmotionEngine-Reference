"""Exercise Stage 7 with the real native CLI and a synthetic archived inventory."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def test_review_policy():
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "integrations"))
    from discovery_regression import selector_stop_review, identifier_stop_review, scalar_stop_review
    boundary = {key: 0 for key in ("returns", "unresolved", "recognized_stop",
        "missing", "missing_delay", "complex_delay", "undefined_link")}
    boundary["unknown_selector"] = 1
    row = {"disposition": "retain_candidate", "pointer_only": True,
           "pointer_flow": "incomplete_flow", "pointer_boundaries": boundary}
    assert selector_stop_review(row)
    for key in boundary:
        if key == "unknown_selector":
            continue
        boundary[key] = 1
        assert not selector_stop_review(row)
        boundary[key] = 0
    assert not selector_stop_review({**row, "pointer_only": False})
    assert not selector_stop_review({**row, "pointer_flow": "node_limit"})
    assert not selector_stop_review({**row, "disposition": "withhold_data_hint"})
    boundary["unknown_selector"] = 0
    assert not selector_stop_review(row)
    assert not identifier_stop_review(row)
    row["identifier_bytes"] = 12
    boundary["recognized_stop"] = 1
    assert identifier_stop_review(row)
    for key in ("returns", "unresolved"):
        boundary[key] = 1
        assert not identifier_stop_review(row)
        boundary[key] = 0
    assert not identifier_stop_review({**row, "pointer_only": False})
    assert not identifier_stop_review({**row, "pointer_flow": "node_limit"})
    assert not identifier_stop_review({**row, "disposition": "withhold_data_hint"})
    assert not scalar_stop_review(row)
    assert scalar_stop_review({**row, "small_scalar_words": 8})
    assert not scalar_stop_review({**row, "small_scalar_words": 4})
    assert not scalar_stop_review({**row, "small_scalar_words": 8, "pointer_only": False})


def test_storage_context():
    from discovery_regression import pointer_storage_context, pointer_storage_review, incoming_entry_context
    boundary = {"returns": 0, "unresolved": 0}
    candidate = {"program_header": 0, "file_offset": 0x100, "disposition": "retain_candidate",
                 "pointer_only": True, "pointer_flow": "incomplete_flow", "pointer_boundaries": boundary}
    audit = {0x1000: candidate, 0x1008: {**candidate, "file_offset": 0x108},
             0x1010: {**candidate, "file_offset": 0x110},
             0x2000: {**candidate, "pointer_only": False}}
    report = {"hints": [{"source_address": pc, "source_program": 0, "source_section": 2,
                         "source_file_offset": offset, "address": 0x2000}
                        for pc, offset in ((0x1000, 0x100), (0x1008, 0x108), (0x1010, 0x114))],
              "families": [{"source_section": 2, "source_program": 0, "first_slot": 0x1000,
                            "first_file_offset": 0x100, "stride_bytes": 8, "rows": 3}]}
    report["hints"][0]["run_address"] = 0x1000
    assert pointer_storage_context(report, audit) == ({0x1000, 0x1008}, {0x1000}, {0x1000, 0x1008})
    assert pointer_storage_review(candidate)
    boundary["returns"] = 1
    assert not pointer_storage_review(candidate)
    boundary["returns"] = 0
    assert not pointer_storage_review({**candidate, "pointer_only": False})
    assert not pointer_storage_review({**candidate, "pointer_flow": "node_limit"})
    assert incoming_entry_context([
        {"from": 0x2000, "to": 0x1000, "kind": "ordinary_entry"},
        {"from": 0x1008, "to": 0x1000, "kind": "delay_entry"}], audit) == {
            "ordinary_entry": {0x1000}, "delay_entry": set()}


def test_evidence_tiers():
    from discovery_regression import candidate_evidence_tier
    row = {"disposition": "retain_candidate", "elf_entries": 0, "symbols": 0, "calls": 0,
           "frames": 0, "leaves": 0, "tail_stubs": 0, "pointer_only": True,
           "pointer_flow": "incomplete_flow"}
    assert candidate_evidence_tier(row, True) == "pointer_review"
    assert candidate_evidence_tier(row, False) == "pointer_incomplete_other"
    for flow, tier in (("return_candidate", "pointer_return"), ("unresolved_transfer", "pointer_unresolved"),
                       ("node_limit", "pointer_bounded"), ("no_return", "pointer_bounded")):
        assert candidate_evidence_tier({**row, "pointer_flow": flow}, False) == tier
    assert candidate_evidence_tier({**row, "calls": 1}, True) == "elf_or_direct_call"
    assert candidate_evidence_tier({**row, "tail_stubs": 1}, True) == "entry_pattern"


def main():
    test_review_policy()
    test_evidence_tiers()
    test_storage_context()
    tool, image = (Path(value).resolve() for value in sys.argv[1:])
    script = Path(__file__).resolve().parents[1] / "integrations/discovery_regression.py"
    with tempfile.TemporaryDirectory() as directory:
        archive = Path(directory) / "archive.json"
        archive.write_text(json.dumps({"discovered_entries": ["0x1000", "0x1008", "0x2000", "0x1008"]}),
                           encoding="utf-8")
        args = [sys.executable, str(script), "--elf-tool", str(tool), "--elf", str(image),
                "--archive", str(archive), "--elf-sha256", hashlib.sha256(image.read_bytes()).hexdigest(),
                "--archive-sha256", hashlib.sha256(archive.read_bytes()).hexdigest(),
                "--reference-revision", "1" * 40]
        report = json.loads(subprocess.check_output(args, timeout=120))
        assert report["kind"] == "ee_private_discovery_regression"
        assert report["archived_entries"] == 3 and report["revision_association"] == "caller_attested"
        assert report["stages"]["direct"]["matches"] == 2
        assert report["stages"]["retained"]["matches"] == 2
        assert report["stages"]["retained"]["missing"] == 1
        assert "private_residuals" not in report
        for profile in ("selector_stop_only", "identifier_stop", "selector_or_identifier_stop"):
            assert report["review_profiles"][profile]["review"]["candidates"] == 0
            assert report["review_profiles"][profile]["remaining"] == report["stages"]["retained"]
        assert len(report["wall_ms_including_process_io"]) == 7
        tiers = report["candidate_evidence_tiers"]
        assert sum(x["candidates"] for x in tiers.values()) == report["stages"]["retained"]["candidates"]
        assert sum(x["matches"] for x in tiers.values()) == report["stages"]["retained"]["matches"]
        private = json.loads(subprocess.check_output(args + ["--include-addresses"], timeout=120))
        assert private["private_residuals"]["missing_archived"] == [0x2000]
        assert private["private_residuals"]["selector_stop_review"] == []
        assert private["private_residuals"]["identifier_stop_review"] == []
        assert private["private_residuals"]["pointer_storage_stop_review"] == []
        assert private["private_residuals"]["combined_stop_review"] == []
        assert private["private_residuals"]["combined_with_scalar_review"] == []
        review_script = script.with_name("discovery_review.py")
        review_args = [sys.executable, str(review_script), "--elf-tool", str(tool), "--elf", str(image),
                       "--elf-sha256", hashlib.sha256(image.read_bytes()).hexdigest(),
                       "--reference-revision", "1" * 40]
        review = json.loads(subprocess.check_output(review_args, timeout=120))
        assert review["kind"] == "ee_candidate_review" and "archive_sha256" not in review
        assert review["tiers"] == {key: value["candidates"] for key, value in tiers.items()}
        assert review["dispositions"]["retain_candidate"] == report["stages"]["retained"]["candidates"]
        assert len(review["records"]) == report["stages"]["mixed"]["candidates"]
        assert review["extended_review"] == report["extended_review_profiles"]["combined_with_scalar"]["review"]["candidates"]
        assert all("first_word" not in item for item in review["records"])
        bad_review = subprocess.run(review_args[:-3] + ["0" * 64, "--reference-revision", "1" * 40],
                                    capture_output=True, timeout=30)
        assert bad_review.returncode != 0 and not bad_review.stdout and b"SHA-256 mismatch" in bad_review.stderr
        archive.write_text("{}", encoding="utf-8")
        failed = subprocess.run(args, capture_output=True, timeout=30)
        assert failed.returncode != 0 and not failed.stdout and b"SHA-256 mismatch" in failed.stderr
    print("Private discovery regression: OK")


if __name__ == "__main__":
    main()
