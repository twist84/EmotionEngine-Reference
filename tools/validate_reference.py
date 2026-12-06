"""Validate structure of the provisional reference observations, not hardware accuracy."""
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "data"


def read(relative):
    with (ROOT / relative).open(encoding="utf-8") as stream:
        data = json.load(stream)
    assert data["schema_version"] == 1, relative
    assert data["evidence"] == "source-inspected", relative
    return data


def unique(items):
    return len(items) == len(set(items))


def validate():
    for path in ("isa/r5900-selectors.json", "isa/vu-selectors.json"):
        records = read(path)["records"]
        assert unique([table["id"] for table in records]), path
        for table in records:
            slots = table["slots"]
            assert len(slots) in (32, 64, 128), table["id"]
            assert [slot["selector"] for slot in slots] == list(range(len(slots)))
            assert all(slot["name"] is None or isinstance(slot["name"], str) for slot in slots)
    regs = read("hardware/mmio-addresses.json")["registers"]
    assert unique([reg["name"] for reg in regs])
    assert all(0 <= int(reg["address"], 16) <= 0xffffffff for reg in regs)
    vif = read("hardware/vif-commands.json")["commands"]
    assert unique([cmd["name"] for cmd in vif])
    assert unique([cmd["command"] for cmd in vif])
    assert all(0 <= cmd["command"] < 0x80 for cmd in vif)
    cop2 = read("isa/cop2-macro.json")["records"]
    assert len(cop2) == 120
    assert unique([(entry["family"], entry["selector"]) for entry in cop2])
    masks = [(int(entry["mask"], 16), int(entry["value"], 16)) for entry in cop2]
    for i, (mask, value) in enumerate(masks):
        assert 0 <= mask <= 0xffffffff and 0 <= value <= 0xffffffff
        assert value & mask == value
        for other_mask, other_value in masks[i + 1:]:
            assert (value ^ other_value) & (mask & other_mask), (i, value, other_value)
    elf = read("formats/elf-values.json")["records"]
    assert unique([(entry["field"], entry["value"]) for entry in elf])
    assert all(0 <= int(entry["value"], 16) <= 0xffffffff for entry in elf)
    layouts = read("hardware/bitfields.json")["records"]
    assert unique([layout["name"] for layout in layouts])
    for layout in layouts:
        used = 0
        for field in layout["fields"]:
            lsb, width = field["lsb"], field["width"]
            assert lsb >= 0 and width > 0 and lsb + width <= layout["width"]
            mask = ((1 << width) - 1) << lsb
            assert not used & mask, layout["name"]
            used |= mask
    structures = read("formats/elf-layouts.json")["records"]
    assert unique([structure["name"] for structure in structures])
    for structure in structures:
        end = 0
        for field in structure["fields"]:
            assert field["offset"] == end and field["size"] > 0
            end += field["size"]
        assert end == structure["fixed_size"]
        if "tail" in structure:
            assert structure["tail"]["offset"] == end
    operands = read("isa/cop2-operands.json")["records"]
    assert len(operands) == len(cop2)
    assert {(x["family"], x["selector"], x["name"]) for x in operands} == {
        (x["family"], x["selector"], x["name"]) for x in cop2
    }
    by_name = {entry["name"]: entry for entry in operands}
    assert unique([entry["name"] for entry in operands])
    assert by_name["vmax"]["operands"][2].get("component") is None
    assert by_name["vmaxx"]["operands"][2]["component"] == "x"
    assert by_name["vmini"]["operands"][2]["kind"] == "vf"
    assert by_name["vminii"]["operands"][2]["name"] == "i"
    assert by_name["viaddi"]["operands"][2]["kind"] == "signed_immediate"
    assert by_name["viaddi"]["operands"][2]["width"] == 5
    assert by_name["vcallms"]["operands"][0]["width"] == 15
    regs = read("isa/vu-registers.json")["records"]
    assert unique([reg["index"] for reg in regs])
    assert all(0 <= reg["index"] < 32 for reg in regs)
    for path, selectors, excluded in (
        ("isa/r5900-leaves.json", "isa/r5900-selectors.json",
         {"special", "regimm", "mmi", "cop0", "cop1", "cop2", "mmi0", "mmi1",
          "mmi2", "mmi3", "cop0_bc0", "cop0_c0", "cop1_bc1", "cop1_s",
          "cop1_w", "cop2_bc2", "cop2_special", "cop2_special2"}),
        ("isa/vu-micro-leaves.json", "isa/vu-selectors.json", set()),
    ):
        records = read(path)["records"]
        tables = read(selectors)["records"]
        expected = {
            (t["id"], s["selector"], s["name"])
            for t in tables for s in t["slots"]
            if s["name"] is not None and s["name"] not in excluded
            and not t["id"].startswith("cop2_special")
            and not s["name"].startswith(("_upper_fd_", "lowerop"))
        }
        assert {(x["table"], x["selector"], x["name"]) for x in records} == expected
        assert len(records) == len(expected)
        masks = [(x.get("word"), int(x["mask"], 16), int(x["value"], 16))
                 for x in records]
        for i, (word, mask, value) in enumerate(masks):
            assert value & mask == value
            for other_word, other_mask, other_value in masks[i + 1:]:
                if word == other_word:
                    assert (value ^ other_value) & (mask & other_mask), (path, i)
    constraints = read("isa/r5900-support-constraints.json")
    leaves = read("isa/r5900-leaves.json")["records"]
    names = {entry["name"] for entry in leaves}
    for rule in constraints["records"]:
        assert rule["name"] in names
        if "required_zero_mask" in rule:
            mask = 0
            for name in rule["zero_fields"]:
                lsb, width = constraints["fields"][name]
                mask |= ((1 << width) - 1) << lsb
            assert mask == int(rule["required_zero_mask"], 16)
            leaf = next(entry for entry in leaves if entry["name"] == rule["name"])
            assert not mask & int(leaf["value"], 16)
    cop = read("isa/coprocessor-registers.json")
    assert [reg["index"] for reg in cop["records"]] == list(range(32))
    for layout in cop["layouts"]:
        used = 0
        for field in layout["fields"]:
            lsb, width = field["lsb"], field["width"]
            assert lsb >= 0 and width > 0 and lsb + width <= layout["width"]
            mask = ((1 << width) - 1) << lsb
            assert not used & mask, layout["name"]
            used |= mask
    perf = read("isa/cop0-performance-events.json")["records"]
    assert [(x["counter"], x["selector"]) for x in perf] == [
        (counter, selector) for counter in range(2) for selector in range(32)
    ]
    assert all(x["event"] == "no_event" for x in perf if x["selector"] == 16)
    assert all(x["event"] == "reserved" for x in perf if x["selector"] > 16)
    exceptions = read("isa/cop0-exceptions.json")
    assert [x["code"] for x in exceptions["records"]] == list(range(14))
    for vector in exceptions["vectors"].values():
        assert all(int(address, 16) % 4 == 0 for address in vector.values())
    writeback = read("isa/r5900-writeback.json")["records"]
    assert unique([x["name"] for x in writeback])
    for entry in writeback:
        assert entry["name"] in names
        assert entry["write_bits"] in (64, 128)
        assert entry["write_bits"] + entry["preserve_upper_bits"] == 128
        assert 0 < entry["source_result_bits"] <= entry["write_bits"]
    packed = read("isa/mmi-lanes.json")["records"]
    assert unique([x["name"] for x in packed])
    for entry in packed:
        assert entry["name"] in names
        assert entry["lane_bits"] * entry["lanes"] == 128
        if "destination_sources" in entry:
            assert len(entry["destination_sources"]) == entry["lanes"]
            assert all(src in ("rs", "rt") and 0 <= lane < entry["lanes"]
                       for src, lane in entry["destination_sources"])
    timing = read("isa/r5900-timing-candidates.json")["records"]
    assert unique([x["category"] for x in timing])
    assert all(x["latency_cycles"] >= x["initiation_interval_cycles"] > 0
               for x in timing)
    dep = read("isa/vu-dependency-observations.json")["records"]
    assert unique([x["id"] for x in dep])
    hilo = read("isa/mmi-hilo.json")
    assert unique([x["name"] for x in hilo["records"]])
    assert all(x["name"] in names for x in hilo["records"])
    assert hilo["bank_order"] == ["lo0", "hi0", "lo1", "hi1"]
    assert sum(x.get("recorded_vectors", 0) for x in hilo["records"]) == 320
    relocations = read("formats/mips-relocations.json")["records"]
    assert unique([x["id"] for x in relocations])
    assert unique([x["name"] for x in relocations])
    assert {x["id"] for x in relocations if x["irx_loader_supported"]} == {0, 2, 4, 5, 6}
    unpack = read("hardware/vif-unpack.json")["records"]
    assert [x["selector"] for x in unpack] == list(range(16))
    assert sum(x["defined_in_peer"] for x in unpack) == 13
    for entry in unpack:
        assert entry["selector"] == entry["vn"] * 4 + entry["vl"]
        assert (entry["source_bytes"] > 0) == entry["defined_in_peer"]
    dma = read("hardware/dma-chain.json")
    assert [x["id"] for x in dma["records"]] == list(range(8))
    assert [x["id"] for x in dma["channels"]] == list(range(10))
    gif = read("hardware/gif-packets.json")["records"]
    assert [x["flg"] for x in gif] == list(range(4))
    mmio = read("hardware/mmio-access-observations.json")["records"]
    assert unique([x["name"] for x in mmio])
    assert unique([x["address"] for x in mmio])
    for entry in mmio:
        assert int(entry["address"], 16) % entry["width_bytes"] == 0
        if "fields" in entry:
            used = 0
            for field in entry["fields"]:
                mask = int(field["mask"], 16)
                assert not used & mask
                used |= mask
    ipu = read("hardware/ipu.json")
    assert [x["selector"] for x in ipu["records"]] == list(range(10))
    assert sum(x["pinned_runtime_handler"] for x in ipu["records"]) == 9
    sif = read("hardware/sif.json")
    assert unique([x["ee_address"] for x in sif["records"]])
    assert unique([x["iop_address"] for x in sif["records"]])
    assert unique([x["id"] for x in sif["commands"]])
    assert sif["command_header"]["size_bytes"] == 16
    timers = read("hardware/ee-timers.json")
    assert [x["index"] for x in timers["records"]] == list(range(4))
    assert [x["intc_cause"] for x in timers["records"]] == list(range(9, 13))
    gs = read("hardware/gs-registers.json")
    assert unique([x["name"] for x in gs["records"]])
    assert unique([x["address"] for x in gs["privileged"]])
    assert unique([x["id"] for x in gs["pixel_storage_modes"]])
    for dataset in (ipu, timers, gs):
        assert unique([x["name"] for x in dataset["layouts"]])
        for layout in dataset["layouts"]:
            used = 0
            for field in layout["fields"]:
                lsb, width = field["lsb"], field["width"]
                assert lsb >= 0 and width > 0 and lsb + width <= layout["width"]
                mask = ((1 << width) - 1) << lsb
                assert not used & mask, layout["name"]
                used |= mask
    corpus = read("validation/ps2autotests-index.json")
    assert corpus["revision"] == "97469ffbed8631277b94e28d01dabd702aa97ef3"
    tests = corpus["records"]
    assert len(tests) == 78
    assert unique([x["id"] for x in tests])
    assert [x["id"] for x in tests] == sorted(x["id"] for x in tests)
    for entry in tests:
        identifier = entry["id"]
        assert entry["group"] == identifier.rsplit("/", 1)[0]
        assert all(part and part not in (".", "..") for part in identifier.split("/"))
        iop = identifier.startswith(("cpu/iop/", "kernel/iop/"))
        assert entry["target"] == ("iop" if iop else "ee")
        for field, extension in (("source", ".c" if iop else ".cpp"),
                                 ("expected", ".expected"),
                                 ("executable", ".irx" if iop else ".elf")):
            record = entry[field]
            assert record["path"] == "tests/" + identifier + extension
            sha = record["git_blob_sha1"]
            assert len(sha) == 40 and all(c in "0123456789abcdef" for c in sha)
    coverage = read("validation/ps2autotests-coverage.json")
    assert coverage["revision"] == corpus["revision"]
    assert [x["id"] for x in coverage["records"]] == [x["id"] for x in tests]
    dispositions = {"source_scope_reviewed": 0, "historical_subset_checked": 0,
                    "deferred_non_architectural": 0}
    for record, entry in zip(coverage["records"], tests):
        assert record["source_blob_sha1"] == entry["source"]["git_blob_sha1"]
        assert record["scope"] and record["limit"]
        dispositions[record["disposition"]] += 1
    assert dispositions == {"source_scope_reviewed": 34, "historical_subset_checked": 13,
                            "deferred_non_architectural": 31}
    # Stable historical issue identities must survive later ledger edits.
    ledger = (ROOT.parent / "docs/discrepancies.md").read_text(encoding="utf-8")
    assert ledger.startswith("# Discrepancy and open-question ledger\n")
    definitions = re.findall(r"^(?:\| |\- \*\*)(EE-\d{3})(?: \||:)", ledger, re.M)
    assert unique(definitions), "duplicate discrepancy identity"
    assert {f"EE-{n:03d}" for n in range(1, 30)} <= set(definitions), "lost discrepancy identity"
    from verify_historical import self_test
    self_test()
    print("Reference observation structure: OK")


if __name__ == "__main__":
    validate()
