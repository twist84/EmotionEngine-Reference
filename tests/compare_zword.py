"""Compare original native and actual pinned peer observations; no accuracy score."""
import argparse
import collections
import json
import pathlib

MAX_WORDS = 65536


def load(path):
    rows = {}
    with path.open(encoding="utf-8") as stream:
        for line in stream:
            row = json.loads(line)
            word = row["word"]
            if type(word) is not int or not 0 <= word <= 0xffffffff:
                raise ValueError("invalid word")
            if word in rows or len(rows) >= MAX_WORDS:
                raise ValueError("duplicate or excessive word set")
            rows[word] = row
    if not rows or list(rows) != sorted(rows):
        raise ValueError("empty or unsorted word set")
    return rows


def classify(native, peer):
    name = native["instruction"]["mnemonic"]
    observed = peer["observed"]
    if name is None or observed is None:
        if name is None and observed is None:
            return "neither"
        return "peer_only" if name is None else "native_only"
    spelling = observed["text"].split(maxsplit=1)[0]
    if name == spelling:
        return "exact"
    if native["word"] == 0 and name == "sll" and spelling == "nop":
        return "explicit_alias"
    if name == "sync" and spelling == "sync.p":
        return "explicit_alias"
    if name == "pmfhl" and spelling in {"pmfhl.lw", "pmfhl.uw", "pmfhl.slw", "pmfhl.lh", "pmfhl.sh"}:
        return "explicit_alias"
    if name == "pmthl" and spelling == "pmthl.lw":
        return "explicit_alias"
    if name in {"qmfc2", "qmtc2", "cfc2", "ctc2"} and spelling == name + ".i":
        return "explicit_alias"
    if native["instruction"]["domain"] == "cop2_macro":
        if spelling.startswith(name + ".") and spelling[len(name) + 1:] in {
                "x", "y", "z", "w", "xy", "xz", "xw", "yz", "yw", "zw",
                "xyz", "xyw", "xzw", "yzw", "xyzw"}:
            return "explicit_alias"
    # Only the scoped COP1 spelling normalization, not general underscore substitution.
    aliases = {"cvt_w": "trunc.w.s", "cvt_s": "cvt.s.w"}
    if name in aliases and spelling == aliases[name]:
        return "explicit_alias"
    if name in {"add_s", "sub_s", "mul_s", "div_s", "sqrt_s", "abs_s", "mov_s", "neg_s",
                "rsqrt_s", "adda_s", "suba_s", "mula_s", "madd_s", "msub_s",
                "madda_s", "msuba_s", "max_s", "min_s", "c_f_s", "c_eq_s", "c_lt_s", "c_le_s"}:
        if spelling == name.replace("_", "."):
            return "explicit_alias"
    return "different"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--native", type=pathlib.Path, required=True)
    parser.add_argument("--peer", type=pathlib.Path, required=True)
    parser.add_argument("--report", type=pathlib.Path, required=True)
    args = parser.parse_args()
    native, peer = load(args.native), load(args.peer)
    if native.keys() != peer.keys():
        raise ValueError("word sets differ")
    for word in (0x00221820, 0x00851821):
        if classify(native[word], peer[word]) != "exact":
            raise ValueError("positive control failed")
    counts = collections.Counter()
    groups = collections.Counter()
    differences = []
    for word, row in native.items():
        other = peer[word]
        if row["instruction"]["raw"] != word:
            raise ValueError("native raw mismatch")
        relation = classify(row, other)
        counts[relation] += 1
        groups[(row["instruction"]["mnemonic"] or "-", relation)] += 1
        if relation not in {"exact", "neither"}:
            differences.append({"word": word, "relation": relation,
                                "native": row, "peer": other})
    directed = []
    for word in (0x4a00d839, 0x4a001839, 0x4a0303bd, 0x4a2303bd,
                 0x4a0003bf, 0x0418ffff, 0x0419ffff):
        directed.append({"word": word, "native": native[word], "peer": peer[word]})
    report = {"schema": "zword-decoder-observations-v1",
              "peer_revision": "13399e63690f8a15fdede1657a841b2aa420dcf6",
              "pc": 0x00100000, "words": len(native), "relations": dict(sorted(counts.items())),
              "by_native_mnemonic": [{"mnemonic": name, "relation": relation, "count": count}
                                     for (name, relation), count in sorted(groups.items())],
              "directed": directed, "differences": differences}
    args.report.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps({"words": len(native), "relations": report["relations"]}, sort_keys=True))


if __name__ == "__main__":
    main()
