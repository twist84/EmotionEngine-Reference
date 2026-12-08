"""Original bounded VU loop value-flow comparison, not physical cycle simulation."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

OP = re.compile(r"(?<![\w.])(?:nop|add|sub|mul|move|iaddiu|isubiu|iaddi|iadd|isub|ibne|ibeq|ibgtz|ibgez|ibltz|iblez|b|lq|sq|lqi|sqi)(?:\.[xyzw]+|\[[a-z]+\])*(?=\s|$)", re.I)
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def parse(text):
    rows, labels = [], {}
    for line in text.splitlines():
        line=line.split(";",1)[0].split("//",1)[0].strip().lower()
        if not line or line.startswith((".", "#")):
            continue
        if line.endswith(":"):
            label=line[:-1].strip()
            if label in labels:
                raise ValueError("duplicate label")
            labels[label]=len(rows)
            continue
        matches=list(OP.finditer(line))
        if len(matches)!=2 or matches[0].start()!=0:
            raise ValueError("unsupported row: "+line)
        pair=[]
        for i,m in enumerate(matches):
            end=matches[i+1].start() if i==0 else len(line)
            mnemonic=m.group()
            flags="".join(re.findall(r"\[([a-z]+)\]",mnemonic))
            if flags.replace("e","") or ("e" in flags and i!=0):
                raise ValueError("unsupported flags")
            op,_,mask=re.sub(r"\[[a-z]+\]","",mnemonic).partition(".")
            args=[a.strip() for a in line[m.end():end].split(",")]
            pair.append((op,mask or "xyzw",[] if args==[""] else args,"e" in flags))
        rows.append(pair)
    if not rows or len(rows)>4096:
        raise ValueError("invalid row count")
    return rows,labels

def reg(text,prefix,limit):
    m=re.fullmatch(prefix+r"(\d{1,2})(?:\.?([xyzw]+))?",text)
    if not m or int(m[1])>=limit:
        raise ValueError("unsupported register "+text)
    return int(m[1]),m[2] or ""

def integer(text):
    return int(text,0)

def evaluate(rows,labels,count,strict_reads=False):
    # Separate source snapshots for both halves. No inferred physical stalls.
    vi={0:0,1:8,2:count}
    vf={0:[0,0,0,1],2:[2,3,4,5]}
    memory={i:[i+1,i-2,2*i+1,-i] for i in range(64)}
    before={i:v[:] for i,v in memory.items()}
    pc=0
    branch=None
    end_pending=False
    executed=0
    writes=[]
    reads=[]
    branch_observations=[]
    vi_last_write={}
    while executed<4096:
        if not 0<=pc<len(rows):
            raise ValueError("fell outside listing")
        pair=rows[pc]
        next_branch=None
        vi_writes={}
        vf_writes={}
        mem_writes={}
        for op,mask,args,_ in pair:
            if op=="nop":
                if args:
                    raise ValueError("nop operands")
                continue
            if op in ("add","sub","mul","move"):
                d,dm=reg(args[0],"vf",32)
                s,sm=reg(args[1],"vf",32)
                if sm and sm!=(dm or mask):
                    raise ValueError("source mask mismatch")
                value=list(vf.get(d,[None]*4))
                for i,field in enumerate("xyzw"):
                    if field not in (dm or mask):
                        continue
                    a=vf[s][i]
                    if op=="move":
                        value[i]=a
                    else:
                        t,tm=reg(args[2],"vf",32)
                        if tm and tm!=(dm or mask):
                            raise ValueError("rhs mask mismatch")
                        b=vf[t][i]
                        value[i]={"add":lambda:a+b,"sub":lambda:a-b,"mul":lambda:a*b}[op]()
                if d:
                    vf_writes[d]=value
            elif op in ("iaddiu","isubiu","iaddi","iadd","isub"):
                d,_=reg(args[0],"vi",16)
                s,_=reg(args[1],"vi",16)
                t=vi[reg(args[2],"vi",16)[0]] if op in ("iadd","isub") else integer(args[2])
                if d:
                    vi_writes[d]=(vi[s]+(-t if op in ("isubiu","isub") else t))&0xffff
            elif op in ("lq","sq","lqi","sqi"):
                d,dm=reg(args[0],"vf",32)
                m=re.fullmatch(r"(-?(?:0x[0-9a-f]+|\d+))?\((vi\d{1,2})(\+\+)?\)",args[1])
                if not m:
                    raise ValueError("unsupported memory operand "+args[1])
                base,_=reg(m[2],"vi",16)
                address=(vi[base]+(integer(m[1]) if m[1] else 0))&0xffff
                if address not in memory:
                    raise ValueError("outside fixture memory")
                if op in ("lqi","sqi"):
                    if not m[3]:
                        raise ValueError("missing postincrement")
                    if base:
                        vi_writes[base]=(vi[base]+1)&0xffff
                if op in ("lq","lqi"):
                    reads.append(address)
                    if strict_reads and not 8<=address<8+count:
                        return {"rows_executed":executed,"reads":reads,"writes":writes,
                                "outside_read":address,"passed":False,
                                "branch_observations":branch_observations}
                    value=list(vf.get(d,[None]*4))
                    for i,field in enumerate("xyzw"):
                        if field in (dm or mask):
                            value[i]=memory[address][i]
                    if d:
                        vf_writes[d]=value
                else:
                    value=memory[address][:]
                    for i,field in enumerate("xyzw"):
                        if field in (dm or mask):
                            value[i]=vf[d][i]
                    mem_writes[address]=value
            elif op in ("b","ibeq","ibne","ibgtz","ibgez","ibltz","iblez"):
                if branch is not None or end_pending:
                    raise ValueError("branch in delay")
                a=vi[reg(args[0],"vi",16)[0]] if op!="b" else 0
                if a&0x8000:
                    a-=0x10000
                b=vi[reg(args[1],"vi",16)[0]] if op in ("ibeq","ibne") else 0
                if b&0x8000:
                    b-=0x10000
                taken={"b":True,"ibeq":a==b,"ibne":a!=b,"ibgtz":a>0,"ibgez":a>=0,"ibltz":a<0,"iblez":a<=0}[op]
                next_branch=labels[args[-1]] if taken else pc+2
                if op!="b":
                    sources=[reg(args[0],"vi",16)[0]]
                    if op in ("ibeq","ibne"):
                        sources.append(reg(args[1],"vi",16)[0])
                    operands=[]
                    for source in sources:
                        previous=vi_last_write.get(source)
                        operands.append({"register":source,"value":vi[source],
                            "producer_pc":previous[0] if previous else None,
                            "pair_distance":executed-previous[1] if previous else None})
                    branch_observations.append({"pc":pc,"issued_pair":executed,
                        "op":op,"taken":taken,"target":next_branch,"operands":operands})
            else:
                raise ValueError("unsupported opcode")
        for dest in vi_writes:
            vi_last_write[dest]=(pc,executed)
        vi.update(vi_writes)
        vf.update(vf_writes)
        memory.update(mem_writes)
        writes.extend(sorted(mem_writes))
        executed+=1
        if end_pending:
            expected={i:([x*y for x,y in zip(v,vf[2])] if 8<=i<8+count else v) for i,v in before.items()}
            return {"rows_executed":executed,"reads":reads,"writes":writes,"memory":[memory[i] for i in range(64)],
                    "branch_observations":branch_observations,
                    "passed":memory==expected and sorted(writes)==list(range(8,8+count))}
        end_pending=pair[0][3]
        pc=branch if branch is not None else pc+1
        branch=next_branch
    raise ValueError("execution bound")

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--oxide",type=Path,required=True)
    p.add_argument("--openvcl",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    out=args.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    source=out/"loop.vcl"
    source.write_text("\n".join([".init_vf_all",".init_vi_all","--enter",
        "in_vi ptr(vi01)","in_vi count(vi02)","in_vf scale(vf02)","--endenter",
        "loop:","--LoopCS 4,0","lq value, 0(ptr)","mul value, value, scale",
        "sq value, 0(ptr)","iaddiu ptr, ptr, 1","isubiu count, count, 1",
        "ibne count, vi00, loop","--exit","--endexit",""]),encoding="ascii")
    records=[]
    for name,exe in (("oxide",args.oxide),("openvcl",args.openvcl)):
        for mode in ("default","no_pipeline") if name=="oxide" else ("default","no_pipeline","generic_disabled"):
            stem=out/(name+"-"+mode)
            target=stem.with_suffix(".vsm")
            flags=["-L"] if mode=="no_pipeline" else ["--disable-generic-software-pipelining"] if mode=="generic_disabled" else []
            command=([str(exe.resolve()),"--fix=end",*flags,"-o"+str(target),str(source)] if name=="oxide"
                     else [str(exe.resolve()),*flags,str(source),"-o",str(target)])
            run=subprocess.run(command,capture_output=True,timeout=60,check=False)
            stem.with_suffix(".stdout").write_bytes(run.stdout)
            stem.with_suffix(".stderr").write_bytes(run.stderr)
            row={"compiler":name,"mode":mode,"exit":run.returncode,"input_sha256":sha(source),"passed":False}
            if run.returncode==0 and target.exists():
                try:
                    rows,labels=parse(target.read_text(encoding="utf-8"))
                    checks=[{"count":n,**evaluate(rows,labels,n)} for n in (4,5,7,12)]
                    strict=[{"count":n,**evaluate(rows,labels,n,True)} for n in (4,5,7,12)]
                    # Below the declared minimum --LoopCS 4,0, record
                    # outcomes separately; these are not acceptance cases.
                    short=[]
                    for n in (1,2,3):
                        try:
                            short.append({"count":n,**evaluate(rows,labels,n)})
                        except (ValueError,KeyError,IndexError,TypeError) as exc:
                            short.append({"count":n,"passed":False,"unsupported":str(exc)})
                    branches=[b for check in checks for b in check["branch_observations"]]
                    distances=[o["pair_distance"] for b in branches for o in b["operands"]
                               if o["pair_distance"] is not None]
                    row.update({"branch_gap_summary":{"branches":len(branches),
                        "minimum_pair_distance":min(distances) if distances else None,
                        "adjacent_operand_observations":sum(d==1 for d in distances)},
                        "below_minimum_observations":short})
                    row.update({"output_sha256":sha(target),"listing_rows":len(rows),"labels":labels,"checks":checks,"strict_read_observations":strict,
                                "passed":all(c["passed"] for c in checks)})
                except (ValueError,KeyError,IndexError,TypeError) as exc:
                    row["unsupported"]=str(exc)
            records.append(row)
    report={"schema_version":1,"passed":all(r["passed"] for r in records),"records":records}
    (out/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({"passed":report["passed"],"records":[{k:v for k,v in r.items() if k not in ("checks","strict_read_observations","below_minimum_observations")} for r in records]},indent=2))
    return 0 if report["passed"] else 1

if __name__=="__main__":
    raise SystemExit(main())
