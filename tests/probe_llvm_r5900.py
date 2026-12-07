"""Optional, pinned LLVM object observations; no generic-MIPS fallback or guest execution."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import subprocess

PIN = "c8583461439e7c1fcd32798b99a2d8c75a74b277"
TRIPLE = "mips64el-unknown-linux-gnu"
# Original small IR fixtures. Separate files avoid attributing another
# function's instructions to the operation being investigated.
IR = {
    "widen": ("", """define i64 @widen(i32 %a, i32 %b) {
  %x = sext i32 %a to i64
  %y = sext i32 %b to i64
  %r = mul i64 %x, %y
  ret i64 %r
}
"""),
    "divide64": ("", """define i64 @divide64(i64 %a, i64 %b) {
  %r = sdiv i64 %a, %b
  ret i64 %r
}
"""),
    "atomic": ("", """define i32 @atomic(ptr %p, i32 %v) {
  %r = atomicrmw add ptr %p, i32 %v seq_cst
  ret i32 %r
}
"""),
    "finite_fadd": ("", """define float @finite_fadd(float %a, float %b) {
  %r = fadd nnan ninf float %a, %b
  ret float %r
}
"""),
    "strict_fadd": ("", """define float @strict_fadd(float %a, float %b) {
  %r = fadd float %a, %b
  ret float %r
}
"""),
    "mmi": ("", """define void @mmi(ptr %out, ptr %a, ptr %b) {
  %x = load <4 x i32>, ptr %a, align 16
  %y = load <4 x i32>, ptr %b, align 16
  %r = add <4 x i32> %x, %y
  store <4 x i32> %r, ptr %out, align 16
  ret void
}
"""),
    "shuffle": ("", """define void @shuffle(ptr %out, ptr %a, ptr %b) {
  %x = load <2 x i64>, ptr %a, align 16
  %y = load <2 x i64>, ptr %b, align 16
  %r = shufflevector <2 x i64> %x, <2 x i64> %y, <2 x i32> <i32 3, i32 1>
  %v = bitcast <2 x i64> %r to <4 x i32>
  %w = xor <4 x i32> %v, <i32 1, i32 2, i32 3, i32 4>
  store <4 x i32> %w, ptr %out, align 16
  ret void
}
"""),
    "vu0_abi": ("+vu0", """define <4 x float> @vu0_abi(<4 x float> %a, <4 x float> %b) {
  %r = fadd nnan ninf <4 x float> %a, %b
  ret <4 x float> %r
}
"""),
    "vu0_memory": ("+vu0", """define void @vu0_memory(ptr %out, ptr %a, ptr %b) {
  %x = load <4 x float>, ptr %a, align 16
  %y = load <4 x float>, ptr %b, align 16
  %r = fmul nnan ninf <4 x float> %x, %y
  store <4 x float> %r, ptr %out, align 16
  ret void
}
"""),
}
LOOP = """define void @short_loop(ptr %p, i32 %n) {
entry:
  br label %loop
loop:
  %i = phi i32 [ %n, %entry ], [ %next, %loop ]
  store volatile i32 %i, ptr %p, align 4
  %next = add i32 %i, -1
  %more = icmp ne i32 %next, 0
  br i1 %more, label %loop, label %done
done:
  ret void
}
"""
POSITIVE = {
    "mc_mmi": ("", "psllh $9, $10, 3", "700a48f4"),
    "mc_fpu": ("", "sqrt.s $f3, $f11", "460b00c4"),
    "mc_vu0": ("+vu0", "vadd.xyzw $vf7, $vf4, $vf11", "4beb21e8"),
}
NEGATIVE = {
    "mc_dmult": "dmult $9, $10",
    "mc_ddiv": "ddiv $9, $10",
    "mc_ll": "ll $9, 8($10)",
    "mc_sc": "sc $9, 8($10)",
    "mc_add_double": "add.d $f4, $f6, $f8",
}
def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()

def run(command, log, timeout=120):
    try:
        r = subprocess.run([str(a) for a in command], capture_output=True, timeout=timeout, check=False)
        out, err, status = r.stdout, r.stderr, r.returncode
    except subprocess.TimeoutExpired as exc:
        out, err, status = exc.stdout or b"", exc.stderr or b"", "timeout"
    log.with_suffix(".stdout").write_bytes(out)
    log.with_suffix(".stderr").write_bytes(err)
    return {"command": [str(a) for a in command], "status": status,
            "stdout": log.with_suffix(".stdout").name, "stderr": log.with_suffix(".stderr").name}

def inspect(tool, obj, directory):
    name = obj.stem
    run_result = run([tool, obj], directory / (name + "-native"))
    result = dict(object=obj.name, sha256=digest(obj), inspection=run_result)
    if run_result["status"] != 0:
        return result
    rows = (directory / run_result["stdout"]).read_text(encoding="ascii").splitlines()
    header = rows[0].split("\t")
    if len(header) != 3 or header[0] != "H":
        raise ValueError("missing native object header")
    words = [line.split("\t") for line in rows[1:] if line.startswith("W\t")]
    if not words or any(len(w) != 8 for w in words):
        raise ValueError("malformed native word rows")
    result.update(flags=header[1], r5900_elf_flag=header[2] == "1",
                  words=len(words), raw_words=[w[3] for w in words],
                  mnemonics=dict(Counter(w[5] for w in words)),
                  outside_fixed_fields=sum(w[7] == "2" for w in words))
    return result

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--llc", type=Path, required=True)
    p.add_argument("--mc", type=Path, required=True)
    p.add_argument("--inspector", type=Path, required=True)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    tools = {}
    for name, path in (("llc", args.llc), ("llvm-mc", args.mc), ("native", args.inspector)):
        tools[name] = {"sha256": digest(path)}
        if name != "native":
            tools[name]["version"] = run([path, "--version"], out / (name + "-version"))
    common = ["-mcpu=r5900", "-target-abi=n32"]
    results = {}
    errors = []
    def fixture(name, tool, flags, source, suffix, expectation, required):
        src, obj = out / (name + suffix), out / (name + ".o")
        src.write_text(source, encoding="ascii")
        r = run([tool, *flags, src, "-o", obj], out / name)
        entry = dict(source=src.name, source_sha256=digest(src), invocation=r,
                     expectation=expectation)
        if obj.is_file():
            entry["object"] = inspect(args.inspector, obj, out)
        err = (out / r["stderr"]).read_bytes().lower()
        if b"not a recognized processor" in err or b"unknown target cpu" in err:
            errors.append(name + ": target not recognized")
        if required and (r["status"] != 0 or entry.get("object", {}).get("inspection", {}).get("status") != 0):
            errors.append(name + ": required object or inspection failed")
        results[name] = entry
        return entry

    mc_flags = ["-triple=" + TRIPLE, *common, "-filetype=obj"]
    llc_flags = ["-mtriple=" + TRIPLE, *common, "-filetype=obj", "-relocation-model=static",
                 "-O2", "-verify-machineinstrs"]
    for name, (attr, asm, word) in POSITIVE.items():
        r = fixture(name, args.mc, mc_flags + (["-mattr=" + attr] if attr else []),
                    ".text\n.set noreorder\n" + asm + "\n", ".s",
                    {"positive_word": word}, True)
        if word not in r.get("object", {}).get("raw_words", []):
            errors.append(name + ": R5900 encoding control not found")
    for name, asm in NEGATIVE.items():
        r = fixture(name, args.mc, mc_flags, ".text\n" + asm + "\n", ".s",
                    {"reject": True}, False)
        if r["invocation"]["status"] == 0 or r["invocation"]["status"] == "timeout":
            errors.append(name + ": expected explicit assembler rejection")
    for name, (attr, ir) in IR.items():
        fixture(name, args.llc, llc_flags + (["-mattr=" + attr] if attr else []),
                ir, ".ll", {"compiler_observation": True}, name != "atomic")
    for name, attr in (("loop_fix", ""), ("loop_no_fix", "-fix-r5900")):
        fixture(name, args.llc, llc_flags + (["-mattr=" + attr] if attr else []),
                LOOP, ".ll", {"compiler_observation": True}, True)
    report = dict(schema="r5900-llvm-object-observations-v1", pinned_source=PIN,
                  triple=TRIPLE, abi="n32", tools=tools, fixtures=results, errors=errors)
    (out / "report.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps({name: {"status": row["invocation"]["status"],
                             "mnemonics": row.get("object", {}).get("mnemonics", {})}
                      for name, row in results.items()}, sort_keys=True))
    print("Fixture gate errors:", errors)
    return 1 if errors else 0

if __name__ == "__main__":
    raise SystemExit(main())
