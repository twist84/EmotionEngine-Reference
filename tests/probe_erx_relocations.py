"""Bounded synthetic execution of pinned ERX prelinker relocation methods.

The peer is a title-specific offline prelinker, not a Sony runtime loader.
No upstream source is written to the evidence directory.
"""
import argparse
import ast
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct
import subprocess

PIN = "88d0e29cf0272bffe5d0e849a9c6937e44d40c68"
BLOB = "3a53030a3e282ecfe145231eb500ee50e4a36629"
SOURCE = "erx/erx_prelink.py"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def load_peer(root):
    revision = subprocess.check_output(
        ["git", "-C", str(root), "rev-parse", "HEAD"], text=True).strip()
    if revision != PIN:
        raise ValueError("wrong peer revision")
    source = (root / SOURCE).read_bytes()
    blob = hashlib.sha1(b"blob " + str(len(source)).encode() + b"\0" + source).hexdigest()
    if blob != BLOB:
        raise ValueError("wrong source blob")
    module = ast.parse(source, filename=SOURCE)
    helpers = [n for n in module.body if isinstance(n, ast.FunctionDef)
               and n.name in {"u32", "su16"}]
    classes = [n for n in module.body if isinstance(n, ast.ClassDef)
               and n.name == "ErxModule"]
    if len(helpers) != 2 or len(classes) != 1:
        raise ValueError("unexpected peer declarations")
    methods = [n for n in classes[0].body if isinstance(n, ast.FunctionDef)
               and n.name in {"_apply_relocs", "_patch_hl"}]
    if len(methods) != 2:
        raise ValueError("unexpected peer methods")
    names = {"R_MIPS_32", "R_MIPS_26", "R_MIPS_HI16", "R_MIPS_LO16",
             "T_CUSTOM_HI", "T_CUSTOM_SYM"}
    constants = [n for n in module.body if isinstance(n, ast.Assign)
                 and all(isinstance(t, ast.Tuple)
                         and all(isinstance(x, ast.Name) and x.id in names
                                 for x in t.elts) for t in n.targets)]
    if len(constants) != 2:
        raise ValueError("unexpected peer constants")
    # Compile original AST nodes without editing the method bodies.
    cls = classes[0]
    cls.body = methods
    scope = {"struct": struct}
    unit = ast.Module(body=constants + helpers + [cls], type_ignores=[])
    exec(compile(unit, SOURCE, "exec"), scope)
    coordinates = {n.name: [n.lineno, n.end_lineno] for n in helpers + methods}
    return scope["ErxModule"], {"revision": revision, "blob": blob,
                               "sha256": sha(source), "coordinates": coordinates}


def word_bytes(words):
    return struct.pack("<" + "I" * len(words), *words)


def make_case(name, base, words, records, groups=None, tail=b"", extent=None):
    return {"name": name, "base": base, "image": word_bytes(words),
            "rel": b"".join(struct.pack("<II", *r) for r in records) + tail,
            "groups": groups, "extent": extent}


def fixtures():
    # Word indices are explicit original fixture coordinates, not recovered
    # from the peer. All chains in this matrix are aligned, finite and disjoint.
    for name, sites in (("single", [0]), ("forward", [0, 2, 4]),
                        ("backward", [4, 2, 0])):
        for opcode in (0x25080000, 0x35080000):
            for base in (0, 1, 0x7fff, 0x10000, 0xffff0000):
                for addend in (0, 0x7fff, 0x8000, 0xffff8000, 0xffffffff):
                    words = [0x11223344] * 8
                    for i, site in enumerate(sites):
                        link = sites[i + 1] - site if i + 1 < len(sites) else 0
                        words[site] = (0x3c080000 + (site << 16)) | (link & 0xffff)
                    words[6] = opcode | (addend & 0xffff)
                    words[7] = 0x25090000 | (addend & 0xffff)
                    records = [(sites[0] * 4, 250), (addend, 251), (24, 6), (28, 6)]
                    yield make_case(name, base, words, records,
                                    [(sites, addend, [6, 7])])
    words = [0x3c080000, 0x25087fff, 0x3c090000, 0x25298000]
    records = [(0, 250), (0x7fff, 251), (4, 6),
               (8, 250), (0x8000, 251), (12, 6)]
    yield make_case("two_disjoint_groups", 1, words, records,
                    [([0], 0x7fff, [1]), ([2], 0x8000, [3])])
    yield make_case("duplicate_high", 1, words, records + [(0, 250), (3, 251), (12, 6)])
    yield make_case("duplicate_low", 1, words, records + [(4, 6)])
    yield make_case("missing_low", 1, words, records[:2])
    yield make_case("missing_addend", 1, words, [(0, 250), (4, 6)])
    yield make_case("orphan_low", 1, words, [(4, 6)])
    yield make_case("different_raw_symbol", 1, words, [(0, 250), (0x7fff, 507), (4, 262)])
    yield make_case("out_of_image_high", 1, words, [(16, 250), (0, 251), (4, 6)])
    yield make_case("partial_low", 1, words, [(0, 250), (0, 251), (14, 6)])
    yield make_case("unaligned_low", 1, words, [(0, 250), (0, 251), (5, 6)])
    yield make_case("partial_record_tail", 1, words, records, tail=b"\x01")
    yield make_case("truncated_relocation_extent", 1, words, records, extent=56)


def candidate(case):
    # Independent bounded source-model projection, not execution of srxgen.
    # The original high chain is immutable and low words use additive
    # base relocation. Do not judge malformed/conflicting cases by this model.
    if case["groups"] is None:
        return None
    data = bytearray(case["image"])
    for sites, addend, lows in case["groups"]:
        high = ((case["base"] + addend + 0x8000) >> 16) & 0xffff
        for site in sites:
            old = struct.unpack_from("<I", data, site * 4)[0]
            struct.pack_into("<I", data, site * 4, (old & 0xffff0000) | high)
        for site in lows:
            old = struct.unpack_from("<I", data, site * 4)[0]
            low = (old + case["base"]) & 0xffff
            struct.pack_into("<I", data, site * 4, (old & 0xffff0000) | low)
    return bytes(data)


def execute(peer, case, ordinal):
    module = peer()
    module.d = case["rel"]
    module.sh_list = [{"nm": ".rel.data", "off": 0,
                       "size": len(module.d) if case["extent"] is None else case["extent"]}]
    module.img_size = len(case["image"])
    module.reloc_counts = Counter()
    module.anomalies = []
    image = bytearray(case["image"])
    error = None
    try:
        module._apply_relocs(image, case["base"])
    except (struct.error, IndexError, ValueError) as exc:
        error = {"type": type(exc).__name__, "message": str(exc)}
    expected = candidate(case)
    if expected is not None and (error is not None or len(image) != len(expected)):
        raise ValueError("valid fixture failed to complete")
    differences = None if expected is None else [
        i for i in range(len(expected) // 4)
        if image[4*i:4*i+4] != expected[4*i:4*i+4]]
    return {"ordinal": ordinal, "name": case["name"], "base": case["base"],
            "image_hex": case["image"].hex(), "rel_hex": case["rel"].hex(),
            "rel_extent": module.sh_list[0]["size"], "groups": case["groups"],
            "peer_hex": image.hex(), "candidate_hex": None if expected is None else expected.hex(),
            "different_word_indices": differences, "error": error,
            "anomalies": module.anomalies, "reloc_counts": dict(module.reloc_counts)}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--peer", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    peer, identity = load_peer(args.peer)
    cases = list(fixtures())
    rows = [execute(peer, case, i) for i, case in enumerate(cases)]
    judged = [r for r in rows if r["different_word_indices"] is not None]
    if len(rows) != 162 or len(judged) != 151:
        raise ValueError("fixture extent mismatch")
    if rows[0]["different_word_indices"] or rows[0]["error"]:
        raise ValueError("single zero-addend control failed")
    report = {"schema_version": 1, "peer": identity,
              "reference_revision": subprocess.check_output(
                  ["git", "rev-parse", "HEAD"], text=True).strip(),
              "adapter_sha256": sha(Path(__file__).read_bytes()),
              "case_count": len(rows), "judged": len(judged),
              "different_cases": sum(bool(r["different_word_indices"]) for r in judged),
              "different_words": sum(len(r["different_word_indices"]) for r in judged),
              "unjudged": len(rows)-len(judged), "rows": rows}
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n",
                                             encoding="utf-8")
    print(json.dumps({k: v for k, v in report.items() if k != "rows"}))


if __name__ == "__main__":
    main()
