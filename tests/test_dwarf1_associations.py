"""Synthetic debug metadata and reference coordinates, not function discovery."""
import json
import pathlib
import struct
import subprocess
import sys
import tempfile

from test_dwarf1_interchange import attr, fixture, record


def word(identifier,value):
    return attr(identifier,struct.pack("<I",value))


def main():
    cu=record(0x11,word(0x12,0xffffffff)+attr(0x258,b"Example producer\0"))
    start=len(cu)
    # All target offsets are section relative. Build record twice, unchanged length.
    def sub(target):
        return record(6,word(0x12,target)+attr(0x38,b"\xfff\0")
                      +word(0x111,0x1000)+word(0x121,0x1040)
                      +word(0x72,0)+word(0x142,start+1)
                      +word(0x72,0xffffffff)+word(0x72,start))
    short_at=start+len(sub(0))
    short=struct.pack("<I",4)
    padding_at=short_at+len(short)
    padding=record(0,b"xx")
    inline_at=padding_at+len(padding)
    inline=record(0x1d,word(0x111,0x1010)+word(0x121,0x1020)
                  +word(0x72,padding_at)+word(0x72,start))
    duplicate=record(0x14,word(0x111,0x3000)+word(0x111,0x3004)+word(0x121,0x3040))
    reversed_range=record(0x06,word(0x111,0x4000)+word(0x121,0x3000))
    empty=record(0x06,word(0x111,0x5000)+word(0x121,0x5000))
    declaration=record(0x06,attr(0x38,b"decl\0"))
    alternate=record(0x03,word(0x111,0x1020))
    tail_at=inline_at+len(inline)+len(duplicate)+len(reversed_range)+len(empty)+len(declaration)+len(alternate)
    final_ref=record(0x0c,word(0x72,tail_at+12))
    debug=cu+sub(short_at)+short+padding+inline+duplicate+reversed_range+empty+declaration+alternate+final_ref+b"\0"
    with tempfile.TemporaryDirectory() as temp:
        path=pathlib.Path(temp)/"debug.elf"
        path.write_bytes(fixture(debug))
        result=subprocess.run([sys.argv[1],"--dwarf1-associations",str(path)],capture_output=True,check=True)
        report=json.loads(result.stdout)
        assert report["kind"]=="elf_dwarf1_associations"
        section,=report["sections"]
        refs=section["references"]
        assert [(x["target_kind"],x["forward"]) for x in refs]==[
            ("outside",True),("short_record",True),("entry",False),("interior",True),
            ("outside",True),("entry",False),("padding",False),("entry",False),("zero_tail",True)]
        assert refs[0]["compilation_unit_end_candidate"]
        assert not any(x["compilation_unit_end_candidate"] for x in refs[1:])
        assert refs[5]["target_raw"]==start
        meta=section["metadata"]
        assert [x["tag_raw"] for x in meta]==[0x11,6,0x1d,0x14,6,6,6,3]
        assert [x["range_status"] for x in meta]==["missing","ordered","ordered",
                                                    "duplicate","reversed","empty","missing","missing"]
        assert meta[0]["producers_hex"]==[b"Example producer".hex()]
        assert meta[1]["names_hex"]==["ff66"]
        assert meta[3]["low_pc_raw"]==[0x3000,0x3004]
        assert meta[-1]["low_pc_raw"]==[0x1020]
        path.write_bytes(fixture(debug[:-4]))
        failure=subprocess.run([sys.argv[1],"--dwarf1-associations",str(path)],capture_output=True)
        assert failure.returncode!=0 and not failure.stdout
    print("DWARF1 association observations: exact targets, inline/declarations, conflicting ranges OK")


if __name__=="__main__":
    main()
