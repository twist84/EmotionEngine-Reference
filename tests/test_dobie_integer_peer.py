"""Capture original scalar/MMI cases from an isolated DobieStation interpreter."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

from test_integer_exact_oracle import M64, general, byte_exhaustive, case
from test_qemu_r5900_peer import corpus
from test_peer_oracle_import import (group, source, hardware, native_integer, MISSING, word,
                                     qemu_import, revision as read_revision)

PIN = "68dd073e751960fd01c839ac34ce6e056d70024a"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def batches():
    yield "general", list(general())
    yield "exhaustive_byte", list(byte_exhaustive())
    yield "qemu_overlap", [case(n,((op>>21)&31,(op>>16)&31,(op>>11)&31),
                              tuple(v&M64 for v in regs)) for n,op,regs,_ in corpus()]


def payload(rows):
    return "".join(" ".join(f"{v:016x}" for v in
                   [opcode, *(limb for reg in regs for limb in (reg&M64,reg>>64))])+"\n"
                   for _,opcode,regs,_ in rows).encode("ascii")


def decode(data,count):
    rows = data.decode("ascii").splitlines()
    if len(rows) != count:
        raise ValueError("wrong capture extent")
    result = []
    for i,row in enumerate(rows):
        f = row.split()
        if len(f) != 4 or any(not re.fullmatch(f"[0-9a-f]{{{n}}}",v)
                              for n,v in zip((8,16,16,8),f,strict=True)):
            raise ValueError("invalid row")
        ordinal,low,high,changed = map(lambda v:int(v,16),f)
        if ordinal != i:
            raise ValueError("invalid ordinal")
        result.append((low | (high<<64),changed))
    return result


def self_test():
    good = b"00000000 0000000000000001 0000000000000002 00000000\n"
    assert decode(good,1)==[(1|(2<<64),0)]
    for bad in (b"",good+good,good[:-12],good.replace(b"00000000",b"00000001",1)):
        try:
            decode(bad,1)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted malformed capture")


def capture(peer,out,revision):
    out.mkdir(parents=True,exist_ok=True)
    report={"schema":"original-dobie-integer-v1","peer_revision":PIN,
            "reference_revision":revision,"peer_lineage":"dobiestation",
            "binary_sha256":sha(peer.read_bytes()),"execution_mode":"direct encoded GPR interpreter dispatch",
            "batches":[]}
    for name,rows in batches():
        fixture=payload(rows)
        (out/(name+".stdin")).write_bytes(fixture)
        run=subprocess.run([peer],input=fixture,capture_output=True,timeout=120)
        (out/(name+".stdout")).write_bytes(run.stdout)
        (out/(name+".stderr")).write_bytes(run.stderr)
        assert run.returncode==0,(name,run.returncode,run.stderr)
        actual=decode(run.stdout,len(rows))
        differing=[{"ordinal":i,"operation":r[0],"word":f"{r[1]:08x}",
                    "expected":f"{r[3]:032x}","observed":f"{v:032x}",
                    "changed_other_gprs":f"{mask:08x}"}
                   for i,(r,(v,mask)) in enumerate(zip(rows,actual,strict=True))
                   if r[3]!=v or mask]
        report["batches"].append({"name":name,"cases":len(rows),
            "fixture_sha256":sha(fixture),"stdout_sha256":sha(run.stdout),
            "differences":differing})
        print(name,len(rows),"cases",len(differing),"differing")
    (out/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    for bad in (b"",b"0000000000000021\n",
                b"0000000000000020 "+b"0000000000000000 "*6+b"\n",
                b"0000000000000061 "+b"0000000000000000 "*6+b"\n"):
        p=subprocess.run([peer],input=bad,capture_output=True,timeout=10)
        assert p.returncode!=0 and not p.stdout


def compare(probe,integer,root,revision,output,qemu_capture=None):
    report=json.loads((root/"report.json").read_text(encoding="utf-8"))
    assert report["schema"]=="original-dobie-integer-v1" and report["peer_revision"]==PIN
    capture_revision=read_revision(root.parent/"reference-revision.txt")
    assert report["reference_revision"]==capture_revision
    assert read_revision(root.parent/"source-revision.txt")==PIN
    assert (root.parent/"post-build.diff").read_bytes()==b""
    assert report["peer_lineage"]=="dobiestation"
    assert re.fullmatch("[0-9a-f]{64}",report["binary_sha256"])
    sources=[source(1,1,"independent_mathematical_projection",revision=revision),
             source(2,1,"native_reference",revision=revision,binary_sha256=sha(Path(integer).read_bytes())),
             source(6,4,"dobiestation",revision=PIN,binary_sha256=report["binary_sha256"],
                    mode=report["execution_mode"]),hardware()]
    result={"schema":"original-dobie-multi-oracle-v1","revision":revision,"sources":sources,
            "capture_revision":capture_revision,"report_sha256":sha((root/"report.json").read_bytes()),
            "comparator_sha256":sha(Path(probe).read_bytes()),"partitions":[]}
    for domain,((name,rows),metadata) in enumerate(zip(batches(),report["batches"],strict=True),30):
        assert metadata["name"]==name and metadata["cases"]==len(rows)
        fixture=payload(rows)
        raw=(root/(name+".stdout")).read_bytes()
        assert (root/(name+".stdin")).read_bytes()==fixture
        assert metadata["fixture_sha256"]==sha(fixture) and metadata["stdout_sha256"]==sha(raw)
        actual=decode(raw,len(rows))
        differing=[{"ordinal":i,"operation":r[0],"word":f"{r[1]:08x}",
                    "expected":f"{r[3]:032x}","observed":f"{v:032x}",
                    "changed_other_gprs":f"{mask:08x}"}
                   for i,(r,(v,mask)) in enumerate(zip(rows,actual,strict=True))
                   if r[3]!=v or mask]
        assert metadata["differences"]==differing
        native=native_integer(integer,rows)
        # Split by opcode family to stay inside the comparator's aggregate record bound.
        indices={}
        for i,r in enumerate(rows):
            indices.setdefault(r[0],[]).append(i)
        for field,(op,ids) in enumerate(indices.items()):
            part=group(probe,name+"_"+op,domain,field,sources,
                [(word(rows[i][3],16),word(native[i],16),word(actual[i][0],16),MISSING) for i in ids])
            part["capture_ordinals"]=ids
            part["changed_other_gprs"]=[{"ordinal":i,"mask":f"{actual[i][1]:08x}"}
                                         for i in ids if actual[i][1]]
            part["fixture_sha256"]=sha(fixture)
            part["stdout_sha256"]=sha(raw)
            result["partitions"].append(part)
    if qemu_capture is not None:
        # Validate original QEMU metadata, fixture identities and observations.
        other=qemu_import(probe,integer,qemu_capture,revision)
        qpart=other["partitions"][0]
        assert name=="qemu_overlap" and qpart["name"]=="r5900_scalar_low64"
        assert qpart["cases"]==len(rows)
        shared_sources=qpart["sources"][:-1]+[sources[2],hardware()]
        auto=(qemu_capture/"matched/scalar-auto.stdout").read_bytes()
        explicit=(qemu_capture/"matched/scalar-explicit.stdout").read_bytes()
        combined=group(probe,"common_scalar_low64",40,0,shared_sources,
            [(word(r[3]&M64,8),word(n&M64,8),auto[i*8:i*8+8],
              explicit[i*8:i*8+8],word(a[0]&M64,8),MISSING)
             for i,(r,n,a) in enumerate(zip(rows,native,actual,strict=True))])
        combined["scope"]="same scalar instruction and input low64 limbs, destination low64 only; different execution modes"
        combined["qemu_capture_revision"]=other["capture_revision"]
        combined["dobie_capture_revision"]=capture_revision
        combined["dobie_fixture_sha256"]=sha(fixture)
        combined["dobie_stdout_sha256"]=sha(raw)
        combined["qemu_report_sha256"]=other["report_sha256"]
        combined["qemu_provenance"]=other["provenance"]
        combined["lineage_note"]="QEMU modes share lineage; distinct peer projects, not proof of independent code ancestry"
        result["partitions"].append(combined)
    output.write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    print("native grouped",len(result["partitions"]),"partitions; actual disagreements retained")


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--peer",type=Path)
    p.add_argument("--probe")
    p.add_argument("--integer")
    p.add_argument("--capture",type=Path,required=True)
    p.add_argument("--revision",required=True)
    p.add_argument("--output",type=Path)
    p.add_argument("--qemu-capture",type=Path)
    args=p.parse_args()
    assert re.fullmatch("[0-9a-f]{40}",args.revision)
    self_test()
    if args.peer:
        capture(args.peer.resolve(),args.capture,args.revision)
    else:
        assert args.probe and args.integer and args.output
        compare(args.probe,args.integer,args.capture,args.revision,args.output,args.qemu_capture)


if __name__=="__main__":
    main()
