"""Check the actual opt-in primary VU inventory interchange."""
import json
import subprocess
import sys


def check(tool):
    command = [tool, "--primary-vu-inventory-json"]
    raw = subprocess.check_output(command)
    assert raw == subprocess.check_output(command)
    record = json.loads(raw)
    assert record["kind"] == "primary_vu_inventory"
    assert record["interchange_version"] == record["interface_version"] == 1
    assert record["source_schema_version"] == 1
    assert record["reference_version"] == "0.1.0"
    assert record["evidence"] == "primary_specification"
    assert record["manual"] == "EE-VU" and record["edition"] == "6.0"
    ccrs = record["ccrs"]
    assert [row["index"] for row in ccrs] == list(range(32))
    assert [row["index"] for row in ccrs if row["metadata"] is None] == [19, 23, 24, 25, 30]
    assert ccrs[0]["metadata"]["constant_zero"]
    assert ccrs[0]["metadata"]["write_mask"] == ccrs[0]["metadata"]["initial_value"] == 0
    assert ccrs[1]["metadata"]["initial_value"] is None
    assert ccrs[28]["metadata"]["write_mask"] == 0xf0f
    assert ccrs[31]["metadata"]["read_mask"] is None
    assert ccrs[31]["metadata"]["write_mask"] == 0xffff
    memories = record["memories"]
    assert [(r["unit"], r["micro"], r["ee_byte_base"], r["size_bytes"], r["element_bytes"])
            for r in memories] == [
        ("vu0", True, 0x11000000, 4096, 8),
        ("vu0", False, 0x11004000, 4096, 16),
        ("vu1", True, 0x11008000, 16384, 8),
        ("vu1", False, 0x1100c000, 16384, 16)]
    lifecycle = {(r["unit"], r["prior"], r["event"]): (r["disposition"], r["next"])
                 for r in record["lifecycle"]}
    assert len(record["lifecycle"]) == len(lifecycle) == 60
    assert lifecycle["vu0", "run", "ee_call"] == ("ee_stall", "run")
    assert lifecycle["vu0", "stop", "macro_issue"] == ("indeterminate", None)
    assert lifecycle["vu1", "run", "cmsar1_write"] == ("ignored", "run")
    assert lifecycle["vu1", "ready", "ee_call"] == ("not_documented", None)
    assert lifecycle["vu1", "stop", "vif_call"] == ("vif_unavailable", "stop")
    assert [(r["operation"], r["t_to_writeback"], r["t_to_ordinary_operand"])
            for r in record["publications"]] == [
        ("fmac", 4, 4), ("integer_calculation", 4, 1), ("integer_load", 4, 4),
        ("div", 7, 7), ("sqrt", 7, 7), ("rsqrt", 13, 13)]
    flags = {r["effect"]: r for r in record["flags"]}
    assert len(record["flags"]) == len(flags) == 9
    assert flags["sqrt"]["status_clear"] == 32
    assert flags["product_sum"]["product_sticky"]
    assert flags["fsset"]["sticky_replace"]
    assert flags["fcset"]["clip_replace"]
    collisions = {(r["upper"], r["lower"]): r["disposition"]
                  for r in record["flag_collisions"]}
    assert len(record["flag_collisions"]) == len(collisions) == 81
    assert collisions["clip", "fcset"] == "lower_clip_replaces"
    assert collisions["fmac", "fsset"] == "unresolved_status"
    assert collisions["div", "fsset"] == "unspecified"
    assert [r["winner"] for r in record["write_priorities"]] == [
        None, "lower", "upper", "upper", "cop2", "cop2", "cop2", "cop2"]
    invalid = subprocess.run([*command, "extra"], capture_output=True, check=False)
    assert invalid.returncode != 0 and not invalid.stdout
    print("Primary VU inventory interchange: OK")


if __name__ == "__main__":
    check(sys.argv[1])
