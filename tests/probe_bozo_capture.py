"""Original tiny PS2XCAP1 format fixtures, not a guest replay."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import zlib

def sha(data):
    return hashlib.sha256(data).hexdigest()

def run_bytes(addr,values):
    return struct.pack("<II",addr,len(values))+bytes(values)+bytes((-len(values))%4)

def make_sample():
    entry=bytearray(1328)
    exit_state=bytearray(1328)
    struct.pack_into("<I",entry,32,0x12345678)
    struct.pack_into("<I",exit_state,32,0x87654321)
    er=run_bytes(0x80,[1,2,3])
    xr=run_bytes(0x81,[9])
    call=bytearray(80)
    struct.pack_into("<BBHIIIIIII",call,0,1,0,0,0x100040,11,22,33,44,1,1)
    struct.pack_into("<I",call,36,1<<8)
    call+=struct.pack("<I",0x87654321)+run_bytes(0x81,[9])
    header=bytearray(64)
    struct.pack_into("<IIIiQ10I",header,0,0x100000,7,2,3,0x123456789,0,1,1,len(er),len(call),1,len(xr),0x200000,0x1000,0)
    return bytes(header+entry+er+call+exit_state+xr)

def make_header():
    h=bytearray(128)
    h[:8]=b"PS2XCAP1"
    struct.pack_into("<10IQI",h,8,1,128,1328,0x2005000,0x2000000,0x4000,0x1000,1,0,10,0x1122334455667788,4096)
    return bytes(h)

def chunk(tag,payload,compressed=False,raw_override=None):
    stored=zlib.compress(payload) if compressed else payload
    return struct.pack("<4sIII",tag,int(compressed),len(stored),len(payload) if raw_override is None else raw_override)+stored

def patch(data,offset,value):
    d=bytearray(data)
    struct.pack_into("<I",d,offset,value)
    return bytes(d)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--tool",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    out=args.output
    out.mkdir(parents=True,exist_ok=True)
    s=make_sample()
    call=64+1328+12
    end_payload=struct.pack("<5I",1,0,1,2,1)
    h=make_header()
    sample_chunk=chunk(b"SAMP",s)
    end_chunk=chunk(b"END ",end_payload)
    bad_kind=bytearray(s)
    bad_kind[call]=99
    cases=[
        ("valid_sample","sample",s,True),
        ("short_sample","sample",s[:-1],False),
        ("out_of_range_run","sample",patch(s,64+1328,0x2005000),False),
        ("zero_length_run","sample",patch(s,64+1328+4,0),False),
        ("too_few_mask_bits","sample",patch(s,call+36,0),False),
        ("extra_mask_bit","sample",patch(s,call+36,(1<<8)|(1<<9)),None),
        ("reserved_mask_bit","sample",patch(s,call+36+40,1<<31),None),
        ("unknown_call_kind","sample",bytes(bad_kind),None),
        ("extra_exit_bytes","sample",patch(s+b"\x11\x22\x33\x44",48,16),None),
        ("complete_raw","capture",h+sample_chunk+end_chunk,True),
        ("complete_compressed","capture",h+chunk(b"SAMP",s,True)+end_chunk,True),
        ("missing_end","capture",h+sample_chunk,False),
        ("partial_end","capture",h+sample_chunk+end_chunk[:-2],False),
        ("raw_size_mismatch","capture",h+chunk(b"SAMP",s,raw_override=len(s)+1)+end_chunk,None),
        ("compressed_size_mismatch","capture",h+chunk(b"SAMP",s,True,raw_override=len(s)+1)+end_chunk,False),
        ("bad_header","capture",patch(h,16,1324)+sample_chunk+end_chunk,False),
    ]
    rows=[]
    for name,mode,data,expected in cases:
        path=out/(name+".bin")
        path.write_bytes(data)
        run=subprocess.run([str(args.tool.resolve()),mode,str(path.resolve())],capture_output=True,timeout=20,check=False)
        (out/(name+".stdout")).write_bytes(run.stdout)
        (out/(name+".stderr")).write_bytes(run.stderr)
        got=json.loads(run.stdout) if run.returncode==0 else {}
        actual=got.get("parsed") if mode=="sample" else got.get("opened",False) and got.get("end_seen",False) and not got.get("diagnostic",True)
        ok=run.returncode==0 and (expected is None or actual==expected)
        if name=="valid_sample":
            ok=ok and got.get("function")==0x100000 and got.get("index")==7 and got.get("call_index")==0x123456789 and got.get("entry_word")==0x12345678 and got.get("exit_word")==0x87654321 and got.get("entry_runs")==got.get("exit_runs")==1 and got.get("calls")==[{"kind":1,"size":0,"target":0x100040,"arguments":[11,22,33,44],"words":[[8,0x87654321]],"runs":[{"address":0x81,"bytes":[9]}]}]
        if name.startswith("complete_"):
            ok=ok and got.get("chunks")==[{"tag":"SAMP","size":len(s)},{"tag":"END ","size":20}]
        rows.append({"fixture":name,"mode":mode,"input_sha256":sha(data),"exit":run.returncode,
                     "expected":expected,"observed":got,"passed":ok})
    report={"schema_version":1,"passed":all(x["passed"] for x in rows),
            "records":rows,"executable_sha256":sha(args.tool.read_bytes())}
    (out/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,indent=2))
    return 0 if report["passed"] else 1

if __name__=="__main__":
    raise SystemExit(main())
