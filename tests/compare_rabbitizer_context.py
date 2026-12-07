"""Additive contextual report; the H3.2 inputs and comparator are unchanged."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

from compare_rabbitizer import WORD, load, aggregate

# Explicit assembly spellings; SQRT.S/raw c1 is deliberately not an alias.
COP1 = {
    "add_s": "add.s", "sub_s": "sub.s", "mul_s": "mul.s", "div_s": "div.s",
    "abs_s": "abs.s", "mov_s": "mov.s", "neg_s": "neg.s", "rsqrt_s": "rsqrt.s",
    "adda_s": "adda.s", "suba_s": "suba.s", "mula_s": "mula.s",
    "madd_s": "madd.s", "msub_s": "msub.s", "madda_s": "madda.s",
    "msuba_s": "msuba.s", "cvt_w": "cvt.w.s", "max_s": "max.s", "min_s": "min.s",
    "c_f": "c.f.s", "c_eq": "c.eq.s", "c_lt": "c.lt.s", "c_le": "c.le.s",
    "cvt_s": "cvt.s.w",
}
CONSTRAINTS = ("vu_operand", "pmfhl_format", "branch_link_source", "packed_shift",
               "register_jump_source", "fcr_index")
FLAGS = ("load", "store", "dereference", "branch", "likely", "jump", "link",
         "delay", "reads_rs", "reads_rt", "reads_rd", "writes_rs", "writes_rt",
         "writes_rd", "trap")
TARGETS = {"viaddi", "vsqrt", "qmfc2", "qmtc2", "vilwr", "viswr", "pmfhl", "pmthl",
           "multu", "syscall", "sqrt_s"}
# Scope of explicit scalar GPR field comparisons. Not implicit effects,
# constant-zero suppression, a complete liveness model, or VU lane writes.
GPR_SCOPE = {"add", "addu", "multu", "lw", "sw"}

def relation(word, n, p):
    if n == "-" and p == "-":
        return "neither"
    if n == "-":
        return "peer_only"
    if p == "-":
        return "native_only"
    if n == p:
        return "exact_name"
    if aggregate(n) == aggregate(p):
        return "explicit_aggregate"
    if COP1.get(n) == p:
        return "cop1_spelling"
    if word == "00000000" and n == "sll" and p == "nop":
        return "zero_word_alias"
    return "different_name"

def load_context(path, native):
    rows = {}
    for line in path.read_text(encoding="ascii").splitlines():
        cols = line.split("\t")
        word = cols[0]
        if not WORD.fullmatch(word) or word in rows or len(cols) != (12 if native else 2):
            raise ValueError(f"{path}: malformed/duplicate row {line!r}")
        if native:
            if any(v not in {"0", "1", "2"} for v in cols[1:7]):
                raise ValueError("invalid constraint")
            if cols[7] not in {"0", "1", "2", "3", "4", "5"} or any(
                    v not in {"0", "1"} for v in cols[8:10]):
                raise ValueError("invalid flow observation")
            operands = []
            if cols[11]:
                if not cols[11].endswith(";"):
                    raise ValueError("unterminated operand list")
                for item in cols[11][:-1].split(";"):
                    fields = item.split(":")
                    if len(fields) != 5 or not fields[0] or any(
                            not re.fullmatch(r"[0-9]+", v) for v in fields[1:]):
                        raise ValueError("invalid operand")
                    kind, access, raw, component = map(int, fields[1:])
                    if kind > 10 or access > 7 or raw > 0xffffffff or component > 0xffffffff:
                        raise ValueError("invalid operand range")
                    operands.append(dict(name=fields[0], kind=kind, access=access,
                                         raw=raw, component=component))
            rows[word] = dict(constraints=dict(zip(CONSTRAINTS, map(int, cols[1:7]))),
                              flow=int(cols[7]), likely=cols[8] == "1", link=cols[9] == "1",
                              hints=cols[10].split(",") if cols[10] else [], operands=operands)
        else:
            if cols[1] != "-" and not re.fullmatch(r"[01]{15}", cols[1]):
                raise ValueError("invalid descriptor flags")
            rows[word] = None if cols[1] == "-" else dict(zip(FLAGS, (v == "1" for v in cols[1])))
    if not rows or len(rows) > 65536:
        raise ValueError("empty or excessive context stream")
    return rows

def compare(native, peer, nc, pc):
    if not (native.keys() == peer.keys() == nc.keys() == pc.keys()):
        raise ValueError("incomplete context word set")
    counts = Counter()
    constraint_counts = Counter()
    effects = Counter()
    retained = []
    for word in sorted(native):
        n, p, a, b = native[word], peer[word], nc[word], pc[word]
        if p["implemented"] != (b is not None):
            raise ValueError("descriptor presence disagrees with base stream")
        rel = relation(word, n["name"], p["name"])
        counts[rel] += 1
        for name, value in a["constraints"].items():
            if value:
                constraint_counts[f"{name}_{value}_peer_valid_{int(p['valid'])}"] += 1
        outside = 2 in a["constraints"].values()
        comparisons = {}
        if (b is not None and p["valid"] and n["status"] == 1 and n["primary"] == 1
                and n["vi"] != 2 and not outside
                and rel in {"exact_name", "explicit_aggregate", "cop1_spelling"}):
            # Local VU access and EE RAM access are different address spaces.
            # Compare only direction, not width, dereference or latency.
            hints = set(a["hints"])
            if hints & {"memory_read", "memory_write", "masked_memory_write"}:
                comparisons["memory_direction"] = (
                    ("memory_read" in hints) == b["load"] and
                    bool(hints & {"memory_write", "masked_memory_write"}) == b["store"])
            if a["flow"] in {1, 2, 3, 4}:
                comparisons["delay_slot"] = b["delay"]
                comparisons["branch_likely"] = a["likely"] == b["likely"]
                # Link interpretation for JALR can depend on rd; preserve flags
                # without equating the peer's RA-oriented predicate.
            if n["name"] in GPR_SCOPE:
                # Compare encoded register numbers, not arbitrary operand names.
                # Only explicit normal read/write GPR operands are in this scope.
                if all(o["access"] in {0, 1, 2} and o["raw"] < 32
                       for o in a["operands"] if o["kind"] == 2):
                    rd = {o["raw"] for o in a["operands"]
                          if o["kind"] == 2 and o["access"] in {0, 2}}
                    wr = {o["raw"] for o in a["operands"]
                          if o["kind"] == 2 and o["access"] in {1, 2}}
                    raw = int(word, 16)
                    regs = {k: (raw >> shift) & 31 for k, shift in
                            (("rs", 21), ("rt", 16), ("rd", 11))}
                    comparisons["explicit_gpr_reads"] = rd == {
                        v for k, v in regs.items() if b["reads_" + k]}
                    comparisons["explicit_gpr_writes"] = wr == {
                        v for k, v in regs.items() if b["writes_" + k]}
        for key, matches in comparisons.items():
            effects[f"{key}_{'match' if matches else 'different'}"] += 1
        if (outside or rel not in {"exact_name", "neither", "explicit_aggregate"}
                or n["name"] in TARGETS or (n["name"] != "-" and not p["valid"])
                or not all(comparisons.values())):
            retained.append(dict(word=word, relation=rel, native=n, peer=p,
                                 native_context=a, peer_descriptor=b, comparisons=comparisons))
    return dict(schema="rabbitizer-context-observations-v1", words=len(native),
                relations=dict(counts), contextual_constraints=dict(constraint_counts),
                effect_comparisons=dict(effects), observations=retained)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("native", "peer", "native-context", "peer-context", "report"):
        parser.add_argument("--" + arg, type=Path, required=True)
    args = parser.parse_args()
    result = compare(load(args.native, True), load(args.peer, False),
                     load_context(args.native_context, True), load_context(args.peer_context, False))
    args.report.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in result.items() if k != "observations"}, sort_keys=True))
    print("Retained context rows:", len(result["observations"]))

if __name__ == "__main__":
    main()
