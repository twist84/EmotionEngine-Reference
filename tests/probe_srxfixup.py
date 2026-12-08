"""Original ELF32/MIPS conversion controls for pinned srxfixup."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess

def sha(data):
    return hashlib.sha256(data).hexdigest()

def fixture(flags):
    data=bytearray(768)
    data[:7]=b"\x7fELF\x01\x01\x01"
    names=b"\0.text\0.data\0.bss\0.rel.data\0.symtab\0.strtab\0.shstrtab\0"
    strings=b"\0start\0target\0"
    struct.pack_into("<HHIIIIIHHHHHH",data,16,1,8,1,0,0,64,flags,52,0,0,40,8,7)
    def section(index,name,typ,flags,offset,size,link=0,info=0,align=4,stride=0):
        struct.pack_into("<10I",data,64+40*index,names.index(name),typ,flags,0,
                         offset,size,link,info,align,stride)
    section(1,b".text",1,6,384,16,align=16)
    section(2,b".data",1,3,400,16,align=16)
    section(3,b".bss",8,3,416,16,align=16)
    section(4,b".rel.data",9,0,432,8,5,2,4,8)
    section(5,b".symtab",2,0,448,48,6,1,4,16)
    section(6,b".strtab",3,0,512,len(strings),align=1)
    section(7,b".shstrtab",3,0,544,len(names),align=1)
    struct.pack_into("<4I",data,384,0x03e00008,0,0x03e00008,0)
    struct.pack_into("<4I",data,400,4,0x11223344,0xaabbccdd,0)
    struct.pack_into("<II",data,432,0,(2<<8)|2)
    struct.pack_into("<IIIBBH",data,464,1,0,8,0x12,0,1)
    struct.pack_into("<IIIBBH",data,480,7,8,8,0x12,0,1)
    data[512:512+len(strings)]=strings
    data[544:544+len(names)]=names
    return data

def inspect(data):
    if len(data)<52 or data[:7]!=b"\x7fELF\x01\x01\x01":
        raise ValueError("invalid ELF32 header")
    typ,machine,_,entry,phoff,shoff,flags,_,phsize,phnum,shsize,shnum,names=struct.unpack_from("<HHIIIIIHHHHHH",data,16)
    if machine!=8 or shsize!=40 or shnum>128 or names>=shnum or shoff+shnum*40>len(data):
        raise ValueError("invalid section inventory")
    if phnum and (phsize!=32 or phnum>128 or phoff+phnum*32>len(data)):
        raise ValueError("invalid program inventory")
    sections=[struct.unpack_from("<10I",data,shoff+i*40) for i in range(shnum)]
    def payload(s):
        if s[4]+s[5]>len(data):
            raise ValueError("truncated section")
        return data[s[4]:s[4]+s[5]]
    strings=payload(sections[names])
    result={}
    for s in sections:
        if s[0]>=len(strings):
            raise ValueError("bad section name")
        name=strings[s[0]:].split(b"\0",1)[0].decode("ascii")
        if name:
            if name in result:
                raise ValueError("duplicate section")
            result[name]={"type":s[1],"addr":s[3],"offset":s[4],"size":s[5],
                          "hex":payload(s).hex() if s[1]!=8 else None}
    return {"type":typ,"entry":entry,"flags":flags,"sections":result,
            "programs":[list(struct.unpack_from("<8I",data,phoff+i*32)) for i in range(phnum)]}

def invoke(exe,command,stem):
    run=subprocess.run([str(exe.resolve()),*map(str,command)],capture_output=True,timeout=20,check=False)
    stem.with_suffix(".stdout").write_bytes(run.stdout)
    stem.with_suffix(".stderr").write_bytes(run.stderr)
    return run

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--tool",type=Path,required=True)
    p.add_argument("--elf-tool",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    out=args.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    records=[]
    for target,flags,types,mod in (("iop",0x1000,(0xff80,0xff81),".iopmod"),
                                   ("ee",0x20920000,(0xff91,),".eemod")):
        src=out/(target+".o")
        src.write_bytes(fixture(flags))
        for mode,option in (("rel","-r"),("stripped","-o"),("fixed","-f")):
            stem=out/(target+"-"+mode)
            dst=stem.with_suffix(".elf")
            command=["--allow-zero-text",option,dst,"-e","start"]
            if mode=="fixed":
                command+=["-t","10000"]
            run=invoke(args.tool,command+[src],stem)
            record={"target":target,"mode":mode,"exit":run.returncode,
                    "input_sha256":sha(src.read_bytes()),"passed":False}
            if run.returncode==0 and dst.exists():
                try:
                    raw=dst.read_bytes()
                    info=inspect(raw)
                    sec=info["sections"]
                    text=sec[".text"]
                    data=sec[".data"]
                    word=struct.unpack_from("<I",bytes.fromhex(data["hex"]))[0]
                    expected=text["addr"]+12
                    native=subprocess.run([str(args.elf_tool.resolve()),"--jsonl",str(dst)],capture_output=True,timeout=20,check=False)
                    stem.with_suffix(".native.jsonl").write_bytes(native.stdout)
                    stem.with_suffix(".native.stderr").write_bytes(native.stderr)
                    rows=[json.loads(x) for x in native.stdout.splitlines()] if native.returncode==0 else []
                    native_ok=bool(rows) and rows[0]["type"]==info["type"] and rows[0]["entry"]==info["entry"] and all(x["interchange_version"]==1 for x in rows)
                    ok=(info["type"]==2 if mode=="fixed" else info["type"] in types)
                    ok=ok and info["entry"]==text["addr"] and mod in sec and word==expected
                    ok=ok and text["hex"]==struct.pack("<4I",0x03e00008,0,0x03e00008,0).hex()
                    ok=ok and data["hex"][8:]==struct.pack("<3I",0x11223344,0xaabbccdd,0).hex()
                    ok=ok and (not any(s["type"]==9 for s in sec.values()) if mode=="fixed" else any(s["type"]==9 for s in sec.values()))
                    record.update({"output_sha256":sha(raw),"type":info["type"],"entry":info["entry"],
                                   "text_addr":text["addr"],"data_addr":data["addr"],"pointer":word,
                                   "expected_pointer":expected,"native_ok":native_ok,
                                   "sections":sec,"programs":info["programs"],"passed":bool(ok and native_ok)})
                except (ValueError,KeyError,struct.error) as exc:
                    record["error"]=str(exc)
            records.append(record)
    # Small bounded malformed files: diagnostic vs process panic is evidence,
    # not a requirement that the upstream tool accept a particular policy.
    malformed=[]
    for name,offset,value,width in (("bad_shoff",32,4096,4),("bad_sym_link",64+5*40+24,99,4),
                                   ("bad_rel_info",64+4*40+28,99,4),("wrong_machine",18,62,2)):
        src=out/(name+".o")
        data=fixture(0x1000)
        struct.pack_into("<I" if width==4 else "<H",data,offset,value)
        src.write_bytes(data)
        stem=out/name
        dst=stem.with_suffix(".elf")
        run=invoke(args.tool,["-r",dst,src],stem)
        malformed.append({"fixture":name,"exit":run.returncode,"panic":b"panic:" in run.stderr,
                          "input_sha256":sha(data),"output_exists":dst.exists()})
    report={"schema_version":1,"passed":all(x["passed"] for x in records),"records":records,
            "malformed":malformed,"executable_sha256":sha(args.tool.read_bytes())}
    (out/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({"passed":report["passed"],"records":[{k:v for k,v in x.items() if k not in ("sections","programs")} for x in records],"malformed":malformed},indent=2))
    return 0 if report["passed"] else 1

if __name__=="__main__":
    raise SystemExit(main())
