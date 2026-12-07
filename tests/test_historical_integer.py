"""Reconcile pinned historical scalar/MMI transcripts with native execution.

Historical reported output, never a new console run. No upstream source or
transcript content is distributed with this script.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

from test_integer_exact_oracle import SCALAR, PACKED, M64, M128, case
from test_peer_oracle_import import group, source, hardware, native_integer, word, MISSING

PIN = "97469ffbed8631277b94e28d01dabd702aa97ef3"
SOURCES = {
    "README.md": "ac4d528cc60d5807e2e843fc5a53171e33496fe1",
    "tests/cpu/ee/shared.h": "0135e6df3c1136ce57599d95fd9ef1b597dd2d1b",
    "tests/cpu/ee/alu.cpp": "ad54c3ceabc9ccc8e684d8ca162c78fae9ce3811",
    "tests/cpu/ee/alu.expected": "7af0109db4749c742bc16658d3cd948ecd7d3a97",
    "tests/cpu/ee_simd/shared.h": "74974ee6eb9457c3f9b3f308d909936ba8d50901",
    "tests/cpu/ee_simd/arithmetic.cpp": "7e3d8d03759b4df59b1cace24546521e7f6ec4d4",
    "tests/cpu/ee_simd/arithmetic.expected": "a9605a0688e7a5f9ceefcd76cefe27c2a665ed7a",
    "tests/cpu/ee_simd/logic.cpp": "83e92ad2c4e65b8701b8b9a1963bf573ef995906",
    "tests/cpu/ee_simd/logic.expected": "707a5f5ba5e0b25b291f82ca789bb299a7187408",
}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def load(root):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(root), *args])
    assert git("rev-parse", "HEAD").decode("ascii").strip() == PIN
    files = {}
    for path, identity in SOURCES.items():
        data = git("show", f"HEAD:{path}")
        blob = hashlib.sha1(b"blob " + str(len(data)).encode("ascii") + b"\0" + data).hexdigest()
        assert blob == identity, (path, blob)
        files[path] = data.decode("ascii")
    return files


def constants(header):
    result = {}
    for name, fields in re.findall(r"\b(C_\w+)\[4\]\s*=\s*\{([^}]+)\}", header):
        parts = [int(value.strip(), 0) for value in fields.split(",")]
        assert len(parts) == 4 and all(0 <= value <= 0xffffffff for value in parts)
        assert name not in result
        result[name] = sum(value << (32*i) for i, value in enumerate(parts))
    return result


def rows(files):
    partitions = (
        ("tests/cpu/ee/alu.expected", "tests/cpu/ee/shared.h", SCALAR, False),
        ("tests/cpu/ee_simd/arithmetic.expected", "tests/cpu/ee_simd/shared.h",
         {n:v for n,v in PACKED.items() if n.startswith(("padd","psub"))}, True),
        ("tests/cpu/ee_simd/logic.expected", "tests/cpu/ee_simd/shared.h",
         {n:PACKED[n] for n in ("pand","por","pxor","pnor")}, True),
    )
    for path, header, ops, packed in partitions:
        table = constants(files[header])
        counts = {name: {"full128":0,"low64":0,"zero_readback":0} for name in ops}
        current = None
        for line_number, line in enumerate(files[path].splitlines(), 1):
            section = re.fullmatch(r"(\w+):", line)
            if section:
                current = section[1]
                continue
            if current not in ops or not line.startswith("  "):
                continue
            match = re.fullmatch(r"  (\w+) (.+): ((?:[0-9a-f]{8} ){3}[0-9a-f]{8})", line)
            assert match and match[1] == current, (path, line_number)
            name, inputs, raw = match.groups()
            recorded = int(raw.replace(" ", ""),16)
            if inputs == "-> $0":
                # Scalar transcript uses ORI to read $0 into a previously
                # initialized destination: only the low64 is meaningful.
                scope = "zero_readback"
                width = 16 if packed else 8
                regs = (table["C_GARBAGE1"],)*3
                entry = case(name,(1,2,0),regs)
            else:
                x,y = inputs.split(", ")
                named = x in table and y in table
                assert named or (re.fullmatch(r"-?\d+",x) and re.fullmatch(r"-?\d+",y))
                if named:
                    regs = (table[x],table[y],table["C_GARBAGE1"])
                    scope,width = "full128",16
                else:
                    # LUI/ORI sign extend low32; SIMD helper then copies
                    # low64 to high64. Scalar high64 is not initialized.
                    a,b = (int(v)&M64 for v in (x,y))
                    if packed:
                        a |= a<<64
                        b |= b<<64
                    previous = 0x1337 | (0x1337<<64) if packed else 0x1337
                    regs = (a,b,previous)
                    scope,width = ("full128",16) if packed else ("low64",8)
                entry = case(name,(1,2,3),regs)
            counts[name][scope] += 1
            yield (path,line_number,scope,width,entry,recorded)
        for name,c in counts.items():
            assert c == ({"full128":27,"low64":0,"zero_readback":1} if packed else
                         {"full128":12,"low64":7,"zero_readback":1}), (name,c)


def compare(probe, integer, root, revision, output):
    files = load(root)
    records = list(rows(files))
    assert len(records) == 816
    native = native_integer(integer,[r[4] for r in records])
    sources = [
        source(1,1,"independent_mathematical_projection",revision=revision),
        source(2,1,"native_reference",revision=revision,binary_sha256=sha(Path(integer).read_bytes())),
        source(10,7,"historical_ps2autotests",revision=PIN,
               evidence="historical/reported; published expected transcript; no new hardware run"),
        hardware()]
    result = {"schema":"original-historical-integer-reconciliation-v1",
              "reference_revision":revision,"historical_revision":PIN,
              "source_blobs":SOURCES,"comparator_sha256":sha(Path(probe).read_bytes()),
              "partitions":[]}
    summaries = {}
    for field,scope in enumerate(("low64","full128","zero_readback")):
        for width in (8,16):
            ids = [i for i,r in enumerate(records) if r[2]==scope and r[3]==width]
            if not ids:
                continue
            mask = M64 if width==8 else M128
            part = group(probe,f"{scope}_{width*8}",90,2*field+int(width==16),sources,
                         [(word(records[i][4][3]&mask,width),word(native[i]&mask,width),
                           word(records[i][5]&mask,width),MISSING) for i in ids])
            part["coordinates"] = [
                {"transcript":records[i][0],"line":records[i][1],
                 "operation":records[i][4][0],"raw_word":f"{records[i][4][1]:08x}"}
                for i in ids]
            result["partitions"].append(part)
            summaries[part["name"]] = [len(ids),len(part["differences"])]
    assert summaries == {"low64_64":[70,0],"full128_128":[714,0],
                         "zero_readback_64":[10,0],"zero_readback_128":[22,0]}, summaries
    result["summary"] = summaries
    output.write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    print("Historical scalar/MMI rows: 816/816, scoped by observed width; no new console run")


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--reference-root",type=Path,required=True)
    p.add_argument("--probe",required=True)
    p.add_argument("--integer",required=True)
    p.add_argument("--revision",required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    assert re.fullmatch("[0-9a-f]{40}",args.revision)
    compare(args.probe,args.integer,args.reference_root,args.revision,args.output)


if __name__=="__main__":
    main()
