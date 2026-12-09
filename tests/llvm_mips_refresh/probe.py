"""Compare exact LLVM revisions; MIPS I scheduling and R5900 O32 objects are separate."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import struct

OLD = "35809df27db6549d657b67e8c84a4df88cae6cf5"
NEW = "00510f03a57c9b917d34dcc97796c224e829cea4"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def text_section_indices(obj):
    # Inspector Q records expose sh_name offsets, not resolved strings.
    data = obj.read_bytes()
    if data[:6] != b"\x7fELF\x01\x01" or len(data) < 52:
        raise ValueError("expected ELF32 little-endian object")
    offset = struct.unpack_from("<I", data, 32)[0]
    stride, count, strings = struct.unpack_from("<HHH", data, 46)
    if stride != 40 or not 0 < strings < count or offset + stride * count > len(data):
        raise ValueError("invalid section directory")
    sections = [struct.unpack_from("<10I", data, offset + i * stride)
                for i in range(count)]
    table = sections[strings]
    if table[1] != 3 or table[4] + table[5] > len(data):
        raise ValueError("invalid section names")
    names = data[table[4]:table[4] + table[5]]
    indices = {i: s[0] for i, s in enumerate(sections)
               if s[0] < len(names) and names[s[0]:].split(b"\0", 1)[0] == b".text"}
    if len(indices) != 1:
        raise ValueError("expected unique .text")
    return indices


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision", choices=[OLD, NEW], required=True)
    parser.add_argument("--tools", type=Path, required=True)
    parser.add_argument("--inspector", type=Path, required=True)
    parser.add_argument("--peer-tests", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    candidate = args.revision == NEW
    tools = {name: args.tools / name for name in ("llc", "llvm-mc", "FileCheck")}
    tools["native"] = args.inspector
    report = {"schema": "llvm-mips-refresh-v1", "revision": args.revision,
              "tools": {name: digest(path) for name, path in tools.items()},
              "scheduling": [], "objects": [], "errors": []}

    def run(name, command, input_bytes=None):
        result = subprocess.run([str(x) for x in command], input=input_bytes,
                                capture_output=True, timeout=60, check=False)
        (out / (name + ".stdout")).write_bytes(result.stdout)
        (out / (name + ".stderr")).write_bytes(result.stderr)
        return result

    def require(ok, message):
        if not ok:
            report["errors"].append(message)

    # Execute exact candidate regression inputs/checks for both revisions.
    # Old FileCheck mismatch is an observation, not a build failure.
    for name, source, flags, prefix in [
        ("fence", "mips1-delay-slot-fence-target.ll", ["-relocation-model=static"], "CHECK"),
        ("partial", "mips1-lwl-lwr-load-delay.ll", [], None),
    ]:
        path = args.peer_tests / source
        for triple, endian in [("mips", "EB"), ("mipsel", "EL")]:
            label = name + "-" + endian.lower()
            result = run(label, [tools["llc"], "-mtriple=" + triple, "-mcpu=mips1", *flags],
                         path.read_bytes())
            require(result.returncode == 0, label + ": llc failed")
            check = run(label + "-check", [tools["FileCheck"], path,
                        "--check-prefix=" + (prefix or endian)], result.stdout)
            if candidate:
                require(check.returncode == 0, label + ": candidate regression mismatch")
            report["scheduling"].append({"name": label, "cpu": "mips1",
                "source_sha256": digest(path), "llc_status": result.returncode,
                "filecheck_status": check.returncode,
                "assembly_sha256": digest(out / (label + ".stdout"))})

    # Original bounded LE O32 fixtures. Raw records are retained, not
    # interpreted as resolved addresses or instructions in data sections.
    prefix = ".text\n.set noreorder\n"
    cases = [
        ("sqrt", "sqrt.s $f3,$f11\n", [(0, 0x460b00c4)], [], None, True),
        ("implicit-pair", "lui $8,%hi(external_symbol+32768)\n"
         "addiu $8,$8,%lo(external_symbol+32768)\n",
         [(0, 0x3c080001), (4, 0x25088000)],
         [(0, 5, "external_symbol"), (4, 6, "external_symbol")], None, True),
        ("literal-local", "nop\nlocal_anchor:\nnop\n"
         ".reloc ., R_MIPS_32, local_anchor+12\nnop\n",
         [(8, 12)], [(8, 2, "local_anchor")], None, False),
        ("literal-hi-lo", ".reloc ., R_MIPS_HI16, external_symbol+98305\nnop\n"
         ".reloc ., R_MIPS_LO16, external_symbol+98305\nnop\n",
         [(0, 2), (4, 0x8001)], [(0, 5, "external_symbol"), (4, 6, "external_symbol")],
         None, False),
        ("literal-26", ".reloc ., R_MIPS_26, external_symbol+36\nnop\n",
         [(0, 9)], [(0, 4, "external_symbol")], None, False),
        ("literal-call16", ".reloc ., R_MIPS_CALL16, external_symbol+4660\nnop\n",
         [(0, 4660)], [(0, 11, "external_symbol")], None, False),
        ("literal-zero", ".reloc ., R_MIPS_SHIFT5, external_symbol\nnop\n",
         [(0, 0)], [(0, 16, "external_symbol")], None, False),
        ("unsupported-addend", ".reloc ., R_MIPS_SHIFT5, external_symbol+4\nnop\n",
         [], [], "unsupported non-zero addend", False),
        ("fragment-boundary", ".space 8\n.reloc 4, R_MIPS_32, external_symbol+8\n",
         [], [], "cannot encode addend for .reloc outside fragment data", False),
    ]
    for name, source, expected_words, expected_relocs, diagnostic, common in cases:
        src = out / (name + ".s")
        obj = out / (name + ".o")
        src.write_text(prefix + source, encoding="ascii")
        result = run(name, [tools["llvm-mc"], "-triple=mipsel-unknown-elf",
                           "-mcpu=r5900", "-target-abi=o32", "-filetype=obj",
                           src, "-o", obj])
        entry = {"name": name, "source_sha256": digest(src), "status": result.returncode}
        report["objects"].append(entry)
        require(b"not a recognized processor" not in result.stderr.lower(),
                name + ": target fallback")
        gate = candidate or common
        if diagnostic:
            if candidate:
                require(result.returncode > 0 and not obj.exists() and
                        diagnostic.encode() in result.stderr, name + ": expected rejection")
            continue
        if result.returncode != 0 or not obj.is_file():
            require(not gate, name + ": object missing")
            continue
        entry["object_sha256"] = digest(obj)
        inspected = run(name + "-native", [args.inspector, obj])
        require(inspected.returncode == 0, name + ": native inspection failed")
        if inspected.returncode:
            continue
        rows = [line.split("\t") for line in inspected.stdout.decode("ascii").splitlines()]
        text_ids = text_section_indices(obj)
        require(all(any(row[0] == "Q" and int(row[1]) == index and
                        int(row[2]) == offset for row in rows)
                    for index, offset in text_ids.items()), name + ": section identity mismatch")
        words = [(int(row[2]), int(row[3], 16)) for row in rows
                 if row[0] == "W" and int(row[1]) in text_ids]
        symbols = {(int(row[1]), int(row[2])): bytes.fromhex(row[6]).decode("ascii")
                   for row in rows if row[0] == "S"}
        relocations = []
        for row in rows:
            if row[0] == "R" and int(row[2]) in text_ids:
                info = int(row[5])
                relocations.append((int(row[4]), info & 255,
                                    symbols[(int(row[3]), info >> 8)]))
        entry.update(words=words, relocations=relocations)
        if gate:
            require(all(word in words for word in expected_words), name + ": raw word mismatch")
            require(sorted(relocations) == sorted(expected_relocs), name + ": raw relocation mismatch")
    (out / "report.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n",
                                     encoding="utf-8")
    print(json.dumps(report, sort_keys=True))
    return int(bool(report["errors"]))


if __name__ == "__main__":
    raise SystemExit(main())
