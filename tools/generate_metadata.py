"""Generate typed writeback, lane, register and bitfield metadata."""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "include/ee_reference/detail/metadata.inc"
PATHS = ["isa/r5900-writeback.json","isa/mmi-lanes.json","isa/vu-registers.json","isa/coprocessor-registers.json","hardware/mmio-addresses.json","hardware/bitfields.json","hardware/ipu.json","hardware/ee-timers.json","hardware/gs-registers.json", "isa/mmi-hilo.json"]


def load(path):
    data = json.loads((ROOT / "data" / path).read_text(encoding="utf-8"))
    if data["schema_version"] != 1 or data["evidence"] != "source-inspected":
        raise ValueError(path)
    return data


def q(value):
    return json.dumps(value, ensure_ascii=False)


def row(values):
    return "    {" + ", ".join(str(value) for value in values) + "},"


def generate():
    w, l, vu, cop, mmio, hw, ipu, timer, gs, hilo = map(load, PATHS)
    arrays = []

    def add(type_name, name, rows):
        arrays.append(f"inline constexpr {type_name} {name}[] =\n{{\n" +
                      "\n".join(map(row, rows)) + "\n};\n")

    add("s_writeback", "writebacks", [
        [q(x["name"]), q(x["destination"]), x["source_result_bits"], x["write_bits"],
         x["preserve_upper_bits"], q(x["extension"]), str(bool(x.get("conditional"))).lower(),
         q(x.get("notes", ""))] for x in w["records"]
    ])
    lanes, lane_records = [], []
    for x in l["records"]:
        start = len(lanes)
        for src, lane in x.get("destination_sources", []):
            lanes.append([q(src), lane])
        lane_records.append([q(x["name"]), x["lane_bits"], x["lanes"], q(x["operation"]),
                             start, len(lanes) - start, x.get("shift_count_mask", -1),
                             *(q(x.get(k, "")) for k in
                               ("true_result", "false_result", "low_half", "high_half"))])
    add("s_lane_source", "lane_sources", lanes)
    add("s_mmi_lanes", "mmi_lanes", lane_records)
    add("s_register", "registers", [
        ["e_register_bank::cop0", x["index"], q(x["name"] or ""), 0, q(x["classification"])]
        for x in cop["records"]
    ] + [
        ["e_register_bank::vu_control", x["index"], q(x["name"]), x["width"] or 0, q("")]
        for x in vu["records"]
    ])
    add("s_mmio", "mmio", [
        [q(x["name"]), f'{int(x["address"], 16):#010x}u'] for x in mmio["registers"]
    ])
    fields, layouts = [], []
    for source, ls in ((PATHS[3], cop["layouts"]), (PATHS[5], hw["records"]),
                       (PATHS[6], ipu["layouts"]), (PATHS[7], timer["layouts"]),
                       (PATHS[8], gs["layouts"])):
        for x in ls:
            start = len(fields)
            occupied = 0
            for f in x["fields"]:
                lsb, width = f["lsb"], f["width"]
                if not (0 <= lsb and 0 < width <= 64 and lsb + width <= x["width"] <= 128):
                    raise ValueError(f"Invalid field: {source}/{x['name']}/{f['name']}")
                mask = ((1 << width) - 1) << lsb
                if occupied & mask:
                    raise ValueError(f"Overlapping fields: {source}/{x['name']}")
                occupied |= mask
                fields.append([q(f["name"]), lsb, width])
            layouts.append([q(source), q(x["name"]), x["width"], start,
                            len(fields) - start, q(x.get("notes", ""))])
    add("s_register_field", "fields", fields)
    add("s_register_layout", "layouts", layouts)
    def field_list(items, strings=False):
        return "{{" + ", ".join(q(x) if strings else str(x) for x in items) + "}, " + str(len(items)) + "}"

    def optional_bool(record, field):
        return str(record[field]).lower() if field in record else "std::nullopt"

    accumulator_layouts, hilo_records = [], []
    for x in hilo["records"]:
        start = len(accumulator_layouts)
        for item in x.get("layouts", []):
            accumulator_layouts.append([item["sa"], q(item["name"]), q(item["operation"])])
        signedness = ("e_signedness::unspecified" if "signed" not in x else
                      "e_signedness::signed_value" if x["signed"] else "e_signedness::unsigned_value")
        hilo_records.append([
            q(x["name"]), q(x["operation"]), signedness,
            *(field_list(x.get(k, [])) for k in
              ("input_word_lanes", "input_halfword_lanes", "dividend_word_lanes", "divisor_lanes")),
            x.get("divisor_bits", 0), x.get("accumulator_bits", 0), x.get("accumulator_word_bits", 0),
            q(x.get("accumulator_word_extension", "")), x["rd_bits"],
            optional_bool(x, "rd_suppressed_when_zero"),
            field_list([bank for pair in x.get("bank_pairs", []) for bank in pair], True),
            field_list(x.get("bank_order", []), True),
            *(q(x.get(k, "")) for k in ("rd_word_source", "quotient", "remainder", "bank_write", "register")),
            x.get("sa", -1), optional_bool(x, "preserve_high_word"),
            optional_bool(x, "review_required"), x.get("recorded_vectors", 0),
            start, len(accumulator_layouts) - start
        ])
    add("s_accumulator_layout", "accumulator_layouts", accumulator_layouts)
    add("s_hilo", "hilo", hilo_records)
    return "// Generated by tools/generate_metadata.py; do not edit.\n\n" + "\n".join(arrays)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    expected = generate().encode("utf-8")
    if args.check:
        if not OUTPUT.is_file() or OUTPUT.read_bytes() != expected:
            parser.error("stale generated metadata; run tools/generate_metadata.py")
    else:
        OUTPUT.parent.mkdir(parents=True, exist_ok=True)
        OUTPUT.write_bytes(expected)


if __name__ == "__main__":
    main()
