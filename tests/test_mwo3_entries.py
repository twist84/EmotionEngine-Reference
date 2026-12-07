import json
import pathlib
import struct
import subprocess
import sys
import tempfile


def main():
    with tempfile.TemporaryDirectory() as temp:
        path=pathlib.Path(temp)/"overlay.bin"
        words=(0,0x0c000001,0,0x67bdffe0,0x03e00008,0)
        data=struct.pack("<I",0x10000004)+b"\xff"
        blob=b"MWo3"+struct.pack("<7I",2,0x0fffffb8,24,len(data),0,0,0)+bytes(32)+struct.pack("<6I",*words)+data
        path.write_bytes(blob)
        command=[sys.argv[1],"--entries",str(path)]
        p=subprocess.run(command,capture_output=True,check=True)
        report=json.loads(p.stdout)
        assert report["kind"]=="mwo3_entry_observations"
        assert report["interchange_version"]==1 and report["data_tail_bytes"]==1
        assert [(r["evidence"],r["target"],r["source_file_offset"]) for r in report["observations"]]==[
            ("leading_code",0x0ffffffc,None),("direct_jal",0x10000004,68),("data_word",0x10000004,88)]
        assert subprocess.run(command,capture_output=True,check=True).stdout==p.stdout
        bad=bytearray(blob)
        struct.pack_into("<I",bad,8,0xffffffb8)
        path.write_bytes(bad)
        failure=subprocess.run(command,capture_output=True)
        assert failure.returncode!=0 and not failure.stdout
    print("Overlay entry observations: region boundary, raw data reference, deterministic output OK")


if __name__=="__main__":
    main()
