"""Public PS2DEV GCC 3.2.3 frontend and separate pinned GAS object observations."""
import argparse
import json
from pathlib import Path

from probe_llvm_r5900 import digest, inspect, run
from probe_gcc_r5900 import (FUNCTIONS, LOOP_C, SMALL_DATA, SPILLS, SWITCH,
                             compiler_loop, native_rows, object_observations, self_test)

PATCH_PIN = "33030016e8d4d4f95ec62b0e088361c3cbe9aca3"
SOURCE_SHA = "9229434cfdfb79d3183149ac09e1093be642d4be377cc491e75c23b856243fda"
PATCH_SHA = "0f563efed36319b8ad08c343aa324286c7c4038a239faa926826bde2e0afcfc7"
GAS_PIN = "530530b9df4ca59bb66fa01f31a6fc5600f67c97"


def loop_shapes(rows):
    """Classic and likely conditional backward branches, including REGIMM."""
    words = {(int(r[1]), int(r[2])): int(r[3], 16)
             for r in rows if r[0] == "W"}
    result = []
    for (section, offset), raw in sorted(words.items()):
        op, rt = raw >> 26, (raw >> 16) & 31
        if op not in (4, 5, 6, 7, 20, 21, 22, 23) and not (
                op == 1 and rt in (0, 1, 2, 3)):
            continue
        displacement = (raw & 0xffff) - (0x10000 if raw & 0x8000 else 0)
        target = offset + 4 + displacement * 4
        if not (target <= offset and (section, target) in words
                and (section, offset + 4) in words):
            continue
        extent = [words.get((section, pos)) for pos in range(target, offset + 8, 4)]
        if any(word is None for word in extent):
            continue
        result.append({"section": section, "target": target, "branch": offset,
                       "likely": op in (20, 21, 22, 23) or (op == 1 and rt in (2, 3)),
                       "words": [f"{word:08x}" for word in extent],
                       "loop_words": len(extent), "delay": f"{extent[-1]:08x}"})
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gcc", type=Path, required=True)
    parser.add_argument("--as", dest="assembler", type=Path, required=True)
    parser.add_argument("--inspector", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    self_test()
    rows = [["W", "1", "0", "2508ffff"], ["W", "1", "4", "5500fffe"],
            ["W", "1", "8", "25290001"]]
    assert loop_shapes(rows)[0]["likely"]
    assert loop_shapes(rows)[0]["loop_words"] == 3
    assert loop_shapes(rows[1:]) == []
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    tools, fixtures, errors = {}, {}, []
    for name, path in (("gcc", args.gcc), ("cc1", args.gcc.parent / "cc1"),
                       ("cpp0", args.gcc.parent / "cpp0"), ("gas", args.assembler),
                       ("native", args.inspector)):
        tools[name] = {"path": str(path), "sha256": digest(path)}
        if name in ("gcc", "gas"):
            tools[name]["version"] = run([path, "--version"], out / (name + "-version"))
            if tools[name]["version"]["status"] != 0:
                errors.append(name + ": version failed")
    common = ["-B" + str(args.gcc.parent) + "/", "-O2", "-ffreestanding",
              "-fno-pic", "-G0", "-S"]
    gas_flags = ["-march=r5900", "-mabi=eabi", "-EL", "-mno-fix-r5900"]

    def fixture(name, source, flags):
        src, asm, obj = (out / (name + suffix) for suffix in (".c", ".s", ".o"))
        src.write_text(source, encoding="ascii")
        entry = {"source": src.name, "source_sha256": digest(src)}
        fixtures[name] = entry
        entry["compiler"] = run([args.gcc, *common, *flags, src, "-o", asm],
                                out / (name + "-compiler"))
        if entry["compiler"]["status"] != 0 or not asm.is_file():
            errors.append(name + ": historical compiler failed")
            return []
        entry["assembly"] = {"path": asm.name, "sha256": digest(asm)}
        entry["assembler"] = run([args.assembler, *gas_flags, asm, "-o", obj],
                                 out / (name + "-assembler"))
        if entry["assembler"]["status"] != 0 or not obj.is_file():
            errors.append(name + ": separate GAS failed")
            return []
        entry["object"] = inspect(args.inspector, obj, out)
        if (entry["object"]["inspection"]["status"] != 0
                or not entry["object"].get("r5900_elf_flag")):
            errors.append(name + ": native object gate failed")
            return []
        rows = native_rows(entry["object"], out)
        entry["observations"] = object_observations(rows)
        entry["loop_shapes"] = loop_shapes(rows)
        return entry["loop_shapes"]

    # GCC 3.2.3 rejects aligned attributes on functions. Preserve the
    # shared function bodies and request alignment using its global option.
    historical_functions = FUNCTIONS.replace("noinline, aligned(32)", "noinline")
    assert historical_functions != FUNCTIONS
    for opt in ("-O0", "-O2", "-Os"):
        fixture("functions_" + opt[1:], historical_functions,
                [opt, "-falign-functions=32"])
    for threshold in (0, 2, 8):
        fixture(f"small_data_g{threshold}", SMALL_DATA, [f"-G{threshold}"])
    fixture("spills", SPILLS, [])
    fixture("switch", SWITCH, [])
    pairs = []
    sources = [("original", LOOP_C)] + [
        (f"{kind}_{extra}", compiler_loop(extra, kind))
        for kind in ("store", "load", "indexed") for extra in (0, 1, 5)]
    for name, source in sources:
        fixed = fixture("loop_" + name + "_fix", source, [])
        unfixed = fixture("loop_" + name + "_no_fix", source, ["-mno-lengthen-loop"])
        pairs.append({"name": name, "fix": fixed, "no_fix": unfixed,
                      "lengthening_shape": (
                          len(fixed) == len(unfixed) == 1
                          and unfixed[0]["loop_words"] <= 6
                          and unfixed[0]["delay"] != "00000000"
                          and fixed[0]["loop_words"] > 6),
                      "nop_delay_shape": (
                          len(fixed) == len(unfixed) == 1
                          and unfixed[0]["loop_words"] <= 6
                          and unfixed[0]["delay"] != "00000000"
                          and fixed[0]["delay"] == "00000000")})
    report = {"schema": "r5900-historical-gcc-objects-v1", "gcc_release": "3.2.3",
              "gcc_archive_sha256": SOURCE_SHA, "patch_source": PATCH_PIN,
              "patch_sha256": PATCH_SHA, "assembler_source": GAS_PIN,
              "abi": "historical target defaults (EABI, not matched O32)",
              "tools": tools, "fixtures": fixtures, "loop_pairs": pairs, "errors": errors}
    (out / "report.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n",
                                     encoding="utf-8")
    print(json.dumps({"fixtures": len(fixtures), "pairs": pairs, "errors": errors},
                     sort_keys=True))
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
