"""Compare complete raw-word streams; no majority-vote legality oracle."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

WORD = re.compile(r"[0-9a-f]{8}")
HEX = re.compile(r"(?:[0-9a-f]{2})*")

# Only explicit identity aggregates, never generic punctuation stripping.
def aggregate(name):
    if name in {"sync.p", "sync.l", "sync_p", "sync_l"}:
        return "sync"
    for base in ("qmfc2", "qmtc2", "cfc2", "ctc2"):
        if name in {base + ".i", base + ".ni", base + "_i", base + "_ni"}:
            return base
    if name in {"pmfhl.lw", "pmfhl.uw", "pmfhl.slw", "pmfhl.lh", "pmfhl.sh"}:
        return "pmfhl"
    if name == "pmthl.lw":
        return "pmthl"
    for base in ("vilwr", "viswr"):
        if name in {base + "." + lane for lane in "xyzw"}:
            return base
    return name

def load(path, native):
    result = {}
    for line in path.read_text(encoding="ascii").splitlines():
        cols = line.split("\t")
        if len(cols) != (6 if native else 5):
            raise ValueError(f"{path}: malformed row: {line!r}")
        word = cols[0]
        if not WORD.fullmatch(word) or word in result:
            raise ValueError(f"{path}: invalid/duplicate word {word!r}")
        if native:
            identity, name, status, primary, vi = cols[1:]
            if status not in {"0", "1", "2"} or primary not in {"0", "1", "2"} or vi not in {"0", "1", "2"}:
                raise ValueError("invalid native status")
            if (identity == "-") != (name == "-") or (name == "-") != (status == "0"):
                raise ValueError("invalid native identity")
            result[word] = dict(identity=identity, name=name, status=int(status),
                                primary=int(primary), vi=int(vi))
        else:
            implemented, valid, name, rendering = cols[1:]
            if implemented not in {"0", "1"} or valid not in {"0", "1"} or not HEX.fullmatch(rendering):
                raise ValueError("invalid peer fields")
            if (name == "-") != (implemented == "0") or not name or (valid == "1" and implemented == "0"):
                raise ValueError("invalid peer identity")
            result[word] = dict(name=name, implemented=implemented == "1",
                                valid=valid == "1", rendering=bytes.fromhex(rendering).decode("ascii"))
    if not result or len(result) > 65536:
        raise ValueError("empty or excessive stream")
    return result

def compare(native, peer):
    if native.keys() != peer.keys():
        raise ValueError("missing or extra peer words")
    for word, name in {"00221820": "add", "00851821": "addu"}.items():
        if word not in native or native[word]["name"] != name or peer[word]["name"] != name or not peer[word]["valid"]:
            raise ValueError(f"positive control failed: {word}")
    counts = Counter()
    validity = Counter()
    differences = []
    for word in sorted(native):
        n, p = native[word], peer[word]
        if n["name"] == "-" and not p["implemented"]:
            relation = "neither"
        elif n["name"] == "-":
            relation = "peer_only"
        elif not p["implemented"]:
            relation = "native_only"
        elif n["name"] == p["name"]:
            relation = "exact_name"
        elif aggregate(n["name"]) == aggregate(p["name"]):
            relation = "explicit_aggregate"
        else:
            relation = "different_name"
        counts[relation] += 1
        validity[f"native_support_{n['status']}_primary_{n['primary']}_vi_{n['vi']}_peer_valid_{int(p['valid'])}"] += 1
        if relation not in {"neither", "exact_name", "explicit_aggregate"} or (n["name"] != "-" and not p["valid"]):
            differences.append(dict(word=word, relation=relation, native=n, peer=p))
    return dict(words=len(native), native_leaves=len({n["identity"] for n in native.values()} - {"-"}),
                selector_relations=dict(counts), validity_cross_tab=dict(validity),
                differences=differences)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--native", type=Path, required=True)
    p.add_argument("--peer", type=Path, required=True)
    p.add_argument("--report", type=Path, required=True)
    args = p.parse_args()
    report = compare(load(args.native, True), load(args.peer, False))
    args.report.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "differences"}, sort_keys=True))
    print("Retained difference rows:", len(report["differences"]))

if __name__ == "__main__":
    main()
