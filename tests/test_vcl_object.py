"""Compare an original synthetic VU object against existing native inspection.

Optional peer mode builds the same input through a pinned VCL executable.
No peer source, assembler-generated object or retail payload is committed.
"""
import argparse
import json
import pathlib
import struct
import subprocess
import tempfile

PEER_SHA = "6974db22ad67a13ffb8097263459fc71f001ffc2"
WORDS = [
    (0x10030011, 0x000002ff),  # IADDIU vi3, vi0, 17
    (0x810303ff, 0x000002ff),  # ISWR.x vi3, (vi0)
    (0x3fc00000, 0x800002ff),  # literal 1.5
    (0x40000001, 0x000002ff),  # branch from +24 to +40
    (0x8000033c, 0x000002ff),  # lower MOVE.0 aliases NOP
    (0x8000033c, 0x400002ff),  # E
    (0x8000033c, 0x000002ff),
]
PAYLOAD = b"".join(struct.pack("<II", *words) for words in WORDS)
SOURCE = """.vu
.global probe_begin
.global probe_end
probe_begin:
    nop iaddiu vi03, vi00, 17
    nop iswr.x vi03, (vi00)
    nop[i] loi 1.5
    nop b probe_target
    nop nop
probe_target:
    nop[e] nop
    nop nop
probe_end:
"""


def synthetic_object():
    # Independently laid out ELF32, with deliberately non-peer file offsets.
    result = bytearray(512)
    result[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", result, 16,
                     1, 8, 1, 0, 0, 64, 0x20920024, 52, 0, 0, 40, 5, 4)
    names = b"\0.vutext\0.symtab\0.strtab\0.shstrtab\0"
    strings = b"\0probe_target\0probe_begin\0probe_end\0"
    result[264:264+len(PAYLOAD)] = PAYLOAD
    result[400:400+len(strings)] = strings
    result[448:448+len(names)] = names

    def section(index, name, typ, flags, offset, size, link, info, align, stride):
        struct.pack_into("<10I", result, 64+index*40, names.index(name),
                         typ, flags, 0, offset, size, link, info, align, stride)

    section(1, b".vutext", 1, 6, 264, len(PAYLOAD), 0, 0, 8, 0)
    section(2, b".symtab", 2, 0, 320, 80, 3, 3, 4, 16)
    section(3, b".strtab", 3, 0, 400, len(strings), 0, 0, 1, 0)
    section(4, b".shstrtab", 3, 0, 448, len(names), 0, 0, 1, 0)

    def symbol(index, name, value, info):
        struct.pack_into("<IIIBBH", result, 320+index*16,
                         strings.index(name), value, 0, info, 0, 1)

    symbol(1, b"\0", 0, 3)
    symbol(2, b"probe_target", 40, 0)
    symbol(3, b"probe_begin", 0, 16)
    symbol(4, b"probe_end", 56, 16)
    return result


def records(command):
    return [json.loads(line) for line in subprocess.check_output(
        command, text=True, timeout=30).splitlines()]


def inspect(elf_tool, disasm_tool, path, directory):
    raw = path.read_bytes()
    result = records([elf_tool, "--jsonl", str(path)])
    assert all(x["interchange_version"] == 1 for x in result)
    header = result[0]
    assert header["kind"] == "elf_header"
    assert (header["type"], header["machine"], header["flags"], header["phnum"]) == (
        1, 8, 0x20920024, 0)
    assert header["r5900_flag"]
    sections = [x for x in result if x["kind"] == "elf_section_header"]
    code, = (x for x in sections if bytes.fromhex(x["name_hex"]) == b".vutext")
    assert code["type"] == 1 and code["flags"] == 6 and code["file_backed"]
    assert code["addralign"] == 8 and code["addr"] == 0 and code["size"] == len(PAYLOAD)
    assert code["offset"] % 8 == 0
    code_bytes = raw[code["offset"]:code["offset"]+code["size"]]
    assert code_bytes == PAYLOAD, code_bytes.hex()
    symtab, = (x for x in sections if x["type"] == 2)
    symbols = [x for x in result if x["kind"] == "elf_symbol"]
    named = {bytes.fromhex(x["name_hex"]).decode("ascii"): (x["value"], x["info"], x["shndx"])
             for x in symbols if x["name_hex"]}
    assert named == {"probe_begin": (0, 16, code["index"]),
                     "probe_target": (40, 0, code["index"]),
                     "probe_end": (56, 16, code["index"])}
    for sym in symbols:
        assert sym["section_index"] == symtab["index"]
        assert (sym["index"] < symtab["info"]) == (sym["info"] >> 4 == 0)
    assert result[-1]["kind"] == "elf_inspection_summary"
    assert result[-1]["relocations"] == 0
    assert not any(x["type"] in (4, 9) for x in sections)

    # Section-relative byte offsets; the caller selects VU1 and base zero.
    # No claim of runtime VU placement from ET_REL section metadata.
    payload = directory / "payload.bin"
    payload.write_bytes(code_bytes)
    pairs = records([disasm_tool, "--jsonl", "--pc", "0", "vu1", "--file", str(payload)])
    assert len(pairs) == len(WORDS)
    assert [(p["lower"]["raw"], p["upper"]["raw"]) for p in pairs] == WORDS
    assert [p["pc"] for p in pairs] == list(range(0, len(PAYLOAD), 8))
    assert [p["control_bits"] for p in pairs] == [0, 0, 16, 0, 0, 8, 0]
    assert all(p["upper"]["mnemonic"] == "nop" for p in pairs)
    assert pairs[0]["lower"]["mnemonic"] == "iaddiu"
    assert pairs[0]["lower"]["operands"][-1]["immediate"] == 17
    assert pairs[1]["lower"]["mnemonic"] == "iswr"
    assert pairs[1]["lower"]["destination_mask"] == 8
    assert pairs[2]["lower"]["status"] == "literal"
    assert pairs[3]["lower"]["mnemonic"] == "b" and pairs[3]["lower"]["target"] == 40
    assert all(p["lower"]["status"] == "recognized" for i, p in enumerate(pairs) if i != 2)
    return code_bytes, named


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf-tool", required=True)
    parser.add_argument("--disasm-tool", required=True)
    parser.add_argument("--peer-root", type=pathlib.Path)
    parser.add_argument("--vcl")
    parser.add_argument("--objdump")
    args = parser.parse_args()
    tools = (args.elf_tool, args.disasm_tool)
    if any((args.peer_root, args.vcl, args.objdump)) and not all((args.peer_root, args.vcl, args.objdump)):
        parser.error("peer mode needs --peer-root, --vcl and --objdump")
    with tempfile.TemporaryDirectory() as temp:
        directory = pathlib.Path(temp)
        path = directory / "synthetic.vo"
        path.write_bytes(synthetic_object())
        expected = inspect(*tools, path, directory)
        print("Independent synthetic ELF/VU object: 7/7 raw pairs, 3/3 named symbols")
        if args.peer_root:
            head = subprocess.check_output(["git", "-C", str(args.peer_root), "rev-parse", "HEAD"],
                                           text=True).strip()
            assert head == PEER_SHA
            source = directory / "probe.vsm"
            obj = directory / "peer.vo"
            source.write_text(SOURCE, encoding="ascii")
            subprocess.run([args.vcl, "-c", "-o", str(obj), str(source)],
                           check=True, timeout=30)
            assert inspect(*tools, obj, directory) == expected
            print("Pinned VCL actual assembly: 7/7 pairs, 3/3 symbol values/bindings")
            assembly = subprocess.check_output(
                [args.objdump, "-d", "--no-addresses", "--no-show-raw-insn", str(obj)],
                text=True, timeout=30)
            source.write_text(assembly, encoding="ascii")
            again = directory / "roundtrip.vo"
            subprocess.run([args.vcl, "-c", "-o", str(again), str(source)],
                           check=True, timeout=30)
            assert inspect(*tools, again, directory) == expected
            print("Pinned VCL disassemble/reassemble: identical payload and named symbols")


if __name__ == "__main__":
    main()
