"""Compare retained GPR hazard masks, not complete architectural effects."""
import argparse
import collections
import hashlib
import json
import pathlib

from compare_zword import classify, load
from compare_zword_operands import CONTEXT, COP1_COMPARE

LINK_R31 = {"jal", "bltzal", "bgezal", "bltzall", "bgezall"}
GPR_ACCESS = {"read", "write", "read_write", "conditional_write"}


def mask(value):
    if type(value) is not int or not 0 <= value <= 0xffffffff:
        raise ValueError("invalid GPR mask")
    return value


def project(instruction):
    reads = writes = conditional = 0
    for operand in instruction["operands"]:
        if operand["kind"] != "gpr":
            continue
        register, access = operand["raw"], operand["access"]
        if type(register) is not int or not 0 <= register < 32 or access not in GPR_ACCESS:
            raise ValueError("invalid GPR operand")
        bit = 0 if register == 0 else 1 << register
        if access in {"read", "read_write"}:
            reads |= bit
        if access in {"write", "read_write"}:
            writes |= bit
        if access == "conditional_write":
            conditional |= bit
    implicit = (1 << 31) if instruction["mnemonic"] in LINK_R31 else 0
    return {"reads": reads, "explicit_writes": writes, "conditional_writes": conditional,
            "implicit_link_writes": implicit, "potential_writes": writes | conditional | implicit}


def compare(native, peer):
    ins, obs = native["instruction"], peer["observed"]
    if native["word"] != peer["word"] or ins["raw"] != native["word"]:
        raise ValueError("raw word mismatch")
    relation = classify(native, peer)
    result = {"word": native["word"], "mnemonic": ins["mnemonic"],
              "identity": ins["identity"], "selector_status": ins["status"],
              "mnemonic_relation": relation, "fixed_fields": native["fixed_fields"],
              "context": {key: native[key] for key in CONTEXT}, "support": ins["support_status"],
              "native": None, "peer": None, "comparison": None,
              "uncompared": ["register_value_width", "upper_bits_preservation", "implicit_non_gpr_state",
                             "memory_effects", "exceptions", "execution"]}
    if obs is not None:
        result["peer"] = {"reads": mask(obs["reads"]), "writes": mask(obs["writes"]),
                          "delayed_write": obs["delayed_write"], "operation": obs["operation"]}
    if ins["mnemonic"] is None or obs is None:
        result["comparison"] = relation
    elif native["fixed_fields"] != 1:
        result["comparison"] = "outside_or_unreviewed_fixed_fields"
    elif relation == "different" and not (ins["mnemonic"] in COP1_COMPARE and
            obs["text"].split(maxsplit=1)[0] == ins["mnemonic"].replace("_", ".") + ".s"):
        result["comparison"] = "different_mnemonic"
    else:
        projection = project(ins)
        result["native"] = {**projection, "implicit_operands": ins["implicit_operands"],
                            "effect_hints": ins["effect_hints"], "operand_fields": [
                                {key: op[key] for key in ("name", "kind", "access", "raw", "width", "effective_width")}
                                for op in ins["operands"]]}
        read_equal = projection["reads"] == obs["reads"]
        explicit_equal = projection["explicit_writes"] == obs["writes"]
        potential_equal = projection["potential_writes"] == obs["writes"]
        result["explicit_mask_equal"] = read_equal and explicit_equal
        result["potential_mask_equal"] = read_equal and potential_equal
        if not read_equal or not potential_equal:
            result["comparison"] = "different_hazard_mask"
        elif not explicit_equal:
            result["comparison"] = "potential_write_projection"
        else:
            result["comparison"] = "explicit_mask_match"
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("native", "peer", "report"):
        parser.add_argument("--" + name, type=pathlib.Path, required=True)
    args = parser.parse_args()
    for path in (args.native, args.peer):
        if path.stat().st_size > 128 * 1024 * 1024:
            raise ValueError("input too large")
    native, peer = load(args.native), load(args.peer)
    if native.keys() != peer.keys():
        raise ValueError("different word sets")
    rows = [compare(row, peer[word]) for word, row in native.items()]
    counts = collections.Counter(row["comparison"] for row in rows)
    groups = collections.Counter((row["mnemonic"] or "-", row["comparison"]) for row in rows)
    report = {"schema": "zword-gpr-hazard-observations-v1",
              "peer_revision": "13399e63690f8a15fdede1657a841b2aa420dcf6",
              "input_sha256": {name: hashlib.sha256(getattr(args, name).read_bytes()).hexdigest()
                               for name in ("native", "peer")},
              "words": len(rows), "relations": dict(counts),
              "by_mnemonic": [{"mnemonic": name, "relation": relation, "count": count}
                              for (name, relation), count in sorted(groups.items())], "rows": rows}
    args.report.write_text(json.dumps(report, sort_keys=True, separators=(",", ":")) + "\n", encoding="utf-8")
    print(json.dumps(dict(counts), sort_keys=True))


if __name__ == "__main__":
    main()
