import json
import pathlib
import struct
import subprocess
import sys
import tempfile


def record(tag, payload):
    return struct.pack("<IH", 6 + len(payload), tag) + payload


def attr(identifier, payload):
    return struct.pack("<H", identifier) + payload


def fixture(debug, typ=1):
    names = b"\0.shstrtab\0.debug\0.debug_info\0"
    image = bytearray(256)
    image[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", image, 16, 2,8,1,0,0,64,0,52,0,0,4*10,4,1)
    image[224:224+len(names)] = names
    image.extend(debug)
    struct.pack_into("<10I",image,104,1,3,0,0,224,len(names),0,0,1,0)
    struct.pack_into("<10I",image,144,11,typ,0,0,256,len(debug),0,0,1,0)
    struct.pack_into("<10I",image,184,18,1,0,0,256,len(debug),0,0,1,0)
    return image


def main():
    with tempfile.TemporaryDirectory() as temp:
        path = pathlib.Path(temp)/"fixture.elf"
        def run(data, success=True, typ=1):
            path.write_bytes(fixture(data,typ))
            p = subprocess.run([sys.argv[1],"--dwarf1",str(path)],capture_output=True)
            assert (p.returncode==0)==success,p.stderr
            if not success:
                assert not p.stdout
                return None
            return json.loads(p.stdout)

        values = [
            (0x111,struct.pack("<I",0x12345678),0x12345678),
            (0x012,struct.pack("<I",0xffffffff),0xffffffff),
            (0x023,b"\x03\x00\xff\x00\x80",None),
            (0x0f4,b"\x00"*4,None),
            (0x055,b"\xfe\xff",65534),
            (0x0b6,b"\x00"*4,0),
            (0xabf7,b"\xff"*8,2**64-1),
            (0x038,b"\xffa\0",None),
        ]
        die=record(6,b"".join(attr(i,v) for i,v,_ in values))
        short=struct.pack("<I",6)+b"\x06\x00"
        padding=record(0,b"\xff\xee")
        report=run(die+short+padding+b"\0"*3)
        assert report["kind"]=="elf_dwarf1_observations"
        section,=report["sections"]
        assert section["section_index"]==2
        rows=section["records"]
        assert [x["record_kind"] for x in rows]==["entry","short_record","padding","zero_tail"]
        assert rows[0]["raw_hex"]==die.hex()
        assert rows[1]["tag_raw"] is None and rows[2]["tag_raw"]==0
        assert rows[3]["length_raw"] is None
        assert [x["identifier"] for x in rows[0]["attributes"]]==[x[0] for x in values]
        for row,(_,raw,scalar) in zip(rows[0]["attributes"],values):
            assert row["value_hex"]==raw.hex()
            assert row["scalar_decimal"]==(str(scalar) if scalar is not None else None)
        assert rows[0]["attributes"][2]["payload_hex"]=="ff0080"
        assert rows[0]["attributes"][7]["payload_hex"]=="ff61"
        for data in [b"\0"*8,b"\x01\0\0\0",die[:-1],record(6,b"\x39\x00"),
                     record(6,attr(0x038,b"x")),record(6,attr(0x024,b"\xff"*4)),
                     record(6,attr(0x055,b"x")),record(6,attr(0x055,b"xy")+b"z")]:
            run(data,False)
        run(die,False,8)
        assert run(b"")["sections"][0]["records"]==[]
        print("DWARF1 raw entry/form interchange: 8 forms, short records and malformed boundaries OK")


if __name__=="__main__":
    main()
