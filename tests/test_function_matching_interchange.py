"""Independent synthetic object fixture for function matching."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

def fixture(target, addend=0, reloc_type=4, aliases=2, local=False):
    b=bytearray(448)
    b[:7]=bytes((127,69,76,70,1,1,1))
    struct.pack_into("<HHIIIIIHHHHHH",b,16,1,8,1,0,0,52,0,52,0,0,40,5,0)
    def section(i,kind,flags,offset,size,link=0,info=0,align=1,stride=0):
        struct.pack_into("<10I",b,52+40*i,0,kind,flags,0,offset,size,link,info,align,stride)
    names=bytes(1)+b"f"+bytes(1)+target+bytes(1)
    section(1,1,6,252,16,align=4)
    section(2,3,0,268,len(names))
    section(3,2,0,304,(aliases+2)*16,2,1,4,16)
    section(4,4,0,400,12,3,1,4,12)
    b[268:268+len(names)]=names
    struct.pack_into("<4I",b,252,0x0c000000,0,0x03e00008,0)
    for i in range(1,aliases+1):
        struct.pack_into("<IIIBBH",b,304+16*i,1,0,16,0x12,0,1)
    struct.pack_into("<IIIBBH",b,304+16*(aliases+1),3,0,0,2 if local else 0x12,0,1 if local else 0)
    struct.pack_into("<IIi",b,400,0,((aliases+1)<<8)|reloc_type,addend)
    return b

def main(tool):
    with tempfile.TemporaryDirectory() as d:
        a,b=Path(d)/"a.o",Path(d)/"b.o"
        a.write_bytes(fixture(b"__divdi3"))
        def compare(payload):
            b.write_bytes(payload)
            r=subprocess.run([tool,"--match",str(a),str(b)],capture_output=True,check=False)
            assert r.returncode==0,r.stderr
            return json.loads(r.stdout)
        j=compare(fixture(b"__addsf3",4))
        assert j["kind"]=="function_range_matches" and j["interchange_version"]==1
        assert j["candidate_pairs"]==4 and len(j["matches"])==4
        assert {(m["left"],m["right"]) for m in j["matches"]}=={(0,0),(0,1),(1,0),(1,1)}
        for m in j["matches"]:
            assert m["same_raw_words"] and m["same_relocation_shape"]
            assert m["target_evidence"]=="differing_external_names" and m["different_names"]==1
            assert m["different_explicit_addends"]==1
        assert j["left"]["functions"][0]["fingerprint"]["words"][0]["relocation"]["symbol_name_hex"]==b"__divdi3".hex()
        j=compare(fixture(b"__divdi3",aliases=1))
        assert len(j["matches"])==2 and all(m["target_evidence"]=="matching_external_names" for m in j["matches"])
        j=compare(fixture(b"__divdi3",local=True))
        assert all(m["target_evidence"]=="unresolved" for m in j["matches"])
        j=compare(fixture(b"__divdi3",reloc_type=2))
        assert not j["matches"] and j["right"]["functions"][0]["fingerprint"] is None
        assert j["right"]["functions"][0]["fingerprint_error"]==4
        b.write_bytes(b"bad")
        r=subprocess.run([tool,"--match",str(a),str(b)],capture_output=True,check=False)
        assert r.returncode!=0 and not r.stdout

if __name__=="__main__":
    main(sys.argv[1])
