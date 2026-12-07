"""Pinned upstream Clang/MC object observations, separate from the contributor build."""
import argparse
import json
from pathlib import Path

from probe_llvm_r5900 import digest, inspect, run
from probe_gcc_r5900 import (FUNCTIONS, LOOP_C, METHODS, SMALL_DATA, SPILLS, SWITCH,
                             compiler_loop, conditional_loops, native_rows,
                             object_observations, relocation_pair, self_test)

PIN = "35809df27db6549d657b67e8c84a4df88cae6cf5"
TARGET = "mipsel-unknown-elf"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--clang", type=Path, required=True)
    parser.add_argument("--mc", type=Path, required=True)
    parser.add_argument("--inspector", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    self_test()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    tools, fixtures, errors = {}, {}, []
    for name, path in (("clang", args.clang), ("mc", args.mc),
                       ("native", args.inspector)):
        tools[name] = {"path": str(path), "sha256": digest(path)}
        if name != "native":
            version = run([path, "--version"], out / (name + "-version"))
            tools[name]["version"] = version
            if version["status"] != 0:
                errors.append(name + ": version failed")

    def fixture(name, tool, flags, source, suffix, reject=False):
        src, obj = out / (name + suffix), out / (name + ".o")
        src.write_text(source, encoding="ascii")
        invocation = run([tool, *flags, src, "-o", obj], out / name)
        entry = {"source": src.name, "source_sha256": digest(src),
                 "invocation": invocation, "expected_rejection": reject}
        fixtures[name] = entry
        stderr = (out / invocation["stderr"]).read_bytes().lower()
        if any(s in stderr for s in (b"not a recognized processor",
                                      b"unknown target cpu", b"unknown argument",
                                      b"unsupported option")):
            errors.append(name + ": target/option not recognized")
        if reject:
            if (not isinstance(invocation["status"], int)
                    or invocation["status"] <= 0 or obj.exists()
                    or b"error:" not in stderr):
                errors.append(name + ": expected explicit rejection")
            return []
        if invocation["status"] != 0 or not obj.is_file():
            errors.append(name + ": required object missing")
            return []
        entry["object"] = inspect(args.inspector, obj, out)
        if entry["object"]["inspection"]["status"] != 0:
            errors.append(name + ": native inspection failed")
            return []
        rows = native_rows(entry["object"], out)
        entry["observations"] = object_observations(rows)
        return rows

    mc = ["-triple=" + TARGET, "-target-abi=o32", "-filetype=obj"]
    target_mc = [*mc, "-mcpu=r5900"]
    prefix = ".text\n.set noreorder\n"
    rows = fixture("mc_addiu", args.mc, target_mc, prefix + "addiu $8,$8,-1\n", ".s")
    if not any(r[0] == "W" and r[3] == "2508ffff" for r in rows):
        errors.append("missing ADDIU positive encoding control")
    ll = prefix + "ll $9,8($10)\n"
    fixture("mc_r5900_ll_reject", args.mc, target_mc, ll, ".s", reject=True)
    rows = fixture("mc_mips3_ll_control", args.mc, [*mc, "-mcpu=mips3"], ll, ".s")
    if not any(r[0] == "W" and r[3] == "c1490008" for r in rows):
        errors.append("missing generic MIPS III LL positive control")
    for addend in (-32769, -32768, 32767, 32768):
        expr = f"external_symbol{addend:+d}"
        name = "reloc_" + ("neg_" if addend < 0 else "pos_") + str(abs(addend))
        rows = fixture(name, args.mc, target_mc,
                       prefix + "lui $8,%hi(" + expr + ")\naddiu $8,$8,%lo("
                       + expr + ")\n", ".s")
        observed = relocation_pair(rows)
        fixtures[name]["expected_addend"] = addend
        fixtures[name]["observed_addend_mod32"] = (
            None if observed is None else observed & 0xffffffff)
        if observed is None or observed & 0xffffffff != addend & 0xffffffff:
            errors.append(name + ": isolated HI16/LO16 addend mismatch")

    common = ["--target=" + TARGET, "-march=r5900", "-mabi=32", "-EL",
              "-msoft-float", "-mno-abicalls", "-fno-pic", "-fno-pie",
              "-ffreestanding", "-fno-stack-protector", "-fintegrated-as", "-c"]
    for threshold in (0, 2, 8):
        fixture(f"clang_small_data_g{threshold}", args.clang,
                [*common, "-O2", f"-G{threshold}"], SMALL_DATA, ".c")
    fixture("clang_spills", args.clang, [*common, "-O2", "-G0"], SPILLS, ".c")
    for opt in ("-O0", "-O2", "-Os"):
        fixture("clang_functions_" + opt[1:], args.clang,
                [*common, opt, "-G0"], FUNCTIONS, ".c")
    for flag in ("-fjump-tables", "-fno-jump-tables"):
        fixture("clang_switch_" + flag[2:].replace("-", "_"), args.clang,
                [*common, "-O2", "-G0", flag], SWITCH, ".c")
    fixture("clang_methods", args.clang,
            [*common, "-O2", "-G0", "-fno-exceptions", "-fno-rtti"],
            METHODS, ".cpp")
    pairs = []
    loop_sources = [("original", LOOP_C)] + [
        (f"{kind}_{extra}", compiler_loop(extra, kind))
        for kind in ("store", "load", "indexed") for extra in (0, 1, 5)]
    for kind, source in loop_sources:
        observations = {}
        for state, flag in (("fix", "-mfix-r5900"), ("no_fix", "-mno-fix-r5900")):
            rows = fixture(f"clang_loop_{kind}_{state}", args.clang,
                           [*common, "-O2", "-G0", flag], source, ".c")
            observations[state] = conditional_loops(rows)
        fixed, unfixed = observations["fix"], observations["no_fix"]
        distinguishes = (len(fixed) == len(unfixed) == 1
                         and fixed[0]["delay"] == "00000000"
                         and unfixed[0]["delay"] != "00000000"
                         and unfixed[0]["loop_words"] <= 6)
        pairs.append({"kind": kind, "observations": observations,
                      "distinguishing_shape": distinguishes})
    report = {"schema": "r5900-upstream-llvm-object-observations-v1",
              "pinned_source": PIN, "target": TARGET, "abi": "o32",
              "tools": tools, "fixtures": fixtures, "compiler_loop_pairs": pairs,
              "compiler_short_loop_distinguishing": any(
                  p["distinguishing_shape"] for p in pairs), "errors": errors}
    (out / "report.json").write_text(json.dumps(report, indent=2, sort_keys=True)
                                     + "\n", encoding="utf-8")
    print(json.dumps({"fixtures": len(fixtures), "loop_pairs": pairs,
                      "errors": errors}, sort_keys=True))
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
