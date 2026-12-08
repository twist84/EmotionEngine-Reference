"""Original BIOS-free ELF64 R5900 Linux-user fixtures; not PS2 boot or hardware evidence."""
import argparse
import hashlib
import json
from pathlib import Path
import signal
import struct
import subprocess

from test_integer_exact_oracle import M64, PACKED, SCALAR, general, case

PIN = "5f48e76da75409ac7aa23716c8a626d8f40539ef"
BASE = 0x100000
ENTRY = BASE + 0x1000
FLAGS = 0x20920001  # MIPS III, EF_MIPS_MACH_5900, noreorder; n64 Linux ABI
PCPYLD = 0x70000389
PCPYUD = 0x700003a9


def r_type(op, rs, rt, rd):
    return op | (rs << 21) | (rt << 16) | (rd << 11)


def imm(op, rs, rt, value):
    assert -32768 <= value <= 65535
    return (op << 26) | (rs << 21) | (rt << 16) | (value & 0xffff)


def address(rt, value):
    return [imm(0xf, 0, rt, value >> 16), imm(0xd, rt, rt, value & 0xffff)]


def elf(code, data, output_size, flags=FLAGS):
    # Two fixed-size address loads at the start plus nine syscall words at end.
    code_size = (4 + len(code) + 9) * 4
    data_offset = (0x1000 + code_size + 0xfff) & ~0xfff
    output_offset = (data_offset + len(data) + 7) & ~7
    data_addr = BASE + data_offset
    out_addr = BASE + output_offset
    words = address(16, data_addr) + address(17, out_addr) + code
    words += [imm(9, 0, 2, 5001), imm(9, 0, 4, 1), *address(5, out_addr),
              imm(9, 0, 6, output_size), 0xc, imm(9, 0, 2, 5058)]
    words += [imm(9, 0, 4, 0), 0xc]
    assert 0x1000 + len(words) * 4 <= data_offset
    size = output_offset + output_size
    ident = b"\x7fELF" + bytes([2, 1, 1, 0]) + bytes(8)
    header = ident + struct.pack("<HHIQQQIHHHHHH", 2, 8, 1, ENTRY, 64, 0,
                                 flags, 64, 56, 1, 0, 0, 0)
    segment = struct.pack("<IIQQQQQQ", 1, 7, 0, BASE, BASE, size, size, 0x1000)
    image = bytearray(size)
    image[:120] = header + segment
    struct.pack_into("<" + "I"*len(words), image, 0x1000, *words)
    image[data_offset:data_offset+len(data)] = data
    return bytes(image)


def scalar_fixture(rows):
    code, data, expected = [], bytearray(), bytearray()
    for _, word, regs, want in rows:
        rd = (word >> 11) & 31
        data.extend(struct.pack("<QQQ", *(x & M64 for x in regs)))
        code.extend([imm(0x37, 16, 1, 0), imm(0x37, 16, 2, 8),
                     imm(0x37, 16, 3, 16), word, imm(0x3f, 17, rd, 0),
                     imm(0x19, 16, 16, 24), imm(0x19, 17, 17, 8)])
        expected.extend(struct.pack("<Q", want & M64))
    return elf(code, data, len(expected)), bytes(expected)


def copy_fixture(flags=FLAGS):
    a, b = 0x0123456789abcdef, 0xfedcba9876543210
    code = [imm(0x37, 16, 1, 0), imm(0x37, 16, 2, 8),
            r_type(PCPYLD, 1, 2, 3), imm(0x3f, 17, 3, 0),
            r_type(PCPYUD, 3, 0, 8), imm(0x3f, 17, 8, 8)]
    return elf(code, struct.pack("<QQ", a, b), 16, flags), struct.pack("<QQ", b, a)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def execute(qemu, output, name, fixture, mode, expected, unsupported=False):
    path = output / (name + ".elf")
    path.write_bytes(fixture)
    path.chmod(0o755)
    command = [str(qemu)] + (["-cpu", "R5900"] if mode == "explicit" else []) + [str(path)]
    run = subprocess.run(command, capture_output=True, timeout=30, cwd=output)
    (output / (name + ".stdout")).write_bytes(run.stdout)
    (output / (name + ".stderr")).write_bytes(run.stderr)
    if unsupported:
        status = "unsupported" if run.returncode == -signal.SIGILL and not run.stdout else "unexpected"
    else:
        status = ("complete" if run.returncode == 0 and len(run.stdout) == len(expected)
                  else "incomplete")
    return {"fixture": name, "sha256": digest(fixture), "mode": mode,
            "returncode": run.returncode, "status": status,
            "actual_hex": run.stdout.hex(), "expected_hex": expected.hex()}


def corpus():
    counts = {}
    rows = []
    for row in general():
        name = row[0]
        if name not in SCALAR:
            continue
        index = counts.get(name, 0)
        counts[name] = index + 1
        if index % 256 < 8:
            rows.append(row)
    assert len(rows) == 480
    return rows


def zero_source_cases():
    # Exact earlier witnesses first, preserving all three initial low64s.
    original = corpus()
    rows = [original[37], original[39]]
    assert all(row[1] == 0x00021821 for row in rows)
    values = (0, 1, 0x7fffffff, 0x80000000, 0xffffffff,
              0xffffffff80000000, 0x8000000000000000,
              0x1234567880000000, 0x1234567800000001, M64)
    # Encoded zero on either side, zero-valued nonzero source, aliasing,
    # and discarded destination. Keep the full instruction word.
    layouts = ((0, 2, 3), (2, 0, 3), (1, 2, 3), (2, 1, 3),
               (0, 2, 2), (2, 0, 2), (1, 2, 2), (2, 1, 2),
               (0, 2, 0), (2, 0, 0), (0, 0, 3))
    for op in ("addu", "subu", "daddu"):
        for layout in layouts:
            for value in values:
                rows.append(case(op, layout, (0, value, 0xabcdef1234567890)))
    return rows


def zero_source_run(qemu, output):
    output.mkdir(parents=True, exist_ok=True)
    rows = zero_source_cases()
    fixture, expected = scalar_fixture(rows)
    results = []
    for mode in ("auto", "explicit"):
        execution = execute(qemu, output, "zero-source-" + mode, fixture, mode, expected)
        assert execution["status"] == "complete"
        actual = struct.unpack("<" + "Q" * len(rows), bytes.fromhex(execution["actual_hex"]))
        observations = []
        for ordinal, ((op, word, regs, want), observed) in enumerate(zip(rows, actual, strict=True)):
            rs, rt, rd = (word >> 21) & 31, (word >> 16) & 31, (word >> 11) & 31
            observations.append({"ordinal": ordinal, "operation": op, "word": f"{word:08x}",
                "rs": rs, "rt": rt, "rd": rd, "inputs_low64": [f"{v & M64:016x}" for v in regs],
                "expected": f"{want & M64:016x}", "actual": f"{observed:016x}",
                "match": observed == (want & M64)})
        results.append({"mode": mode, "fixture_sha256": execution["sha256"],
            "stdout_sha256": digest(bytes.fromhex(execution["actual_hex"])),
            "returncode": execution["returncode"], "observations": observations})
    report = {"schema": "r5900-zero-source-witness-v1", "peer_revision": PIN,
        "binary_sha256": digest(qemu.read_bytes()), "cases_per_mode": len(rows),
        "original_ordinals": [37, 39], "results": results}
    (output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    for result in results:
        print("zero-source", result["mode"], len(rows),
              "differences", sum(not x["match"] for x in result["observations"]))


def self_test():
    rows = corpus()
    blob, want = scalar_fixture(rows)
    assert len(want) == 480*8
    assert blob[:7] == b"\x7fELF\x02\x01\x01"
    assert struct.unpack_from("<I", blob, 48)[0] == FLAGS
    assert struct.unpack_from("<Q", blob, 24)[0] == ENTRY
    assert struct.unpack_from("<Q", blob, 96)[0] == len(blob)
    fixture, expected = copy_fixture()
    assert struct.unpack_from("<I", fixture, 0x1000+6*4)[0] == 0x70221b89
    assert expected.hex() == "1032547698badcfeefcdab8967452301"
    assert all((word >> 26) == 0x1c for word in PACKED.values())
    targeted = zero_source_cases()
    assert len(targeted) == 332
    targeted_image, targeted_expected = scalar_fixture(targeted)
    assert len(targeted_expected) == 332 * 8
    assert targeted_image[:7] == blob[:7]
    assert struct.unpack_from("<QQ", targeted_expected) == (0xffffffff80000000, 0)
    print("ELF64 fixture layout, selector and extent controls passed")


def run(qemu, output):
    output.mkdir(parents=True, exist_ok=True)
    rows = corpus()
    image, expected = scalar_fixture(rows)
    copy, copy_expected = copy_fixture()
    generic, _ = copy_fixture(FLAGS & ~0x00ff0000)
    results = []
    for mode in ("auto", "explicit"):
        results.append(execute(qemu, output, "copy-"+mode, copy, mode, copy_expected))
        results.append(execute(qemu, output, "scalar-"+mode, image, mode, expected))
    results.append(execute(qemu, output, "generic-copy", generic, "auto", b"", True))
    for name in PACKED:
        row = case(name, (1, 2, 3), (0x1234, 0x5678, 0))
        image, _ = scalar_fixture([row])
        results.append(execute(qemu, output, name, image, "explicit", b"", True))
    report = {"schema": "original-r5900-linux-user-v1", "peer_revision": PIN,
              "peer_lineage": "qemu", "target": "mips64el-linux-user",
              "elf_flags": f"{FLAGS:08x}", "mode": "n64 Linux-user",
              "scalar_cases_per_mode": len(rows), "scalar_fields": "low64 only",
              "scalar_cases": [{"name": x[0], "word": f"{x[1]:08x}",
                                "inputs_low64": [f"{v & M64:016x}" for v in x[2]],
                                "expected_low64": f"{x[3] & M64:016x}"} for x in rows],
              "binary_sha256": digest(qemu.read_bytes()), "results": results}
    (output / "report.json").write_text(json.dumps(report, indent=2)+"\n")
    for result in results:
        print(result["fixture"], result["status"], result["returncode"])
    # Extent/termination and distinguishing CPU controls are gates. Scalar
    # numerical differences remain report-only; no oracle is hardware proof.
    assert all(x["status"] == "complete" for x in results[:4]), "incomplete peer"
    assert all(x["actual_hex"] == x["expected_hex"] for x in results[:4:2]), "copy control"
    assert all(x["status"] == "unsupported" for x in results[4:]), "unexpected support status"
    for result in results[1:4:2]:
        actual = bytes.fromhex(result["actual_hex"])
        differing = sum(actual[i:i+8] != expected[i:i+8] for i in range(0, len(expected), 8))
        print(result["fixture"], "differing_words", differing, "of", len(rows))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--qemu", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    self_test()
    if args.qemu:
        assert args.output
        run(args.qemu.resolve(), args.output.resolve())
        zero_source_run(args.qemu.resolve(), args.output.resolve() / "zero-source")


if __name__ == "__main__":
    main()
