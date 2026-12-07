"""Original Iris single-step captures using the established integer corpus."""
import argparse
import json
from pathlib import Path
import re
import subprocess

from test_dobie_integer_peer import batches, payload, decode, self_test
from test_peer_oracle_import import (sha, group, source, hardware, native_integer, MISSING,
                                     word, revision as read_revision)

PIN = "90dae6afaa055444bdf89fa04f14cffafc271f9f"


def differences(rows, actual):
    return [{"ordinal":i,"operation":r[0],"word":f"{r[1]:08x}",
             "expected":f"{r[3]:032x}","observed":f"{v:032x}",
             "changed_other_gprs":f"{mask:08x}"}
            for i,(r,(v,mask)) in enumerate(zip(rows,actual,strict=True))
            if r[3]!=v or mask]


def capture(peer,out,revision):
    out.mkdir(parents=True,exist_ok=True)
    report={"schema":"original-iris-integer-v1","peer_revision":PIN,
            "reference_revision":revision,"peer_lineage":"iris",
            "binary_sha256":sha(peer.read_bytes()),"execution_mode":"cached core ee_step, synthetic fetch bus",
            "fetch_pc":"80001000","physical_fetch_address":"00001000",
            "expected_end_pc":"80001004","batches":[]}
    for name,rows in batches():
        fixture=payload(rows)
        (out/(name+".stdin")).write_bytes(fixture)
        run=subprocess.run([peer],input=fixture,capture_output=True,timeout=120)
        (out/(name+".stdout")).write_bytes(run.stdout)
        (out/(name+".stderr")).write_bytes(run.stderr)
        assert run.returncode==0,(name,run.returncode,run.stderr)
        actual=decode(run.stdout,len(rows))
        differing=differences(rows,actual)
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


def compare(probe,integer,root,revision,output):
    report=json.loads((root/"report.json").read_text(encoding="utf-8"))
    assert report["schema"]=="original-iris-integer-v1" and report["peer_revision"]==PIN
    capture_revision=read_revision(root.parent/"reference-revision.txt")
    assert report["reference_revision"]==capture_revision
    assert read_revision(root.parent/"source-revision.txt")==PIN
    assert (root.parent/"post-build.diff").read_bytes()==b""
    assert report["peer_lineage"]=="iris"
    assert re.fullmatch("[0-9a-f]{64}",report["binary_sha256"])
    assert (report["fetch_pc"],report["physical_fetch_address"],report["expected_end_pc"])==(
        "80001000","00001000","80001004")
    sources=[source(1,1,"independent_mathematical_projection",revision=revision),
             source(2,1,"native_reference",revision=revision,binary_sha256=sha(Path(integer).read_bytes())),
             source(7,5,"iris",revision=PIN,binary_sha256=report["binary_sha256"],
                    mode=report["execution_mode"]),hardware()]
    result={"schema":"original-iris-multi-oracle-v1","revision":revision,"sources":sources,
            "capture_revision":capture_revision,"report_sha256":sha((root/"report.json").read_bytes()),
            "comparator_sha256":sha(Path(probe).read_bytes()),"partitions":[]}
    for domain,((name,rows),metadata) in enumerate(zip(batches(),report["batches"],strict=True),60):
        assert metadata["name"]==name and metadata["cases"]==len(rows)
        fixture=payload(rows)
        raw=(root/(name+".stdout")).read_bytes()
        assert (root/(name+".stdin")).read_bytes()==fixture
        assert metadata["fixture_sha256"]==sha(fixture) and metadata["stdout_sha256"]==sha(raw)
        actual=decode(raw,len(rows))
        assert metadata["differences"]==differences(rows,actual)
        native=native_integer(integer,rows)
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
    args=p.parse_args()
    assert re.fullmatch("[0-9a-f]{40}",args.revision)
    self_test()
    if args.peer:
        capture(args.peer.resolve(),args.capture,args.revision)
    else:
        assert args.probe and args.integer and args.output
        compare(args.probe,args.integer,args.capture,args.revision,args.output)


if __name__=="__main__":
    main()
