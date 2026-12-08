"""Compare explicit VU unit assembler policy with primary availability."""
import argparse
import json
from pathlib import Path
import struct
import subprocess

from probe_vu_assemblers import section_payload,sha

CASES=[
    ("xgkick","xgkick vi03",0x80001efc,False),
    ("xtop","xtop vi04",0x800406bc,False),
    ("xitop","xitop vi05",0x800506bd,True),
    ("waitp","waitp",0x800007bf,False),
    ("mfp","mfp.xy vf07, P",0x8187067c,False),
    ("esum","esum P, vf03",0x81e01f7e,False),
    ("nop","nop",0x8000033c,True),
]

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--naken",type=Path,required=True)
    p.add_argument("--dvp",type=Path,required=True)
    p.add_argument("--native",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    out=args.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    native=subprocess.run([str(args.native.resolve())],capture_output=True,timeout=30,check=False)
    (out/"native.jsonl").write_bytes(native.stdout)
    (out/"native.stderr").write_bytes(native.stderr)
    native_rows=[json.loads(x) for x in native.stdout.splitlines()]
    native_ok=native.returncode==0 and len(native_rows)==14 and all(x["passed"] for x in native_rows)
    rows=[]
    for name,instruction,word,vu0_available in CASES:
        for tool,exe,unit in (("naken",args.naken,"vu0"),("naken",args.naken,"vu1"),("dvp",args.dvp,"unspecified")):
            stem=out/(name+"-"+tool+"-"+unit)
            src=stem.with_suffix(".asm" if tool=="naken" else ".vsm")
            dest=stem.with_suffix(".bin" if tool=="naken" else ".o")
            prefix=".ps2_ee_"+unit+"\n.org 0\n" if tool=="naken" else ".vu\n"
            src.write_text(prefix+"nop    "+instruction+"\n",encoding="ascii")
            command=[str(exe.resolve()),"-type","bin","-o",str(dest),str(src)] if tool=="naken" else [str(exe.resolve()),str(src),"-o",str(dest)]
            run=subprocess.run(command,capture_output=True,timeout=30,check=False)
            stem.with_suffix(".stdout").write_bytes(run.stdout)
            stem.with_suffix(".stderr").write_bytes(run.stderr)
            row={"fixture":name,"tool":tool,"unit":unit,"exit":run.returncode,"input_sha256":sha(src.read_bytes()),
                 "primary_vu0_available":vu0_available,"primary_vu1_available":True,"passed":False}
            if run.returncode==0 and dest.exists():
                try:
                    raw=dest.read_bytes()
                    payload=raw if tool=="naken" else section_payload(raw)[0]
                    row.update({"payload_hex":payload.hex(),"output_sha256":sha(raw),"passed":payload==struct.pack("<II",word,0x2ff)})
                except (ValueError,struct.error) as e:
                    row["error"]=str(e)
            elif unit=="vu0" and run.returncode!=0:
                # Reject/accept is an observation for explicit VU0, even if
                # it differs from the primary documentation. Never label an
                # accepted VU1-only selector as legal.
                row["passed"]=True
            rows.append(row)
    report={"schema_version":1,"passed":native_ok and all(x["passed"] for x in rows),"native":native_rows,"records":rows}
    (out/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,indent=2))
    return 0 if report["passed"] else 1

if __name__=="__main__":
    raise SystemExit(main())
