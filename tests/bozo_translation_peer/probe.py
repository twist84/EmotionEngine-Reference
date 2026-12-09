"""Original bounded instruction fixtures; peer output and architectural contrast separate."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess

BASE = 0x80010000
RA = 0x80020000


def imm(op, rs, rt, value):
    return (op << 26) | (rs << 21) | (rt << 16) | (value & 0xffff)


def reg(rs, rt, rd, fn):
    return (rs << 21) | (rt << 16) | (rd << 11) | fn


def addiu(rt, rs, value):
    return imm(9, rs, rt, value)


def copy(rd, rs):
    return reg(rs, 0, rd, 0x21)


JR = reg(31, 0, 0, 8)
LW = imm(0x23, 4, 8, 0)
# Values: r0,r2,r8,r9,r10,r31,ret,jump,call,link,arg.
def state(v0=0, t0=0x104, t1=0x100, t2=0, ret=RA, jump=0,
          call=0, link=0, arg=0):
    return [0, v0, t0, t1, t2, RA, ret, jump, call, link, arg]


def fixtures():
    return [
        ("load_adjacent", [LW, copy(2, 8), JR, 0], 1,
         state(v0=0x100, t0=0x100), "delayed consumer would read prior 0x104"),
        ("load_separated", [LW, 0, copy(2, 8), JR, 0], 0,
         state(v0=0x100, t0=0x100), "ordinary separated load control"),
        ("cop0_adjacent", [(0x10 << 26) | (8 << 16) | (12 << 11), copy(2, 8), JR, 0], 1,
         state(v0=0x100, t0=0x100), "COP0 value supplied by adapter; delayed consumer contrast"),
        ("load_branch", [LW, imm(4, 8, 9, 3), addiu(10, 0, 7), JR,
                         addiu(2, 0, 11), JR, addiu(2, 0, 22)], 1,
         state(v0=22, t0=0x100, t2=7), "delayed branch would compare old r8 and fall through"),
        ("branch_taken", [imm(5, 8, 9, 3), copy(8, 9), JR, addiu(2, 0, 11),
                          JR, addiu(2, 0, 22)], 0,
         state(v0=22, t0=0x100), "branch condition sampled before delay"),
        ("branch_not_taken", [imm(4, 8, 9, 3), copy(8, 9), JR, addiu(2, 0, 11),
                              JR, addiu(2, 0, 22)], 0,
         state(v0=11, t0=0x100), "branch condition sampled before delay"),
        ("partial_base", [imm(0x22, 4, 8, 3), imm(0x26, 8, 9, 0), JR, 0], 0,
         state(t0=0x100, t1=0x100), "pair exemption suppresses diagnostic even for base dependency"),
        ("signed_wrap", [reg(11, 12, 2, 0x20), imm(8, 11, 8, 1),
                         reg(13, 12, 9, 0x22), JR, 0], 0,
         state(v0=0x80000000, t0=0x80000000, t1=0x7fffffff),
         "trapping forms emitted as wrap; no architectural exception delivery"),
        ("unsigned_wrap", [reg(11, 12, 2, 0x21), addiu(8, 11, 1),
                           reg(13, 12, 9, 0x23), JR, 0], 0,
         state(v0=0x80000000, t0=0x80000000, t1=0x7fffffff), "wrapping control"),
        ("zero_register", [addiu(0, 0, 7), copy(2, 0), JR, 0], 0,
         state(), "constant zero and discarded destination"),
        ("indirect_target", [reg(8, 0, 0, 8), copy(8, 9)], 0,
         state(t0=0x100, ret=0, jump=0x104), "target sampled before delay; supplied tail callback"),
        ("indirect_link", [reg(8, 0, 31, 9), copy(2, 31), copy(31, 16), JR, 0], 0,
         state(v0=BASE+8, call=0x104, link=BASE+8, arg=BASE+8),
         "link visible in delay; call callback supplied"),
    ]


def run(cmd, **kwargs):
    return subprocess.run([str(x) for x in cmd], check=True, timeout=120,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **kwargs).stdout


def image(words):
    header = bytearray(0x800)
    header[:8] = b"PS-X EXE"
    struct.pack_into("<I", header, 0x10, BASE)
    struct.pack_into("<II", header, 0x18, BASE, 4 * len(words))
    return bytes(header) + struct.pack("<" + "I" * len(words), *words)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--tool", type=Path, required=True)
    p.add_argument("--peer", type=Path, required=True)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    decls, sources, records = [], [], []
    for name, words, hazards, expected, contrast in fixtures():
        folder = out / name
        folder.mkdir(exist_ok=True)
        exe = folder / "case.exe"
        data = image(words)
        exe.write_bytes(data)
        log = run([args.tool, "--profile", "r3000a", exe, folder, "--prefix", name,
                   "--files", 1, "--namespace", name]).decode()
        (folder / "lift.txt").write_text(log, encoding="utf-8")
        match = re.search(r"^load_delay_hazards (\d+)$", log, re.M)
        if not match or int(match[1]) != hazards:
            raise ValueError(f"{name}: unexpected hazard count: {log}")
        decls.append(f'#include "{name}/{name}_funcs.h"')
        sources.append(folder / (name + "_00.cpp"))
        records.append({"name": name, "words": words, "input_sha256": hashlib.sha256(data).hexdigest(),
                        "hazards": hazards, "expected_peer_state": expected, "contrast": contrast})
    decls.append("struct s_case { const char *name; Fn fn; };")
    decls.append("static const s_case cases[] = {")
    for record in records:
        name = record["name"]
        decls.append(f'    {{"{name}", {name}::f_{BASE:08x}}},')
    decls.append("};")
    (out / "cases.inc").write_text("\n".join(decls) + "\n", encoding="utf-8")
    adapter = Path(__file__).with_name("execute.cpp")
    for mode, flags in [
        ("release", ["-O2"]),
        ("sanitized", ["-O1", "-g", "-fsanitize=address,undefined",
                       "-fno-sanitize-recover=all", "-fno-pie", "-no-pie"]),
    ]:
        binary = out.parent / ("translation-" + mode)
        try:
            compile_log = run(["c++", "-std=c++23", "-Wall", "-Wextra", "-Wpedantic",
                               "-Werror", *flags, "-isystem", args.peer / "runtime/ps1/include",
                               "-I", out, adapter, *sources, "-o", binary])
        except subprocess.CalledProcessError as error:
            print(error.stdout.decode(errors="replace"))
            raise
        (out / (mode + ".build.txt")).write_bytes(compile_log)
        report = run([binary])
        (out / (mode + ".tsv")).write_bytes(report)
        expected = "".join("\t".join(map(str, [r["name"], *r["expected_peer_state"]])) + "\n"
                           for r in records).encode()
        if report != expected:
            raise ValueError(f"{mode}: expected {expected!r}, observed {report!r}")
    (out / "report.json").write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8")
    print(f"Verified {len(records)} original emitted-code observations per build, exact report parity")


if __name__ == "__main__":
    main()
