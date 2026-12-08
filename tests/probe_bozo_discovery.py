"""Original matched synthetic word images: peer region candidates versus native hints."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess

BASE = 0x100000
DATA = 0x101000
JR_RA = 0x03e00008
NOP = 0


def addr(index):
    return BASE + 4 * index


def jump(op, index):
    return op << 26 | (addr(index) >> 2)


def branch(op, rs, rt, at, target):
    return op << 26 | rs << 21 | rt << 16 | ((target - at - 1) & 0xffff)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def make_elf(words, data, symbols):
    # Independent ELF32 ET_EXEC fixture; explicit matching section/segment maps.
    code = struct.pack("<" + "I" * len(words), *words)
    values = struct.pack("<" + "I" * len(data), *data)
    strings = bytearray(b"\0")
    symtab = bytearray(16)
    for i, (index, count) in enumerate(symbols):
        symtab += struct.pack("<IIIBBH", len(strings), addr(index), count * 4, 0x12, 0, 1)
        strings += f"original_{i}".encode("ascii") + b"\0"
    names = b"\0.text\0.data\0.strtab\0.symtab\0.shstrtab\0"
    result = bytearray(0x2000)
    result[0x1000:0x1000 + len(code)] = code
    result += values

    def append(blob):
        result.extend(bytes((-len(result)) % 4))
        start = len(result)
        result.extend(blob)
        return start

    str_at, sym_at, names_at = append(strings), append(symtab), append(names)
    sections = [
        (0,) * 10,
        (1, 1, 6, BASE, 0x1000, len(code), 0, 0, 4, 0),
        (7, 1, 3, DATA, 0x2000, len(values), 0, 0, 4, 0),
        (13, 3, 0, 0, str_at, len(strings), 0, 0, 1, 0),
        (21, 2, 0, 0, sym_at, len(symtab), 3, 1, 4, 16),
        (29, 3, 0, 0, names_at, len(names), 0, 0, 1, 0),
    ]
    section_at = append(b"".join(struct.pack("<10I", *s) for s in sections))
    phnum = 2 if data else 1
    struct.pack_into("<16sHHIIIIIHHHHHH", result, 0,
                     b"\x7fELF\x01\x01\x01" + bytes(9), 2, 8, 1,
                     BASE, 52, section_at, 0x00920000, 52, 32, phnum, 40, 6, 5)
    struct.pack_into("<8I", result, 52, 1, 0x1000, BASE, BASE, len(code), len(code), 5, 0x1000)
    if data:
        struct.pack_into("<8I", result, 84, 1, 0x2000, DATA, DATA, len(values), len(values), 6, 0x1000)
    return result


def cases():
    leaves = [0x24820001, JR_RA, NOP, NOP, 0x24820002, JR_RA, NOP, NOP]
    call = [0x27bdffe0, 0xffbf0010, jump(3, 8), NOP,
            0xdfbf0010, JR_RA, 0x27bd0020, NOP,
            0x24820003, JR_RA, NOP]
    # A direct call into a supplied region's interior is an alternate entry, not another symbol.
    alternative = [jump(3, 5), NOP, JR_RA, NOP, 0x24820001, 0x24420002, JR_RA, NOP]
    # A computed fixed stride code address, with two meaningful slots. No proven index bound.
    slots = [0x3c080010, 0x25080020, 0x000448c0, 0x01094021, 0x01000008, NOP,
             NOP, NOP, jump(2, 12), 0x24020001, jump(2, 12), 0x24020002,
             JR_RA, NOP]
    # Nearby range comparison is intentionally on an unrelated register; not an index guard.
    table = [0x2cc70001, 0x3c080010, 0x25081000, 0x00044880, 0x01094021,
             0x8d080000, 0x01000008, NOP, jump(2, 12), 0x24020001,
             jump(2, 12), 0x24020002, JR_RA, NOP]
    # The copy of RA is only executed on one incoming path.
    ra = [branch(4, 4, 0, 0, 3), NOP, 0x03e04025, 0x01000008, NOP]
    return [
        ("sized_symbols", leaves, [], [(0, 3), (4, 3)], [], [0, 4]),
        ("hidden_symbols", leaves, [], [], [], [0, 4]),
        ("direct_call", call, [], [], [], [0, 8]),
        ("alternate_entry", alternative, [], [(0, 4), (4, 4)], [], [0, 4]),
        ("pointer_and_delay", leaves, [addr(4), addr(5), addr(6), addr(7)], [], [], [0, 4]),
        ("fixed_slots", slots, [], [], [], [0]),
        ("unrelated_bound", table, [addr(8), addr(10)], [], [], [0]),
        ("path_dependent_ra", ra, [], [], [], [0]),
    ]


def run(command, output, stdin=None):
    result = subprocess.run([str(v) for v in command], input=stdin, capture_output=True, timeout=30)
    output.with_suffix(".stdout").write_bytes(result.stdout)
    output.with_suffix(".stderr").write_bytes(result.stderr)
    if result.returncode:
        raise RuntimeError(f"{command[0]} failed ({result.returncode}): {result.stderr!r}")
    return json.loads(result.stdout)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--peer", type=Path, required=True)
    parser.add_argument("--native", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    root = args.output.resolve()
    root.mkdir(parents=True, exist_ok=False)
    observations = []
    for name, code, data, symbols, explicit, intended in cases():
        folder = root / name
        folder.mkdir()
        image = folder / "image.elf"
        image.write_bytes(make_elf(code, data, symbols))
        tokens = [len(code), len(data), len(symbols), len(explicit), *code, *data]
        for index, count in symbols:
            tokens.extend([index, count])
        tokens.extend(explicit)
        payload = (" ".join(map(str, tokens)) + "\n").encode("ascii")
        (folder / "peer-input.txt").write_bytes(payload)
        peer = run([args.peer], folder / "peer", payload)
        native = run([args.native, "--calls-json", image], folder / "calls")
        patterns = run([args.native, "--entry-patterns-json", image], folder / "patterns")
        assert native["interchange_version"] == patterns["interchange_version"] == 1
        assert native["kind"] == "elf_function_hints"
        assert patterns["kind"] == "ee_entry_pattern_hints"
        starts = set()
        previous = BASE
        for function in peer["functions"]:
            start, end = function["start"], function["end"]
            assert BASE <= start < end <= addr(len(code))
            assert start % 4 == end % 4 == 0 and start >= previous
            assert all(start < x < end and x % 4 == 0 for x in function["entries"])
            previous = end
            starts.add(start)
        assert BASE in starts
        # The complete sized-symbol control proves the adapter's coordinate protocol.
        if name in ("sized_symbols", "alternate_entry"):
            actual = {(x["start"], x["end"]) for x in peer["functions"] if x["from_symbol"]}
            assert peer["symbol_driven"] and actual == {(addr(i), addr(i + n)) for i, n in symbols}
        if name == "alternate_entry":
            assert any(addr(5) in x["entries"] for x in peer["functions"])
        if name == "direct_call":
            assert any(x["evidence"] == "direct_jal" and x["address"] == addr(8)
                       for x in native["hints"])
        truth = {addr(i) for i in intended}
        observations.append({
            "name": name, "elf_sha256": digest(image),
            "peer_input_sha256": digest(folder / "peer-input.txt"),
            "words": [f"{w:08x}" for w in code], "data_words": [f"{w:08x}" for w in data],
            "intended_starts": sorted(truth), "peer_starts": sorted(starts),
            "missing_intended": sorted(truth - starts),
            "additional_candidates": sorted(starts - truth),
            "peer": peer, "native_calls": native, "native_patterns": patterns,
        })
    report = {"schema": "phase-j-discovery-peer-v1",
              "source_pin": "cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d",
              "peer_sha256": digest(args.peer), "native_sha256": digest(args.native),
              "scope": "original bounded synthetic inputs; peer regions and native hints not equivalent",
              "cases": observations}
    (root / "report.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    print(f"{len(observations)} original matched discovery fixtures completed")


if __name__ == "__main__":
    main()
