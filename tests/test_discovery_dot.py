"""Exercise DOT generation with actual native reports and directed fixtures."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "integrations"))
from discovery_dot import render_dot


def expect_failure(report, **kwargs):
    try:
        render_dot(report, **kwargs)
    except ValueError:
        return
    raise AssertionError("expected refusal")


def main():
    tool, image = map(Path, sys.argv[1:])
    script = Path(__file__).resolve().parents[1] / "integrations/discovery_dot.py"
    for mode, extra in (
        ("--ee-flow-json", ["0x1000"]), ("--ee-intraprocedural-json", ["0x1000"]),
        ("--entry-relationships-json", []), ("--object-dispatch-json", []),
        ("--vtable-evidence-json", []), ("--vtable-families-json", []),
        ("--pointer-assignments-json", []), ("--indirect-evidence-json", []),
    ):
        raw = subprocess.check_output([str(tool.resolve()), mode, str(image), *extra], timeout=30)
        report = json.loads(raw)
        expected = render_dot(report)
        assert expected.startswith("digraph discovery {\n") and expected.endswith("}\n")
        actual = subprocess.check_output([sys.executable, str(script)], input=raw, timeout=30).decode()
        assert actual.replace("\r\n", "\n") == expected

    def report(kind, **fields):
        return {"kind": kind, "interchange_version": 1, **fields}

    flow_node = {"pc": 0x1000, "word": 0x0c000408, "boundary": "transfer",
                 "delay_pc": 0x1004, "delay_word": 0, "indirect_low_word_candidate": None,
                 "successors": [{"target": 0x1020, "kind": "call_target",
                                 "executes_delay": True, "traversed": False},
                                {"target": 0x1008, "kind": "call_return_candidate",
                                 "executes_delay": True, "traversed": True}]}
    cfg = report("ee_intraprocedural_candidates", entry=0x1000, nodes=[flow_node])
    dot = render_dot(cfg)
    assert "call_target; executes delay; not traversed" in dot
    assert "call_return_candidate; executes delay" in dot
    assert "delay 0x00001004" in dot and dot.count("style=dashed, dir=forward") == 2
    expect_failure(cfg, max_nodes=1)
    expect_failure(cfg, max_edges=1)
    expect_failure(cfg, focus=0x1000)
    expect_failure({**cfg, "interchange_version": True})
    vu = report("vu_flow_candidates", unit="vu1", entry=0,
                nodes=[{"pc": 0, "words": {"upper": 0x2ff, "lower": 0x50000002},
                        "delay_pc": 8, "delay_words": {"upper": 0x2ff, "lower": 0},
                        "boundary": "branch", "direct_target": 24,
                        "conditional_fallthrough": 16, "successors": [24, 16]}])
    assert "vu1" in render_dot(vu) and "associated delay 0x00000008" in render_dot(vu)

    families = report("ee_vtable_families", layouts=[
        {"base": 0x2000, "run_address": 0x2008, "store_indices": [0], "receiver_offsets": [0, 4],
         "methods": [{"offset": 44, "linked_target": 0x1000}]},
        {"base": 0x3000, "run_address": 0x3008, "store_indices": [1], "receiver_offsets": [0, 8],
         "methods": [{"offset": 44, "linked_target": 0x1004}]}],
        relations=[{"first": 0, "second": 1, "shared": 2, "different": 1,
                    "shared_offsets": [8, 12], "different_offsets": [44]}])
    dot = render_dot(families, slot_offset=44, different_only=True)
    assert "+0x2C different" in dot and "dir=none" in dot
    assert "0x00001000" in dot and "0x00001004" in dot
    assert " -> " not in render_dot(families, slot_offset=8, different_only=True)
    assert " -> " in render_dot(families, receiver_offset=0, slot_offset=44, different_only=True)
    assert " -> " not in render_dot(families, receiver_offset=4, slot_offset=44, different_only=True)
    expect_failure(families, receiver_offset=32768)
    expect_failure(cfg, receiver_offset=0)
    expect_failure(families, focus=0x4000)
    expect_failure({**families, "relations": [{**families["relations"][0], "second": -1}]})

    dispatch = report("ee_object_dispatch", sites=[
        {"jump_pc": 0x1008, "root_register": 4, "source_register": 25, "link": False,
         "dependencies": [{"pc": 0x1000, "word": 0x8c990000, "kind": "load32",
                           "base_register": 4, "result_register": 25, "offset": 0},
                          {"pc": 0x1004, "word": 0x8f39002c, "kind": "load32",
                           "base_register": 25, "result_register": 25, "offset": 44}]}])
    dot = render_dot(dispatch, focus=0x1000)
    assert "+0x2C" in dot and "unresolved runtime target" in dot
    assert " -> " not in render_dot(dispatch, focus=0x2000)
    runtime = report("ee_transfer_evidence", transfers=[
        {"index": i, "source_pc": 0x1008, "source_word": 0x03200008, "source_register": 25,
         "source_word_matches_elf": True, "target": None} for i in range(2)])
    dot = render_dot(runtime)
    assert "event 0" in dot and "event 1" in dot
    assert dot.count("reported target; not authenticated") == 2
    correlated = report("ee_transfer_evidence", transfers=[
        {**runtime["transfers"][0], "static_correlation": {"status": "linked_source_matched",
         "object_dispatch": {"table_base": 0x2000, "expected_slot_address": 0x202c,
                             "first_address_matches": True, "second_address_matches": False,
                             "loaded_target_matches": None, "compatible_linked_slot": None},
         "pointer_slot": None}}])
    correlation_dot = render_dot(correlated)
    assert "second_address_matches: False" in correlation_dot
    assert "loaded_target_matches: None" in correlation_dot
    assert "static comparison; not runtime proof" in correlation_dot
    assignment = report("ee_pointer_assignments", slots=[
        {"address": 0x2000, "linked_raw": None, "unknown_values": 1,
         "conflicting_values": True, "jump_pcs": [0x1008],
         "stores": [{"pc": 0x1010, "value": None, "executable_candidate": False},
                    {"pc": 0x1014, "value": {"value": 0x1020}, "executable_candidate": True}]}])
    assignment_dot = render_dot(assignment, focus=0x1008)
    assert "unknown value" in assignment_dot and "conflicting constants: True" in assignment_dot
    assert "mapped code value" in assignment_dot and "runtime unknown" in assignment_dot
    table = report("ee_vtable_evidence",
        stores=[{"table_address": 0x2000, "store_pc": 0x1020,
                 "receiver_offset": 0, "receiver_register": 4}],
        shapes=[{"jump_pcs": [0x1008], "receiver_offset": 0, "table_offset": 44}],
        slots=[{"store_index": 0, "shape_index": 0, "slot_address": 0x202c,
                "linked_target": 0x1040}])
    table_dot = render_dot(table, focus=0x1008)
    assert "offset compatible; not an edge" in table_dot and "linked value; runtime unknown" in table_dot
    expect_failure({**table, "slots": [{**table["slots"][0], "shape_index": -1}]})
    bundle = report("discovery_evidence", sources=[{"records": [cfg]}, {"records": [runtime]}])
    expect_failure(bundle)
    assert render_dot(bundle, source_index=1) == dot
    expect_failure(bundle, source_index=2)
    with tempfile.TemporaryDirectory() as temp:
        output = Path(temp) / "graph.dot"
        bad = subprocess.run([sys.executable, str(script), "--output", str(output)],
                             input=b'{"kind":"unknown","interchange_version":1}', capture_output=True)
        assert bad.returncode != 0 and not output.exists()
        raw = json.dumps(families).encode()
        subprocess.run([sys.executable, str(script), "--output", str(output),
                        "--slot-offset", "0x2c", "--receiver-offset", "0", "--different-only"], input=raw, check=True)
        assert output.read_text(encoding="utf-8") == render_dot(
            families, slot_offset=44, receiver_offset=0, different_only=True)
    print("Discovery DOT export: OK")


if __name__ == "__main__":
    main()
