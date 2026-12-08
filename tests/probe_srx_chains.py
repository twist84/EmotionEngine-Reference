"""Original ordinary HI/LO and Sony chain conversion controls."""
import argparse
import json
from pathlib import Path
import struct

from probe_srxfixup import fixture, inspect, invoke, sha

def make_object(flags, chain, backward=False):
    data=fixture(flags)
    # Keep two text symbols. Move the relocation section into unused space.
    # Relocations are applied to .data, which holds original instruction words.
    low=0x7ff8
    words=[0x3c080000,0x3c090000 if chain else 0x11223344,
           0x25087ff8,0xaabbccdd]
    struct.pack_into("<4I",data,400,*words)
    rel=[(0,5),(4,5),(8,6)] if chain else [(0,5),(8,6)]
    if backward:
        rel=[(4,5),(0,5),(8,6)]
    struct.pack_into("<II",data,64+4*40+16,640,len(rel)*8)
    for i,(offset,kind) in enumerate(rel):
        struct.pack_into("<II",data,640+i*8,offset,(2<<8)|kind)
    return data,words,low

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--tool",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    out=args.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    records=[]
    for target,flags in (("iop",0x1000),("ee",0x20920000)):
        for case,chain,backward in (("pair",False,False),("chain",True,False),("reverse_chain",True,True)):
            source=out/(target+"-"+case+".o")
            obj,original,low=make_object(flags,chain,backward)
            source.write_bytes(obj)
            for mode,option in (("rel","-r"),("fixed","-f")):
                stem=out/(target+"-"+case+"-"+mode)
                dest=stem.with_suffix(".elf")
                command=["--allow-zero-text",option,dest,"-e","start"]
                if mode=="fixed":
                    command+=["-t","10000"]
                run=invoke(args.tool,command+[source],stem)
                row={"target":target,"case":case,"mode":mode,"exit":run.returncode,
                     "input_sha256":sha(obj),"passed":False}
                if run.returncode==0 and dest.exists():
                    try:
                        raw=dest.read_bytes()
                        info=inspect(raw)
                        sections=info["sections"]
                        observed=list(struct.unpack("<4I",bytes.fromhex(sections[".data"]["hex"])))
                        base=sections[".text"]["addr"]
                        address=base+8+low
                        hi=((address+0x8000)>>16)&0xffff
                        expected=list(original)
                        expected[0]=(expected[0]&0xffff0000)|hi
                        expected[2]=(expected[2]&0xffff0000)|(address&0xffff)
                        if chain:
                            expected[1]=(expected[1]&0xffff0000)|hi
                        rels=[]
                        if ".rel.data" in sections:
                            rels=[list(x) for x in struct.iter_unpack("<II",bytes.fromhex(sections[".rel.data"]["hex"]))]
                        kinds=[x[1]&255 for x in rels]
                        data_addr=sections[".data"]["addr"]
                        if mode=="fixed":
                            structure=info["type"]==2 and base==0x10000 and not rels
                        elif chain:
                            first=4 if backward else 0
                            expected[0]=original[0]|(0 if backward else 1)
                            expected[1]=original[1]|(0xffff if backward else 0)
                            structure=(kinds==[250,251,6] and
                                       [x[0] for x in rels]==[data_addr+first,address,data_addr+8])
                        else:
                            structure=kinds==[5,6] and [x[0] for x in rels]==[data_addr,data_addr+8]
                        row.update({"output_sha256":sha(raw),"type":info["type"],"data_addr":data_addr,
                                    "text_addr":base,"expected_words":expected,"observed_words":observed,
                                    "relocations":rels,"passed":bool(structure and expected==observed)})
                    except (ValueError,KeyError,struct.error) as exc:
                        row["error"]=str(exc)
                records.append(row)
    report={"schema_version":1,"passed":all(r["passed"] for r in records),"records":records}
    (out/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,indent=2))
    return 0 if report["passed"] else 1

if __name__=="__main__":
    raise SystemExit(main())
