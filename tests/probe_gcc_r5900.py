"""Original optional GCC/GAS R5900 fixtures, inspected as relocatable objects."""
import argparse
import json
from pathlib import Path

from probe_llvm_r5900 import digest, inspect, run

GCC_PIN = "82bc3811be13a463e147c69989f4d4728a14c714"
GAS_PIN = "530530b9df4ca59bb66fa01f31a6fc5600f67c97"
TARGET = "mipsel-unknown-elf"

SMALL_DATA = """extern volatile unsigned char ext_byte;
extern volatile unsigned short ext_half;
extern volatile unsigned int ext_word;
unsigned int small_data(void)
{
    return ext_byte + ext_half + ext_word;
}
"""
SPILLS = """extern unsigned int opaque(unsigned int);
unsigned int spills(unsigned int a, unsigned int b, unsigned int c,
                    unsigned int d, unsigned int e, unsigned int f)
{
    unsigned int x = opaque(a + b);
    return x + a + b + c + d + e + f;
}
"""
LOOP_C = """unsigned int sum_loop(unsigned int n, unsigned int v)
{
    do
    {
        v += n;
        --n;
    } while (n != 0u);
    return v;
}
"""


# Independent freestanding functions; no target library or retail source.
FUNCTIONS = """extern unsigned int opaque(unsigned int);
typedef unsigned int (*callback)(unsigned int);
__attribute__((noinline)) unsigned int leaf(unsigned int a, unsigned int b)
{
    return (a ^ b) + 3u;
}
__attribute__((noinline)) unsigned int nonleaf(unsigned int a, unsigned int b)
{
    return opaque(a) + b;
}
__attribute__((noinline)) unsigned int tail(unsigned int a)
{
    return opaque(a + 1u);
}
__attribute__((noinline)) unsigned int indirect(callback f, unsigned int a)
{
    return f(a) + a;
}
__attribute__((noinline, aligned(32))) unsigned int aligned_leaf(unsigned int a)
{
    return a + 9u;
}
"""
SWITCH = """extern unsigned int f0(unsigned int), f1(unsigned int), f2(unsigned int),
    f3(unsigned int), f4(unsigned int), f5(unsigned int), f6(unsigned int),
    f7(unsigned int);
unsigned int dispatch(unsigned int n, unsigned int x)
{
    switch (n)
    {
    case 0: return f0(x);
    case 1: return f1(x);
    case 2: return f2(x);
    case 3: return f3(x);
    case 4: return f4(x);
    case 5: return f5(x);
    case 6: return f6(x);
    case 7: return f7(x);
    default: return x + 19u;
    }
}
"""
METHODS = """struct s_receiver
{
    virtual unsigned int apply(unsigned int) = 0;
};
struct s_other
{
    virtual unsigned int other(unsigned int) = 0;
};
struct s_derived : s_other, s_receiver
{
    unsigned int value;
    unsigned int other(unsigned int x) override { return x; }
    unsigned int apply(unsigned int x) override { return x + value; }
};
unsigned int invoke(s_receiver* p, unsigned int x)
{
    return p->apply(x) + x;
}
s_receiver* convert(s_derived* p)
{
    return p;
}
s_derived instance;
"""

def compiler_loop(extra, kind):
    # Volatile accesses prohibit deletion of the loop body; independent
    # arithmetic and memory forms give the scheduler alternative candidates.
    bodies = {
        "store": "*p = n;",
        "load": "v += *p;",
        "indexed": "*p++ = v + n;",
    }
    body = bodies[kind] + "\n" + "*p = v;\n" * extra
    return ("unsigned int probe(volatile unsigned int *p, unsigned int n, "
            "unsigned int v)\n{\n    do {\n" + body
            + "    --n;\n    } while (n != 0u);\n    return v;\n}\n")


def conditional_loops(rows):
    """Raw BEQ/BNE/BLEZ/BGTZ backward branches; no guessed function ownership."""
    words = {(int(r[1]), int(r[2])): int(r[3], 16)
             for r in rows if r[0] == "W"}
    result = []
    for (section, offset), raw in sorted(words.items()):
        if raw >> 26 not in (4, 5, 6, 7):
            continue
        disp = (raw & 0xffff) - (0x10000 if raw & 0x8000 else 0)
        target = offset + 4 + 4 * disp
        delay = words.get((section, offset + 4))
        if target <= offset and (section, target) in words and delay is not None:
            result.append({"section": section, "branch": offset, "target": target,
                           "branch_word": f"{raw:08x}", "delay": f"{delay:08x}",
                           "loop_words": (offset + 8 - target) // 4})
    return result


def object_observations(rows):
    """Retain native symbol, section, instruction and relocation coordinates."""
    return {"sections": [r[1:] for r in rows if r[0] == "Q"],
            "symbol_attributes": [r[1:] for r in rows if r[0] == "T"],
            "symbols": [r[1:] for r in rows if r[0] == "S"],
            "relocations": [r[1:] for r in rows if r[0] == "R"],
            "loops": conditional_loops(rows)}


def asm_loop(extra, reorder=True):
    return (
        ".text\n.set " + ("reorder" if reorder else "noreorder")
        + "\n.globl loop_control\nloop_control:\n.Lloop:\n"
        + "addiu $8,$8,-1\n"
        + "addiu $10,$10,1\n" * extra
        + ("addiu $9,$9,1\nbne $8,$0,.Lloop\n" if reorder
           else "bne $8,$0,.Lloop\naddiu $9,$9,1\n")
        + ".set noreorder\njr $31\nnop\n"
    )


def native_rows(entry, directory):
    data = (directory / entry["inspection"]["stdout"]).read_text(encoding="ascii")
    return [line.split("\t") for line in data.splitlines()]


def loop_words(rows):
    """Return local backward BNE $8,$0 and its actual adjacent delay word."""
    words = {(int(r[1]), int(r[2])): int(r[3], 16)
             for r in rows if r[0] == "W"}
    branches = []
    for (section, offset), raw in words.items():
        if raw >> 16 != 0x1500:
            continue
        disp = raw & 0xffff
        if disp >= 0x8000:
            disp -= 0x10000
        target = offset + 4 + 4 * disp
        if target <= offset and (section, target) in words:
            delay = words.get((section, offset + 4))
            if delay is not None:
                branches.append({"section": section, "branch": offset,
                                 "target": target, "delay": f"{delay:08x}",
                                 "loop_words": (offset + 8 - target) // 4})
    return branches


def relocation_pair(rows):
    """Recover one isolated REL HI16/LO16 addend, not general association."""
    rels = [r for r in rows if r[0] == "R" and int(r[5]) & 0xff in (5, 6)]
    words = {(int(r[1]), int(r[2])): int(r[3], 16)
             for r in rows if r[0] == "W"}
    if len(rels) != 2:
        return None
    hi, lo = rels
    if (int(hi[5]) & 0xff != 5 or int(lo[5]) & 0xff != 6
            or hi[2:4] != lo[2:4] or int(hi[5]) >> 8 != int(lo[5]) >> 8
            or hi[6] != "-" or lo[6] != "-"):
        return None
    high = words.get((int(hi[2]), int(hi[4])))
    low = words.get((int(lo[2]), int(lo[4])))
    if high is None or low is None:
        return None
    low &= 0xffff
    if low >= 0x8000:
        low -= 0x10000
    return ((high & 0xffff) << 16) + low


def self_test():
    rows = [["W", "1", "0", "2508ffff"], ["W", "1", "4", "1500fffe"],
            ["W", "1", "8", "25290001"]]
    assert loop_words(rows) == [{"section": 1, "branch": 4, "target": 0,
                                 "delay": "25290001", "loop_words": 3}]
    assert loop_words(rows[:-1]) == []
    assert conditional_loops(rows)[0]["delay"] == "25290001"
    assert conditional_loops(rows[:-1]) == []
    assert conditional_loops([["W", "1", "0", "10000001"],
                              ["W", "1", "4", "00000000"]]) == []
    for addend in (-32769, -32768, 32767, 32768):
        high = ((addend + 0x8000) >> 16) & 0xffff
        low = addend & 0xffff
        pair = [["W", "1", "0", f"{0x3c080000 | high:08x}"],
                ["W", "1", "4", f"{0x25080000 | low:08x}"],
                ["R", "2", "1", "3", "0", "261", "-"],
                ["R", "2", "1", "3", "4", "262", "-"]]
        assert relocation_pair(pair) & 0xffffffff == addend & 0xffffffff
        assert relocation_pair(pair[:-1]) is None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--gcc", type=Path)
    parser.add_argument("--as", dest="assembler", type=Path)
    parser.add_argument("--inspector", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    self_test()
    if args.self_test:
        print("Synthetic branch and isolated relocation controls passed")
        return 0
    if any(x is None for x in (args.gcc, args.assembler, args.inspector, args.output)):
        parser.error("all tool and output arguments are required")
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    tools, fixtures, errors = {}, {}, []
    for name, path in (("gcc", args.gcc), ("gas", args.assembler),
                       ("native", args.inspector)):
        tools[name] = {"path": str(path), "sha256": digest(path)}
        if name != "native":
            tools[name]["version"] = run([path, "--version"], out / (name + "-version"))
            if tools[name]["version"]["status"] != 0:
                errors.append(name + ": version probe failed")
    target = run([args.gcc, "-dumpmachine"], out / "gcc-target")
    tools["gcc"]["target"] = target
    if target["status"] != 0 or (out / target["stdout"]).read_text().strip() != TARGET:
        errors.append("unexpected GCC target")
    for name, option in (("cc1", "cc1"), ("cc1plus", "cc1plus"), ("as", "as")):
        invocation = run([args.gcc, "-print-prog-name=" + option], out / ("gcc-" + name))
        tools["gcc"][name] = invocation
        path = Path((out / invocation["stdout"]).read_text().strip())
        if invocation["status"] != 0 or not path.is_file():
            errors.append(name + ": cannot identify GCC subprocess")
        else:
            tools["gcc"][name + "_sha256"] = digest(path)
            if name == "as" and digest(path) != tools["gas"]["sha256"]:
                errors.append("GCC assembler differs from pinned standalone assembler")

    gcc_flags = ["-march=r5900", "-mabi=32", "-EL", "-msoft-float",
                 "-mno-abicalls", "-fno-pic", "-fno-pie", "-ffreestanding",
                 "-fno-stack-protector", "-O2", "-c"]
    gas_flags = ["-march=r5900", "-mabi=32", "-EL", "-O2"]

    def fixture(name, tool, flags, source, suffix):
        src, obj = out / (name + suffix), out / (name + ".o")
        src.write_text(source, encoding="ascii")
        invocation = run([tool, *flags, src, "-o", obj], out / name)
        entry = {"source": src.name, "source_sha256": digest(src),
                 "invocation": invocation}
        fixtures[name] = entry
        if invocation["status"] != 0 or not obj.is_file():
            errors.append(name + ": required object missing")
            return []
        result = inspect(args.inspector, obj, out)
        entry["object"] = result
        if result["inspection"]["status"] != 0 or not result.get("r5900_elf_flag"):
            errors.append(name + ": native inspection or R5900 ELF flag failed")
            return []
        rows = native_rows(result, out)
        entry["observations"] = object_observations(rows)
        return rows

    rows = fixture("gas_mmi", args.assembler, gas_flags,
                   ".text\n.set noreorder\npsllh $9,$10,3\n", ".s")
    if not any(r[0] == "W" and r[3] == "700a48f4" for r in rows):
        errors.append("missing independent R5900 MMI encoding control")
    for addend in (-32769, -32768, 32767, 32768):
        name = "reloc_" + ("neg_" if addend < 0 else "pos_") + str(abs(addend))
        expr = f"external_symbol{addend:+d}"
        source = (".text\n.set noreorder\nlui $8,%hi(" + expr
                  + ")\naddiu $8,$8,%lo(" + expr + ")\n")
        rows = fixture(name, args.assembler, gas_flags, source, ".s")
        observed = relocation_pair(rows)
        fixtures[name]["expected_addend"] = addend
        fixtures[name]["observed_addend_mod32"] = (
            None if observed is None else observed & 0xffffffff)
        if observed is None or observed & 0xffffffff != addend & 0xffffffff:
            errors.append(name + ": isolated HI16/LO16 addend mismatch")

    for length, extra in (("short", 0), ("long", 5)):
        for state, flag in (("fix", "-mfix-r5900"), ("no_fix", "-mno-fix-r5900")):
            name = f"gas_{length}_{state}"
            rows = fixture(name, args.assembler, [*gas_flags, flag], asm_loop(extra), ".s")
            observations = loop_words(rows)
            fixtures[name]["loops"] = observations
            if len(observations) != 1:
                errors.append(name + ": unique backward branch observation missing")
    rows = fixture("gas_explicit_delay", args.assembler,
                   [*gas_flags, "-mno-fix-r5900"], asm_loop(0, False), ".s")
    control = loop_words(rows)
    fixtures["gas_explicit_delay"]["loops"] = control
    if len(control) != 1 or control[0]["delay"] != "25290001":
        errors.append("explicit useful-delay control mismatch")
    short_fix = fixtures["gas_short_fix"]["loops"]
    short_no_fix = fixtures["gas_short_no_fix"]["loops"]
    distinguishing = (len(short_fix) == len(short_no_fix) == 1
                      and short_fix[0]["delay"] == "00000000"
                      and short_no_fix[0]["delay"] == "25290001"
                      and short_no_fix[0]["loop_words"] <= 6)
    if not distinguishing:
        errors.append("GAS short-loop toggle inconclusive: no distinguishing useful delay")

    for threshold in (0, 2, 8):
        name = f"gcc_small_data_g{threshold}"
        rows = fixture(name, args.gcc, [*gcc_flags, f"-G{threshold}"], SMALL_DATA, ".c")
        fixtures[name]["relocation_types"] = [
            int(r[5]) & 0xff for r in rows if r[0] == "R"]
    fixture("gcc_spills", args.gcc, [*gcc_flags, "-G0"], SPILLS, ".c")
    for state, flag in (("fix", "-mfix-r5900"), ("no_fix", "-mno-fix-r5900")):
        fixture("gcc_loop_" + state, args.gcc, [*gcc_flags, "-G0", flag], LOOP_C, ".c")

    for opt in ("-O0", "-O2", "-Os"):
        fixture("gcc_functions_" + opt[1:], args.gcc,
                [*gcc_flags, opt, "-G0"], FUNCTIONS, ".c")
    for flag in ("-fjump-tables", "-fno-jump-tables"):
        fixture("gcc_switch_" + flag[2:].replace("-", "_"), args.gcc,
                [*gcc_flags, "-G0", flag], SWITCH, ".c")
    fixture("gcc_methods", args.gcc,
            [*gcc_flags, "-G0", "-fno-exceptions", "-fno-rtti"],
            METHODS, ".cpp")
    compiler_pairs = []
    for kind in ("store", "load", "indexed"):
        for extra in (0, 1, 5):
            observations = {}
            for state, flag in (("fix", "-mfix-r5900"), ("no_fix", "-mno-fix-r5900")):
                name = f"gcc_loop_{kind}_{extra}_{state}"
                rows = fixture(name, args.gcc, [*gcc_flags, "-G0", flag],
                               compiler_loop(extra, kind), ".c")
                observations[state] = conditional_loops(rows)
            fixed, unfixed = observations["fix"], observations["no_fix"]
            # Require unique loops on both sides. Different loop lengths
            # remain observations, not proof of identical scheduling.
            distinguishes = (len(fixed) == len(unfixed) == 1
                             and fixed[0]["delay"] == "00000000"
                             and unfixed[0]["delay"] != "00000000"
                             and unfixed[0]["loop_words"] <= 6)
            compiler_pairs.append({"kind": kind, "extra_stores": extra,
                                   "observations": observations,
                                   "distinguishing_shape": distinguishes})
    report = {"schema": "r5900-gcc-gas-object-observations-v1",
              "gcc_source": GCC_PIN, "gas_source": GAS_PIN, "target": TARGET,
              "abi": "o32", "tools": tools, "fixtures": fixtures,
              "gas_short_loop_distinguishing": distinguishing,
              "compiler_loop_pairs": compiler_pairs,
              "compiler_short_loop_distinguishing": any(
                  pair["distinguishing_shape"] for pair in compiler_pairs),
              "errors": errors}
    (out / "report.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n",
                                      encoding="utf-8")
    print(json.dumps({k: {"status": v["invocation"]["status"],
                          "loops": v.get("loops"),
                          "mnemonics": v.get("object", {}).get("mnemonics")}
                      for k, v in fixtures.items()}, sort_keys=True))
    print("Fixture gate errors:", errors)
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
