"""Original common VU encoding fixtures for two separately pinned assemblers."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess

NOP = 0x8000033C
UP_NOP = 0x2FF
# Field arithmetic is from the existing primary instruction layouts.
def upper(op, mask, d, s, t):
    return (mask << 21) | (t << 16) | (s << 11) | (d << 6) | op

CASES = {
    "arithmetic": [
        ("add.xy vf07, vf09, vf11", "nop", NOP, upper(0x28, 12, 7, 9, 11)),
        ("sub.zw vf12, vf03, vf17", "nop", NOP, upper(0x2C, 3, 12, 3, 17)),
        ("mul.xyz vf31, vf18, vf04", "nop", NOP, upper(0x2A, 14, 31, 18, 4)),
        ("nop", "nop", NOP, UP_NOP),
    ],
    "integer": [
        ("nop", "iaddiu vi06, vi02, 19", 0x10000000 | (6 << 16) | (2 << 11) | 19, UP_NOP),
        ("nop", "iaddiu vi15, vi00, 2047", 0x10000000 | (15 << 16) | 2047, UP_NOP),
        ("nop[e]", "nop", NOP, 0x400002FF),
        ("nop", "nop", NOP, UP_NOP),
    ],
    "branch": [
        ("nop", "b target", 0x40000001, UP_NOP),
        ("nop", "nop", NOP, UP_NOP),
        ("nop", "nop", NOP, UP_NOP),
        ("nop", "nop", NOP, UP_NOP),
    ],
}

def sha(data):
    return hashlib.sha256(data).hexdigest()

def section_payload(data):
    if data[:7] != b"\x7fELF\x01\x01\x01" or len(data) < 52:
        raise ValueError("not ELF32 little endian")
    typ, machine = struct.unpack_from("<HH", data, 16)
    shoff = struct.unpack_from("<I", data, 32)[0]
    entsize, count, names = struct.unpack_from("<HHH", data, 46)
    if typ != 1 or machine != 8 or entsize != 40 or not 0 < count <= 128 or names >= count or shoff + count*40 > len(data):
        raise ValueError("unexpected ELF section inventory")
    sections = [struct.unpack_from("<10I", data, shoff+i*40) for i in range(count)]
    strings = sections[names]
    if strings[4]+strings[5] > len(data):
        raise ValueError("truncated section names")
    names_bytes = data[strings[4]:strings[4]+strings[5]]
    matches = [s for s in sections if s[0] < len(names_bytes) and names_bytes[s[0]:].split(b"\0",1)[0] == b".vutext"]
    if len(matches) != 1:
        raise ValueError("missing unique .vutext")
    s = matches[0]
    if s[1] != 1 or s[4]+s[5] > len(data) or s[5]%8:
        raise ValueError("invalid code section")
    return data[s[4]:s[4]+s[5]], {"type":typ, "machine":machine, "flags":struct.unpack_from("<I",data,36)[0], "offset":s[4],"size":s[5],"alignment":s[8]}

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--naken",type=Path,required=True)
    parser.add_argument("--dvp",type=Path,required=True)
    parser.add_argument("--output",type=Path,required=True)
    parser.add_argument("--elf-tool",type=Path,required=True)
    parser.add_argument("--disasm-tool",type=Path,required=True)
    args=parser.parse_args()
    args.output.mkdir(parents=True,exist_ok=True)
    records=[]
    for name,rows in CASES.items():
        expected=b"".join(struct.pack("<II",lo,hi) for _,_,lo,hi in rows)
        body=[]
        for i,(up,lo,_,_) in enumerate(rows):
            if name=="branch" and i==2:
                body.append("target:")
            body.append("    "+up+"    "+lo)
        for tool,exe in (("naken",args.naken),("dvp",args.dvp)):
            stem=args.output/(name+"-"+tool)
            src=stem.with_suffix(".asm" if tool=="naken" else ".vsm")
            out=stem.with_suffix(".bin" if tool=="naken" else ".o")
            src.write_text((".ps2_ee_vu1\n.org 0\n" if tool=="naken" else ".vu\n")+"\n".join(body)+"\n",encoding="ascii")
            command=[str(exe.resolve()),"-type","bin","-o",str(out.resolve()),str(src.resolve())] if tool=="naken" else [str(exe.resolve()),str(src.resolve()),"-o",str(out.resolve())]
            run=subprocess.run(command,capture_output=True,timeout=60,check=False)
            stem.with_suffix(".stdout").write_bytes(run.stdout)
            stem.with_suffix(".stderr").write_bytes(run.stderr)
            record={"fixture":name,"tool":tool,"exit":run.returncode,"input_sha256":sha(src.read_bytes()),"expected_hex":expected.hex(),"passed":False}
            if run.returncode==0 and out.exists():
                try:
                    raw=out.read_bytes()
                    payload,metadata=(raw,{}) if tool=="naken" else section_payload(raw)
                    record.update({"output_sha256":sha(raw),"payload_hex":payload.hex(),"metadata":metadata})
                    binary=stem.with_suffix(".payload")
                    binary.write_bytes(payload)
                    decoded=subprocess.run([str(args.disasm_tool.resolve()),"--jsonl","--pc","0","vu1","--file",str(binary.resolve())],capture_output=True,timeout=30,check=True)
                    stem.with_suffix(".disasm.jsonl").write_bytes(decoded.stdout)
                    pairs=[json.loads(line) for line in decoded.stdout.splitlines()]
                    words=[(p["lower"]["raw"],p["upper"]["raw"]) for p in pairs]
                    expected_words=[(lo,hi) for _,_,lo,hi in rows]
                    native_ok=words==expected_words and [p["pc"] for p in pairs]==list(range(0,len(payload),8)) and all(p["interchange_version"]==1 for p in pairs)
                    if tool=="dvp":
                        inspected=subprocess.run([str(args.elf_tool.resolve()),"--jsonl",str(out.resolve())],capture_output=True,timeout=30,check=True)
                        stem.with_suffix(".elf.jsonl").write_bytes(inspected.stdout)
                        records_elf=[json.loads(line) for line in inspected.stdout.splitlines()]
                        header=records_elf[0]
                        code=[p for p in records_elf if p["kind"]=="elf_section_header" and p["name_hex"]==".vutext".encode().hex()]
                        native_ok=native_ok and all(p["interchange_version"]==1 for p in records_elf) and header["type"]==metadata["type"] and header["machine"]==metadata["machine"] and header["flags"]==metadata["flags"] and len(code)==1 and code[0]["offset"]==metadata["offset"] and code[0]["size"]==metadata["size"] and code[0]["addralign"]==metadata["alignment"]
                    record["native_ok"]=native_ok
                    record["passed"]=payload==expected and native_ok
                except (ValueError,struct.error,KeyError,subprocess.CalledProcessError) as exc:
                    record["error"]=str(exc)
            records.append(record)
    # Observe rejection separately from valid-word comparisons. No assumption
    # that every assembler enforces the same target-unit or operand policy.
    controls=[]
    invalid={"bad_vf":"add.xy vf32, vf01, vf02    nop",
             "bad_vi":"nop    iaddiu vi16, vi00, 1",
             "missing_operand":"add.xy vf01, vf02    nop",
             "undefined_label":"nop    b absent",
             "unknown_mnemonic":"not_an_opcode    nop"}
    for name,body in invalid.items():
        for tool,exe in (("naken",args.naken),("dvp",args.dvp)):
            stem=args.output/(name+"-"+tool)
            src=stem.with_suffix(".asm" if tool=="naken" else ".vsm")
            out=stem.with_suffix(".bin" if tool=="naken" else ".o")
            src.write_text((".ps2_ee_vu1\n.org 0\n" if tool=="naken" else ".vu\n")+body+"\n",encoding="ascii")
            command=[str(exe.resolve()),"-type","bin","-o",str(out.resolve()),str(src.resolve())] if tool=="naken" else [str(exe.resolve()),str(src.resolve()),"-o",str(out.resolve())]
            run=subprocess.run(command,capture_output=True,timeout=30,check=False)
            stem.with_suffix(".stdout").write_bytes(run.stdout)
            stem.with_suffix(".stderr").write_bytes(run.stderr)
            controls.append({"fixture":name,"tool":tool,"exit":run.returncode,
                             "input_sha256":sha(src.read_bytes()),"output_exists":out.exists(),
                             "output_size":out.stat().st_size if out.exists() else 0,
                             "rejected":run.returncode!=0})
    report={"schema_version":1,"passed":all(x["passed"] for x in records),"records":records,"malformed_observations":controls,"executables":{name:sha(exe.read_bytes()) for name,exe in (("naken",args.naken),("dvp",args.dvp))}}
    (args.output/"report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps(report,indent=2))
    return 0 if report["passed"] else 1

if __name__=="__main__":
    raise SystemExit(main())
