"""Original leaf function plus exact expected replay payloads."""
import argparse
from pathlib import Path
import struct
from probe_bozo_discovery import make_elf, BASE
from probe_bozo_capture import run_bytes

def payload(a, variant):
    entry=[0]*332
    entry[4*4]=a
    entry[5*4]=0x101000
    entry[31*4]=0x200000
    entry[136]=BASE
    entry[175]=0x3f800000
    exit_words=list(entry)
    exit_words[8]=a+4
    exit_words[136]=0x200000
    if variant=="wrong_register":
        exit_words[8]+=1
    er=run_bytes(0x101000,[0x55,0x66,0x77,0x88])
    xr=run_bytes(0x101000,struct.pack("<I",a+3+(variant=="wrong_memory")))
    call=bytearray()
    if variant=="unused_call":
        call=bytearray(80)
        struct.pack_into("<BBHI",call,0,1,0,0,0x100100)
    header=bytearray(64)
    function=BASE+0x1000 if variant=="unknown_entry" else BASE
    struct.pack_into("<IIIiQ10I",header,0,function,0,0,0,1,0,int(bool(call)),1,len(er),len(call),1,len(xr),0x200000,0,0)
    return bytes(header+struct.pack("<332I",*entry)+er+call+struct.pack("<332I",*exit_words)+xr)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    # addiu v0,a0,3; sw v0,0(a1); jr ra; addiu v0,v0,1 (delay slot).
    words=[0x24820003,0xaca20000,0x03e00008,0x24420001]
    (args.output/"leaf.elf").write_bytes(make_elf(words,[0],[(0,4)]))
    for a in (0,7,65530):
        (args.output/f"valid_{a}.bin").write_bytes(payload(a,"valid"))
    for name in ("wrong_register","wrong_memory","unused_call","unknown_entry"):
        (args.output/(name+".bin")).write_bytes(payload(7,name))

if __name__=="__main__":
    main()
