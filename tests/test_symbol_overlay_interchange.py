"""Independent ELF symbol and MWo3 multi-input CLI observations."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

def invoke(tool, *args):
    return subprocess.run([tool, *map(str, args)], capture_output=True, check=False)

def symbols():
    b=bytearray(400)
    b[:7]=b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH",b,16,1,8,1,0,0,52,0,52,0,0,40,4,0)
    for index, values in enumerate((
        (0,1,6,0,212,32,0,0,4,0),
        (0,3,0,0,244,4,0,0,1,0),
        (0,2,0,0,248,80,2,1,4,16)),1):
        struct.pack_into("<10I",b,52+40*index,*values)
    b[244:248]=b"\x00s\xff\x00"
    for i,(offset,size) in enumerate(((0,16),(0,16),(8,0),(12,8)),1):
        struct.pack_into("<IIIBBH",b,248+i*16,1,offset,size,0x12,0,1)
    return b

def overlay(load,bss,repeat):
    return b"MWo3"+struct.pack("<7I",2,load,8,4,64,bss,repeat)+b"\xff"+bytes(31+12)

def main(fingerprint,mwo3):
    with tempfile.TemporaryDirectory() as d:
        path=Path(d)/"test.o"
        path.write_bytes(symbols())
        r=invoke(fingerprint,"--symbols",path)
        assert r.returncode==0,r.stderr
        j=json.loads(r.stdout)
        assert j["kind"]=="symbol_function_ranges" and j["interchange_version"]==1
        assert j["coordinate_space"]=="section_relative_bytes"
        assert j["symbols_examined"]==5 and len(j["records"])==4
        assert j["records"][2]["status"]=="entry_only" and j["records"][2]["size"]==0
        assert j["records"][0]["name_hex"]=="73ff" and j["records"][0]["file_offset"]==212
        assert [x["kind"] for x in j["relations"]]==["same_range","entry_inside","partial_overlap",
                                                      "entry_inside","partial_overlap"]
        paths=[Path(d)/str(i) for i in range(3)]
        paths[0].write_bytes(overlay(0x1000,0x1080,0x1080))
        paths[1].write_bytes(overlay(0x1000,0x1080,0x1080))
        paths[2].write_bytes(overlay(0x1040,0x10c0,0x10c4))
        r=invoke(mwo3,"--overlays",*paths)
        assert r.returncode==0,r.stderr
        j=json.loads(r.stdout)
        assert j["kind"]=="mwo3_overlay_inventory" and j["interchange_version"]==1
        assert [x["key"] for x in j["instances"]]==["0","1","2"]
        assert j["instances"][0]["raw_name_hex"]=="ff"+"00"*31
        assert j["relations"][0]=={"first":0,"second":1,"same_number":True,"same_raw_name":True,
                                  "same_load":True,"comparable_mask":65535,"overlap_mask":0x8421}
        assert j["relations"][1]["comparable_mask"]==0x7777
        assert j["relations"][1]["overlap_mask"]==0x6110
        paths[2].write_bytes(b"MWo3")
        r=invoke(mwo3,"--overlays",*paths)
        assert r.returncode!=0 and not r.stdout
        path.write_bytes(b"bad")
        r=invoke(fingerprint,"--symbols",path)
        assert r.returncode!=0 and not r.stdout

if __name__=="__main__":
    main(*sys.argv[1:])
