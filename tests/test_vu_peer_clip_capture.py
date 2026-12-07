"""Original VU1 CLIP history checkpoints; exact integer-valued finite inputs."""
import argparse
import itertools
import json
from pathlib import Path
import struct
import subprocess
import tempfile

from test_vu_peer_capture import PIN, decode, digest
from test_peer_oracle_import import group, source, hardware, word, MISSING

VF0 = (0, 0, 0, 0x3f800000)
FIELDS = ("fcget_at_4", "fcget_at_5", "fcget_at_6", "fcget_at_7", "fceq_at_8")


def raw(value):
    return struct.unpack("<I", struct.pack("<f", value))[0]


def judgment(xyz):
    return sum((1 if x > 1 else 2 if x < -1 else 0) << (2*i)
               for i, x in enumerate(xyz))


def cases():
    choices = list(itertools.product((-2, 0, 2), repeat=3))
    # Cover all ordered pairs of the 27 finite three-lane sign/inside patterns.
    # Third vector differs deterministically; use directed equality values too.
    vectors = [(a, b, choices[(7*i+11*j)%27]) for i,a in enumerate(choices)
               for j,b in enumerate(choices)]
    vectors += list(itertools.product(((-1, 1, 0), (1,-1,1), (0,0,0),
                                       (-2,2,1)), repeat=3))
    for a,b,c in vectors:
        history, reads = 0, []
        for xyz in (a,b,c,a):
            history = ((history << 6) | judgment(xyz)) & 0xffffff
            reads.append(history & 0xfff)
        snapshot = [*VF0, *(raw(v) for xyz in (a,b,c) for v in (*xyz,1))]
        for flip in (0, 1<<23):
            yield history ^ flip, snapshot, reads+[int(flip == 0)]


def capture(tool, payload, out, name, count):
    run = subprocess.run([tool, "--clip"], input=payload, capture_output=True, timeout=180)
    (out / (name+".stdout")).write_bytes(run.stdout)
    (out / (name+".stderr")).write_bytes(run.stderr)
    assert run.returncode == 0, (name, run.returncode, run.stderr)
    return decode(run.stdout, count, 21)


def run(native, peer, probe, out, revision):
    out.mkdir(parents=True, exist_ok=True)
    rows = list(cases())
    assert len(rows) == 1586
    payload = "".join(" ".join(f"{x:08x}" for x in (i, candidate, *snapshot[4:]))+"\n"
                      for i,(candidate,snapshot,_) in enumerate(rows)).encode("ascii")
    (out/"fixtures.txt").write_bytes(payload)
    expected = [snapshot+reads for _,snapshot,reads in rows]
    reference = capture(native,payload,out,"reference",len(rows))
    assert reference == expected, next((i,a,b) for i,(a,b) in
        enumerate(zip(reference,expected,strict=True)) if a!=b) if reference!=expected else ""
    report = {"schema":"original-vu1-peer-clip-history-v1","unit":"vu1","pairs":11,
              "clip_pairs":[0,1,2,3],"clip_fs":[1,2,3,1],"clip_ft":0,
              "read_pairs":[4,5,6,7,8],"fields":FIELDS,"end_pair":9,
              "cases":len(rows),"fixture_sha256":digest(out/"fixtures.txt"),
              "reference_executable_sha256":digest(native),"reference_revision":revision,
              "reference_stdout_sha256":digest(out/"reference.stdout"),
              "peer_status":"not_run","differences":[]}
    if peer:
        observed = capture(peer,payload,out,"play",len(rows))
        report.update(peer_status="complete",peer_revision=PIN,peer_lineage="play",
                      peer_executable_sha256=digest(peer),peer_stdout_sha256=digest(out/"play.stdout"),
                      peer_required_termination="MIPS_EXCEPTION_VU_EBIT",peer_required_end_pc=88,
                      peer_rounding="toward_zero",peer_denormals="upstream FpUtils setting")
        for i,(a,b) in enumerate(zip(reference,observed,strict=True)):
            if a!=b:
                report["differences"].append({"ordinal":i,"candidate24":f"{rows[i][0]:06x}",
                    "fields":[j for j in range(21) if a[j]!=b[j]],
                    "reference":[f"{x:08x}" for x in a],"peer":[f"{x:08x}" for x in b]})
        if probe:
            sources=[source(1,1,"independent_mathematical_projection",revision=revision),
                     source(2,1,"native_reference",revision=revision,
                            binary_sha256=digest(native)),
                     source(3,2,"play",revision=PIN,binary_sha256=digest(peer),
                            mode="isolated VU1 TestVm"),hardware()]
            partitions=[]
            for j in range(21):
                field=f"vf{j//4}.{'xyzw'[j%4]}" if j<16 else FIELDS[j-16]
                partitions.append(group(probe,"clip_"+field,50,j,sources,
                    [(word(a[j]),word(b[j]),word(c[j]),MISSING)
                     for a,b,c in zip(expected,reference,observed,strict=True)]))
            (out/"multi-oracle.json").write_text(json.dumps({
                "schema":"original-clip-multi-oracle-v1","fixture_sha256":report["fixture_sha256"],
                "partitions":partitions,"comparator_sha256":digest(probe)},indent=2)+"\n")
    (out/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(len(rows),"complete CLIP programs;",len(report["differences"]),"differing peer programs")
    # Invalid immediate or incomplete payload may not become an observation.
    for bad in (payload.splitlines()[0].replace(b"00000000",b"01000000",1)+b"\n",
                b"00000000 01000000 "+b"00000000 "*12+b"\n", b"00000000 00000000\n"):
        result=subprocess.run([native,"--clip"],input=bad,capture_output=True,timeout=10)
        assert result.returncode!=0 and not result.stdout


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--native",required=True)
    p.add_argument("--peer")
    p.add_argument("--probe")
    p.add_argument("--revision")
    p.add_argument("--output",type=Path)
    args=p.parse_args()
    assert judgment((2,-2,2))==0x19 and judgment((-1,1,0))==0
    if args.peer:
        assert args.revision and args.probe
    if args.output:
        run(args.native,args.peer,args.probe,args.output,args.revision)
    else:
        with tempfile.TemporaryDirectory() as d:
            run(args.native,args.peer,args.probe,Path(d),args.revision)


if __name__=="__main__":
    main()
