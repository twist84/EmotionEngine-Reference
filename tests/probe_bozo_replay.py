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

def external_payload(variant):
    entry=[0]*332
    entry[16]=7
    entry[20]=0x101000
    entry[124]=0x200000
    entry[136]=BASE+32
    entry[175]=0x3f800000
    exit_words=list(entry)
    exit_words[16]=9
    exit_words[32]=0x200000
    exit_words[8]=42
    exit_words[136]=0x200000
    def record(target,arg,result,addr,value,kind=1):
        data=bytearray(80)
        struct.pack_into("<BBHIIIIIII",data,0,kind,0,0,target,arg,0x101000,0,0,1,1)
        struct.pack_into("<I",data,36,1<<8)
        return bytes(data)+struct.pack("<I",result)+run_bytes(addr,value)
    first=record(BASE+0x100,8,21,0x101000,[11,22])
    second=record(BASE+0x108,9,42,0x101001,[33,44])
    if variant=="wrong_arguments":
        first=record(BASE+0x100,99,21,0x101000,[11,22])
    if variant=="wrong_order":
        first,second=second,first
    if variant=="missing_call":
        second=b""
    if variant=="wrong_effect":
        second=record(BASE+0x108,9,42,0x101001,[33,45])
    if variant=="override_kind":
        first=record(BASE+0x100,8,21,0x101000,[11,22],2)
    calls=first+second
    er=run_bytes(0x101000,[1,2,3,4])
    xr=run_bytes(0x101000,[11,33,44,4])
    h=bytearray(64)
    struct.pack_into("<IIIiQ10I",h,0,BASE+32,0,0,0,1,0,1+bool(second),1,len(er),len(calls),1,len(xr),0x200000,0,0)
    return bytes(h+struct.pack("<332I",*entry)+er+calls+struct.pack("<332I",*exit_words)+xr)

def chain_payload(index, value, initial):
    entry=[0]*332
    entry[20]=0x101000
    entry[124]=0x200000
    entry[136]=BASE+0x60
    entry[175]=0x3f800000
    exit_words=list(entry)
    exit_words[8]=value
    exit_words[136]=0x200000
    er=run_bytes(0x101000,initial) if initial else b""
    h=bytearray(64)
    struct.pack_into("<IIIiQ10I",h,0,BASE+0x60,index,0,0,index+1,0,0,int(bool(er)),len(er),0,0,0,0x200000,0,0)
    return bytes(h+struct.pack("<332I",*entry)+er+struct.pack("<332I",*exit_words))

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    # addiu v0,a0,3; sw v0,0(a1); jr ra; addiu v0,v0,1 (delay slot).
    words=[0x24820003,0xaca20000,0x03e00008,0x24420001]
    words += [0]*4
    # Save/restore RA through t0. Two actual JALs with argument updates in delay slots.
    words += [0x03e04025,0x0c040040,0x24840001,0x0c040042,0x24840001,
              0x0100f825,0x03e00008,0]
    words += [0]*8
    words += [0x8ca20000,0x03e00008,0]
    words += [0]*(64-len(words))
    words += [0x03e00008,0,0x03e00008,0]
    (args.output/"leaf.elf").write_bytes(make_elf(words,[0],[(0,4),(8,8),(24,3),(64,2),(66,2)]))
    (args.output/"externals.txt").write_text("stub 0x100100\nstub 0x100108\n",encoding="ascii")
    for name in ("external_valid","wrong_arguments","wrong_order","missing_call","wrong_effect","override_kind"):
        (args.output/(name+".bin")).write_bytes(external_payload(name))
    (args.output/"chain_first.bin").write_bytes(chain_payload(0,0x04030201,[1,2,3,4]))
    (args.output/"chain_second.bin").write_bytes(chain_payload(1,0x04030209,[9]))
    (args.output/"chain_third.bin").write_bytes(chain_payload(2,0x04030209,[]))
    for a in (0,7,65530):
        (args.output/f"valid_{a}.bin").write_bytes(payload(a,"valid"))
    for name in ("wrong_register","wrong_memory","unused_call","unknown_entry"):
        (args.output/(name+".bin")).write_bytes(payload(7,name))

if __name__=="__main__":
    main()
