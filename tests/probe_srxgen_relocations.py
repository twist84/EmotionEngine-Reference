"""Execute exact SRXGEN fixlocation_an_rel and ERX low-order controls."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess

from probe_erx_relocations import (candidate, execute, fixtures, load_peer,
                                   make_case, sha, word_bytes)

PIN = "50896537637a35f7df44585803bbbc5026e65b23"
FILES = {
    "srxgen.c": "8bb6fa04740ad1f08a864d61b2a65ad8686649d1",
    "srxfixup_internal.h": "90f05bc43f90b1d405fad21132b13e50dd9cd3b0",
}


def isolate(root, temp):
    if subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"],
                               text=True).strip() != PIN:
        raise ValueError("wrong SDK pin")
    source_dir = root / "tools/srxfixup/src"
    identities = {}
    for name, expected in FILES.items():
        raw = (source_dir / name).read_bytes()
        blob = hashlib.sha1(b"blob " + str(len(raw)).encode() + b"\0" + raw).hexdigest()
        if blob != expected:
            raise ValueError("wrong SDK blob")
        identities[name] = {"blob": blob, "sha256": sha(raw)}
    source = (source_dir / "srxgen.c").read_text()
    match = re.search(r"(?m)^static void fixlocation_an_rel\([^\n]+\)\n\{[\s\S]+?^\}", source)
    if match is None or source.count(match.group()) != 1:
        raise ValueError("could not uniquely isolate the exact body")
    body = match.group()
    (temp / "srxgen_isolated.inc").write_text(body + "\n")
    compiler = ["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                "-fno-strict-aliasing", "-O2", "-I", str(source_dir),
                "-I", str(temp)]
    exe = temp / "srxgen-probe"
    subprocess.run(compiler + [str(Path(__file__).with_name("srxgen_probe.c")),
                               "-o", str(exe)], check=True)
    return exe, {"revision": PIN, "files": identities,
                 "body_lines": [source[:match.start()].count("\n") + 1,
                                source[:match.end()].count("\n") + 1],
                 "body_sha256": sha(body.encode()),
                 "binary_sha256": sha(exe.read_bytes()),
                 "compiler": subprocess.check_output(["cc", "--version"], text=True),
                 "flags": compiler[1:6]}


def order_cases():
    for name, ops in (("signed_only", [0x25080000]),
                      ("ori_only", [0x35080000]),
                      ("signed_then_ori", [0x25080000, 0x35090000]),
                      ("ori_then_signed", [0x35080000, 0x25290000])):
        for base in (0, 1, 0x7fff, 0x10000, 0xffff0000):
            for addend in (0, 0x7fff, 0x8000, 0xffff8000, 0xffffffff):
                words = [0x3c080000] + [op | (addend & 0xffff) for op in ops]
                lows = list(range(1, len(words)))
                rel = [(0, 250), (addend, 251)] + [(i * 4, 6) for i in lows]
                yield make_case(name, base, words, rel, [([0], addend, lows)])


def invoke(exe, case):
    # Only explicit, valid, disjoint, bounded input from original fixtures.
    words = [w[0] for w in struct.iter_unpack("<I", case["image"])]
    records = list(struct.iter_unpack("<II", case["rel"]))
    if case["groups"] is None:
        raise ValueError("unjudged input cannot execute in native adapter")
    fields = [f'{case["base"]:08x}', str(len(words)), str(len(records))]
    fields += [f"{w:08x}" for w in words]
    fields += [f"{v:08x}" for r in records for v in r]
    run = subprocess.run([str(exe)], input=" ".join(fields)+"\n",
                         text=True, capture_output=True, timeout=2, check=True)
    lines = run.stdout.splitlines()
    if len(lines) != len(words) or any(not re.fullmatch("[0-9a-f]{8}", x) for x in lines):
        raise ValueError("unexpected native output")
    return word_bytes([int(x, 16) for x in lines])


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--sdk", type=Path, required=True)
    p.add_argument("--peer", type=Path, required=True)
    p.add_argument("--temp", type=Path, required=True)
    p.add_argument("--output", type=Path, required=True)
    args = p.parse_args()
    args.temp.mkdir(parents=True, exist_ok=True)
    exe, sdk = isolate(args.sdk, args.temp)
    peer, peer_identity = load_peer(args.peer)
    original = [c for c in fixtures() if c["groups"] is not None]
    added = list(order_cases())
    if len(original) != 151 or len(added) != 100:
        raise ValueError("fixture count")
    rows = []
    for i, case in enumerate(original + added):
        row = execute(peer, case, i)
        observed = invoke(exe, case)
        expected = candidate(case)
        row["scope"] = "replayed" if i < len(original) else "new_order"
        row["srxgen_hex"] = observed.hex()
        row["srxgen_different_word_indices"] = [
            j for j in range(len(observed)//4)
            if observed[4*j:4*j+4] != expected[4*j:4*j+4]]
        rows.append(row)
    if rows[0]["srxgen_different_word_indices"]:
        raise ValueError("zero control failed")
    summary = {}
    for scope in ("replayed", "new_order"):
        subset = [r for r in rows if r["scope"] == scope]
        summary[scope] = {"cases": len(subset),
                          "srxgen_different": sum(bool(r["srxgen_different_word_indices"]) for r in subset),
                          "erx_different": sum(bool(r["different_word_indices"]) for r in subset)}
    report = {"schema_version": 1, "sdk": sdk, "peer": peer_identity,
              "reference_revision": subprocess.check_output(
                  ["git", "rev-parse", "HEAD"], text=True).strip(),
              "adapter_sha256": sha(Path(__file__).read_bytes()),
              "c_adapter_sha256": sha(Path(__file__).with_name("srxgen_probe.c").read_bytes()),
              "summary": summary, "rows": rows}
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output/"report.json").write_text(json.dumps(report, indent=2)+"\n")
    print(json.dumps(summary))


if __name__ == "__main__":
    main()
