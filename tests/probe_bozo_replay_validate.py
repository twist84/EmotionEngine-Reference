"""Check raw replay verdicts without silently accepting missing coverage."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--tool",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    records=[]
    for name,expected in (("valid_0",0),("valid_7",0),("valid_65530",0),
                          ("wrong_register",1),("wrong_memory",2),("unused_call",8),
                          ("unknown_entry",64),("external_valid",0),("wrong_arguments",16),("wrong_order",4),("missing_call",4),("wrong_effect",2),("override_kind",0)):
        src=args.output/(name+".bin")
        run=subprocess.run([str(args.tool.resolve()),str(src.resolve())],capture_output=True,timeout=30,check=False)
        (args.output/(name+".stdout")).write_bytes(run.stdout)
        (args.output/(name+".stderr")).write_bytes(run.stderr)
        observed=json.loads(run.stdout) if run.returncode==0 else {}
        ok=run.returncode==0 and observed.get("status")==expected
        if name.startswith("valid_"):
            ok=ok and observed.get("v0")==int(name.split("_")[1])+4 and observed.get("differing_bytes")==0 and observed.get("notes")==0 and observed.get("calls_used")==0
        if name=="wrong_register":
            ok=ok and observed.get("words")==[8]
        if name=="wrong_memory":
            ok=ok and observed.get("differing_bytes")==1
        if name in ("external_valid","override_kind"):
            ok=ok and observed.get("v0")==42 and observed.get("calls_used")==2 and observed.get("differing_bytes")==0
        if name=="wrong_effect":
            ok=ok and observed.get("differing_bytes")==1 and observed.get("calls_used")==2
        records.append({"fixture":name,"input_sha256":sha(src),"exit":run.returncode,
                        "expected_status":expected,"observed":observed,"passed":ok})
    chain=[args.output/(name+".bin") for name in ("chain_first","chain_second","chain_third")]
    run=subprocess.run([str(args.tool.resolve()),*map(str,chain)],capture_output=True,timeout=30,check=False)
    (args.output/"chain.stdout").write_bytes(run.stdout)
    (args.output/"chain.stderr").write_bytes(run.stderr)
    observed=[json.loads(line) for line in run.stdout.splitlines()] if run.returncode==0 else []
    ok=len(observed)==3 and all(row["status"]==0 and row["v0"]==value for row,value in zip(observed,[0x04030201,0x04030209,0x04030209]))
    records.append({"fixture":"chain","input_sha256":[sha(p) for p in chain],"exit":run.returncode,"observed":observed,"passed":ok})
    report={"schema_version":1,"passed":all(x["passed"] for x in records),
            "elf_sha256":sha(args.output/"leaf.elf"),"binary_sha256":sha(args.tool),"records":records}
    (args.output/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,indent=2))
    return 0 if report["passed"] else 1

if __name__=="__main__":
    raise SystemExit(main())
