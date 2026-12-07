"""Join verified DobieStation, Iris and QEMU captures without pooling coordinates."""
import argparse
import json
from pathlib import Path
import re
import tempfile

import test_dobie_integer_peer as dobie
import test_iris_integer_peer as iris
from test_peer_oracle_import import (group, hardware, native_integer, qemu_import,
                                     sha, word, MISSING)
from test_integer_exact_oracle import M64


def compare(probe, integer, dobie_root, iris_root, qemu_root, revision, output):
    # Each peer's original importer verifies exact fixture identity, capture
    # metadata, raw result extent, recorded discrepancies and native replay.
    with tempfile.TemporaryDirectory() as directory:
        temp = Path(directory)
        dobie.compare(probe, integer, dobie_root/"matched", revision, temp/"dobie.json")
        iris.compare(probe, integer, iris_root/"matched", revision, temp/"iris.json")
        a, b = [json.loads((temp/f"{name}.json").read_text(encoding="utf-8"))
                for name in ("dobie","iris")]
    q = qemu_import(probe,integer,qemu_root,revision)
    assert a["sources"][:2] == b["sources"][:2] == q["partitions"][0]["sources"][:2]
    sources = a["sources"][:-1]+[b["sources"][2],hardware()]
    result = {"schema":"original-integer-peer-union-v1","importer_revision":revision,
              "comparator_sha256":sha(Path(probe).read_bytes()),
              "captures":{"dobie":{"revision":a["capture_revision"],"report_sha256":a["report_sha256"]},
                          "iris":{"revision":b["capture_revision"],"report_sha256":b["report_sha256"]},
                          "qemu":{"revision":q["capture_revision"],"report_sha256":q["report_sha256"]}},
              "qemu_provenance":q["provenance"],"partitions":[],
              "note":"common projected values only; lineage labels distinguish projects, not proof of ancestry"}
    for domain,(name,rows) in enumerate(dobie.batches(),70):
        fixture = dobie.payload(rows)
        raw = [(root/"matched"/(name+".stdout")).read_bytes() for root in (dobie_root,iris_root)]
        assert all((root/"matched"/(name+".stdin")).read_bytes()==fixture
                   for root in (dobie_root,iris_root))
        observed = [dobie.decode(data,len(rows)) for data in raw]
        native = native_integer(integer,rows)
        indices = {}
        for i,r in enumerate(rows):
            indices.setdefault(r[0],[]).append(i)
        for field,(op,ids) in enumerate(indices.items()):
            part = group(probe,name+"_"+op,domain,field,sources,
                         [(word(rows[i][3],16),word(native[i],16),word(observed[0][i][0],16),
                           word(observed[1][i][0],16),MISSING) for i in ids])
            part["capture_ordinals"] = ids
            part["fixture_sha256"] = sha(fixture)
            part["peer_stdout_sha256"] = [sha(data) for data in raw]
            part["changed_other_gprs"] = [
                {"ordinal":i,"source_id":sid,"mask":f"{stream[i][1]:08x}"}
                for sid,stream in zip((6,7),observed,strict=True)
                for i in ids if stream[i][1]]
            part["scope"] = "full128 destination, QEMU full128 unavailable"
            result["partitions"].append(part)
        if name=="qemu_overlap":
            qp = q["partitions"][0]
            assert qp["name"]=="r5900_scalar_low64" and qp["cases"]==len(rows)
            shared_sources=qp["sources"][:-1]+[sources[2],sources[3],hardware()]
            auto=(qemu_root/"matched/scalar-auto.stdout").read_bytes()
            explicit=(qemu_root/"matched/scalar-explicit.stdout").read_bytes()
            combined=group(probe,"common_scalar_low64",73,0,shared_sources,
                [(word(r[3]&M64,8),word(n&M64,8),auto[i*8:i*8+8],
                  explicit[i*8:i*8+8],word(observed[0][i][0]&M64,8),
                  word(observed[1][i][0]&M64,8),MISSING)
                 for i,(r,n) in enumerate(zip(rows,native,strict=True))])
            combined["scope"]="same encoded scalar instruction and prepared low64 inputs, different execution modes"
            combined["fixture_sha256"]=sha(fixture)
            combined["peer_stdout_sha256"]=[sha(auto),sha(explicit),*(sha(data) for data in raw)]
            combined["lineage_note"]="QEMU automatic/explicit share one lineage; project lineages are conservative identifiers"
            result["partitions"].append(combined)
    output.write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    print(len(result["partitions"]),"partitions;",
          sum(len(p["differences"]) for p in result["partitions"]),"differing coordinates")


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--probe",required=True)
    p.add_argument("--integer",required=True)
    p.add_argument("--dobie",type=Path,required=True)
    p.add_argument("--iris",type=Path,required=True)
    p.add_argument("--qemu",type=Path,required=True)
    p.add_argument("--revision",required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    assert re.fullmatch("[0-9a-f]{40}",args.revision)
    compare(args.probe,args.integer,args.dobie,args.iris,args.qemu,args.revision,args.output)


if __name__=="__main__":
    main()
