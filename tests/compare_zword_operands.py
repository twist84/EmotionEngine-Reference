"""Offline operand observations from existing native JSONL and pinned Zword JSONL."""
import argparse
import collections
import hashlib
import json
import pathlib
import re

from compare_zword import classify, load

GPRS = "zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split()
PRODUCTS = {"mult", "multu", "mult1", "multu1", "madd", "maddu", "madd1", "maddu1"}
COP1_COMPARE = {"c_f", "c_eq", "c_lt", "c_le"}
TRANSFERS = {"qmfc2", "qmtc2", "cfc2", "ctc2"}
CONTEXT = ("vi_range", "operand_fields", "packed_shift_range", "fcr_index", "branch_link_source", "register_jump_source")


def number(token):
    if not re.fullmatch(r"-?(?:0x[0-9a-f]+|[0-9]+)", token):
        raise ValueError("not a number")
    return int(token, 16 if "0x" in token else 10)


def register(token, prefix):
    match = re.fullmatch(r"\$" + prefix + r"([0-9]+)([xyzw]*)", token)
    if not match or not 0 <= int(match[1]) < 32:
        raise ValueError("not a register")
    return int(match[1]), match[2]


def compare(row, other):
    ins, obs = row["instruction"], other["observed"]
    relation = classify(row, other)
    notes = []
    if obs is None or ins["mnemonic"] is None:
        return relation, notes
    if row["fixed_fields"] != 1:
        return "outside_or_unreviewed_fixed_fields", notes
    name = ins["mnemonic"]
    parts = obs["text"].lower().split(maxsplit=1)
    spelling = parts[0]
    tokens = [t.strip() for t in parts[1].split(",")] if len(parts) == 2 else []
    if relation == "different" and not (name in COP1_COMPARE and spelling == name.replace("_", ".") + ".s"):
        return "different_mnemonic", notes
    if relation != "exact":
        notes.append("mnemonic_rendering")
    operands = [o for o in ins["operands"] if not (ins["domain"] == "r5900" and o["kind"] == "control" and o["raw"] is None)]
    mask = ins["destination_mask"]
    lanes = "" if mask is None else "".join(c for i, c in enumerate("xyzw") if mask & (8 >> i))
    if mask is not None and spelling != name + ("." + lanes if lanes else ""):
        return "different_mask", notes
    if name == "vclipw" and spelling != "vclipw.xyz":
        return "different_mask", notes
    if name in TRANSFERS and spelling != name + (".i" if row["word"] & 1 else ""):
        return "different_interlock", notes
    if row["word"] == 0 and spelling == "nop" and not tokens:
        return "normalized_projection", notes + ["zero_nop"]
    if name == "sync" and not tokens and spelling in {"sync", "sync.p"}:
        tokens = ["16" if spelling == "sync.p" else "0"]
        notes.append("implicit_sync_type")
    if name == "pmfhl" and spelling in {"pmfhl.lw", "pmfhl.uw", "pmfhl.slw", "pmfhl.lh", "pmfhl.sh"}:
        tokens.append(str(["lw", "uw", "slw", "lh", "sh"].index(spelling.split(".")[1])))
        notes.append("suffix_layout")
    if name in PRODUCTS and len(tokens) == len(operands) - 1 and operands[0]["name"] == "rd" and operands[0]["raw"] == 0:
        tokens.insert(0, "$zero")
        notes.append("omitted_zero_destination")
    # Native memory operands are structured base then displacement, unlike assembly text.
    if len(operands) >= 2 and operands[-1]["name"] == "offset" and not operands[-1]["unit"] and operands[-2]["kind"] == "gpr" and tokens:
        match = re.fullmatch(r"([^()]+)\((\$[a-z0-9]+)\)", tokens[-1])
        if match:
            tokens[-1:] = [match[2], match[1]]
    if len(tokens) != len(operands):
        return "different_operand_count", notes
    for op, token in zip(operands, tokens):
        kind, raw = op["kind"], op["raw"]
        try:
            if kind == "gpr":
                if token not in ["$" + r for r in GPRS] + ["$s8"]:
                    raise ValueError("not a GPR")
                value = 30 if token == "$s8" else GPRS.index(token[1:])
            elif kind in {"cop0", "fcr"}:
                value, suffix = register(token, "")
                if suffix:
                    raise ValueError("unexpected suffix")
            elif kind in {"fpr", "vf", "vf_component", "vi", "vu_control"}:
                if kind == "vi" and op["address_update"]:
                    pattern = r"\((\$vi[0-9]+)\+\+\)" if op["address_update"] == "post_increment" else r"\(--(\$vi[0-9]+)\)"
                    match = re.fullmatch(pattern, token)
                    if not match:
                        return "different_address_update", notes
                    token = match[1]
                elif kind == "vi" and name in {"vilwr", "viswr"} and op["name"] == "is":
                    match = re.fullmatch(r"\((\$vi[0-9]+)\)", token)
                    if not match:
                        return "different_memory_base", notes
                    token = match[1]
                prefix = {"fpr": "f", "vf_component": "vf", "vu_control": "vi"}.get(kind, kind)
                value, suffix = register(token, prefix)
                expected = op["component"] or ("xyz" if name == "vclipw" and op["name"] == "fs" else lanes if kind == "vf" else "")
                if suffix != expected:
                    return "different_component_rendering", notes
                if kind == "vu_control" and value >= 16:
                    notes.append("high_control_rendered_vi")
            elif kind == "control":
                expected = "$" + op["name"] + (lanes if op["name"] == "acc" else "")
                if token != expected:
                    return "different_control_rendering", notes
                continue
            elif kind in {"signed_immediate", "unsigned_immediate"}:
                value = number(token)
                expected = op["immediate"]
                if op["unit"] == "4-byte word" and ins["target"] is not None:
                    expected = ins["target"]
                    if obs["target"] != expected:
                        return "different_observed_target", notes
                elif name == "vcallms" and op["unit"] == "8-byte instruction pair":
                    expected *= 8
                    notes.append("micro_byte_address")
                elif op["bias"] and value == raw:
                    value += op["bias"]
                    notes.append("encoded_shift_count")
                if value != expected:
                    if name in {"mtsab", "mtsah"} and value == raw - 65536 and raw >= 32768:
                        notes.append("signed_encoded_immediate")
                    else:
                        return "different_immediate", notes
                continue
            else:
                return "unsupported_operand_kind", notes
        except ValueError:
            return "unparsed_operand", notes
        if value != raw:
            return "different_register", notes
    return ("encoded_value_policy" if "signed_encoded_immediate" in notes else
            "normalized_projection" if notes else "numeric_match"), notes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("native", "peer", "report"):
        parser.add_argument("--" + arg, type=pathlib.Path, required=True)
    args = parser.parse_args()
    native, peer = load(args.native), load(args.peer)
    if native.keys() != peer.keys():
        raise ValueError("word sets differ")
    counts, groups, policies = collections.Counter(), collections.Counter(), collections.Counter()
    rows = []
    for word, row in native.items():
        if row["instruction"]["raw"] != word:
            raise ValueError("native raw mismatch")
        relation, notes = compare(row, peer[word])
        context = {key: row[key] for key in CONTEXT}
        counts[relation] += 1
        groups[(row["instruction"]["mnemonic"] or "-", relation)] += 1
        policies.update(notes)
        rows.append({"word": word, "relation": relation, "policies": notes, "fixed_fields": row["fixed_fields"],
                     "context": context, "support": row["instruction"]["support_status"],
                     "mnemonic_relation": classify(row, peer[word])})
    report = {"schema": "zword-operand-observations-v1", "peer_revision": "13399e63690f8a15fdede1657a841b2aa420dcf6",
              "input_sha256": {name: hashlib.sha256(getattr(args, name).read_bytes()).hexdigest() for name in ("native", "peer")},
              "words": len(rows), "relations": dict(counts),
              "policies": dict(policies), "by_mnemonic": [{"mnemonic": name, "relation": relation, "count": count}
              for (name, relation), count in sorted(groups.items())], "rows": rows}
    args.report.write_text(json.dumps(report, sort_keys=True, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"relations": report["relations"], "policies": report["policies"]}, sort_keys=True))


if __name__ == "__main__":
    main()
