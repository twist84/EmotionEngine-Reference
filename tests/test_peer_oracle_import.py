"""Import original peer captures into native multi-oracle grouping.

Test/evidence adapter only. No inferred coordinate alignment or hardware votes.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess

import test_qemu_r5900_peer as qemu
import test_vu_peer_capture as vu
import test_vu_peer_flag_capture as flags

MISSING = "-"
UNKNOWN = "?"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"))


def require_hash(value):
    assert re.fullmatch(r"[0-9a-f]{64}", value)
    return value


def revision(path):
    value = path.read_text(encoding="ascii").strip()
    assert re.fullmatch(r"[0-9a-f]{40}", value)
    return value


def invoke(probe, payload):
    return subprocess.run([probe], input=payload, text=True, capture_output=True, timeout=90)


def group(probe, name, domain, field, sources, rows, states=None):
    """Rows contain canonical bytes, UNKNOWN or MISSING; one field per partition."""
    assert rows and all(len(row) == len(sources) for row in rows)
    header = " ".join(str(x) for x in [len(sources), *(v for s in sources for v in
                      (s["source_id"], s["lineage_id"]))])
    payload = [header]
    for i, row in enumerate(rows):
        payload.append(" ".join([str(i), str(domain), str(field)] +
                               [v.hex() if isinstance(v, bytes) else v for v in row]))
    run = invoke(probe, "\n".join(payload)+"\n")
    assert run.returncode == 0, (name, run.returncode, run.stderr)
    output = run.stdout.splitlines()
    assert len(output) == len(rows)
    histogram, differences = {}, []
    counts = [{"known": 0, "unknown": 0, "missing": 0} for _ in sources]
    for i, (row, actual) in enumerate(zip(rows, output, strict=True)):
        # Independent verification of native group labels and lineage relation.
        first, labels, known, extent, conflict = {}, [], [], False, False
        for j, value in enumerate(row):
            if isinstance(value, bytes):
                labels.append(str(first.setdefault(value, j)))
                counts[j]["known"] += 1
                for k in known:
                    extent |= len(row[k]) != len(value)
                    conflict |= (sources[k]["lineage_id"] == sources[j]["lineage_id"]
                                 and row[k] != value)
                known.append(j)
            else:
                assert value in (UNKNOWN, MISSING)
                labels.append(value)
                counts[j]["unknown" if value == UNKNOWN else "missing"] += 1
        expected = [str(v) for v in (i, domain, field, len(known), len(first),
                                    int(extent), int(conflict))] + labels
        assert actual.split() == expected, (name, i, actual, expected)
        pattern = " ".join(labels)
        histogram[pattern] = histogram.get(pattern, 0) + 1
        if len(first) > 1 or extent or conflict:
            differences.append({"ordinal": i, "groups": labels,
                                "values_le": [v.hex() if isinstance(v, bytes) else v for v in row],
                                "extent_mismatch": extent, "lineage_conflict": conflict})
    result = {"name": name, "domain": domain, "field": field, "cases": len(rows),
              "sources": sources, "state_counts": counts, "group_patterns": histogram,
              "differences": differences, "protocol_sha256": sha(("\n".join(payload)+"\n").encode()),
              "native_groups_sha256": sha(run.stdout.replace("\r\n", "\n").encode())}
    if states is not None:
        result["explicit_unknown_reasons"] = states
    return result


def source(sid, lineage, name, **metadata):
    return dict(source_id=sid, lineage_id=lineage, name=name, **metadata)


def hardware():
    return source(8, 8, "physical_hardware", status="missing", reason="no matched capture")


def word(value, width=4):
    return value.to_bytes(width, "little")


def play_import(probe, root):
    assert revision(root / "source-revision.txt") == vu.PIN
    reference_revision = revision(root / "reference-revision.txt")
    assert (root / "post-build.diff").read_bytes() == b""
    rows = vu.cases()
    payload = "".join(" ".join(f"{x:08x}" for x in
                      (i, upper, *(x for reg in vectors for x in reg)))+"\n"
                      for i, (_, upper, vectors, _) in enumerate(rows)).encode("ascii")
    math_vf = [r[3] for r in rows]
    math_flags = [r[1] for r in flags.flag_expectations()]
    partitions, provenance = [], []
    for capture, pairs, fields in (("matched", 8, 16), ("flags", 10, 19)):
        d = root / capture
        report = read_json(d / "report.json")
        assert report["schema"] == ("original-vu1-peer-vf-v1" if pairs == 8
                                     else "original-vu1-peer-guest-flags-v1")
        assert (report["peer_status"], report["peer_revision"], report["peer_lineage"],
                report["unit"], report["pairs"], report["end_pair"], report["cases"],
                report["peer_required_termination"], report["peer_required_end_pc"]) == (
                "complete", vu.PIN, "play", "vu1", pairs, pairs-2, len(rows),
                "MIPS_EXCEPTION_VU_EBIT", pairs*8)
        assert (d / "fixtures.txt").read_bytes() == payload
        assert report["fixture_sha256"] == sha(payload)
        native_data, peer_data = ((d / f"{n}.stdout").read_bytes() for n in ("reference", "play"))
        native, peer = (vu.decode(data, len(rows), fields) for data in (native_data, peer_data))
        expected = math_vf if fields == 16 else [a+b for a,b in zip(math_vf, math_flags, strict=True)]
        assert native == expected
        sources = [
            source(1, 1, "independent_mathematical_projection", revision=reference_revision),
            source(2, 1, "native_reference", revision=reference_revision,
                   binary_sha256=require_hash(report["reference_executable_sha256"])),
            source(3, 2, "play", revision=vu.PIN,
                   binary_sha256=require_hash(report["peer_executable_sha256"]),
                   mode="VU1 isolated TestVm, toward-zero, upstream denormal handling"),
            hardware()]
        provenance.append({"capture": capture, "fixture_sha256": sha(payload),
                           "report_sha256": sha((d / "report.json").read_bytes()),
                           "native_stdout_sha256": sha(native_data), "peer_stdout_sha256": sha(peer_data),
                           "pairs": pairs, "end_pc": pairs*8, "termination": "MIPS_EXCEPTION_VU_EBIT"})
        for j in range(16):
            partitions.append(group(probe, f"vu1_{pairs}_vf{j//4}.{ 'xyzw'[j%4] }",
                                    pairs, j, sources,
                                    [(word(a[j]), word(b[j]), word(c[j]), MISSING)
                                     for a,b,c in zip(expected, native, peer, strict=True)]))
        if fields == 19:
            assert report["comparable_masks"] == [f"{x:08x}" for x in flags.MASKS]
            assert report["read_pairs"] == [5, 6, 7]
            assert report["read_lower_words"] == ["34052000", "2c2607ff", "38070000"]
            assert report["initial_vi"] == {"4":"ffff","5":"a5a5","6":"a5a5","7":"a5a5"}
            for j, mask in enumerate(flags.MASKS):
                k = 16+j
                # Raw excluded differences are observations, not supported comparisons.
                part = group(probe, "vu1_flag_raw_"+flags.FIELDS[j], 11, k, sources,
                             [(word(a[k]), word(b[k]), word(c[k]), MISSING)
                              for a,b,c in zip(expected, native, peer, strict=True)])
                part["scope"] = "raw observation only"
                partitions.append(part)
                part = group(probe, "vu1_flag_projected_"+flags.FIELDS[j], 12, k, sources,
                             [(word(a[k]&mask), word(b[k]&mask), word(c[k]&mask), MISSING)
                              for a,b,c in zip(expected, native, peer, strict=True)])
                part["comparable_mask"] = f"{mask:08x}"
                part["scope"] = "reset CLIP control only" if j == 2 else "supported sign/zero bits"
                partitions.append(part)
    return {"peer":"play", "provenance":provenance, "partitions":partitions,
            "lineage_note":"native and independent mathematics conservatively share project lineage; "
                           "eight- and ten-pair observations are separate coordinates, not independent samples"}


def native_integer(probe, rows):
    payload = "".join(" ".join(f"{v:016x}" for v in
                      [opcode, *(limb for reg in regs for limb in (reg&qemu.M64, reg>>64))])+"\n"
                      for _,opcode,regs,_ in rows)
    run = invoke(probe, payload)
    assert run.returncode == 0, run.stderr
    out = run.stdout.splitlines()
    assert len(out) == len(rows)
    values = []
    for (name, _, _, want), line in zip(rows,out,strict=True):
        actual, low, high = line.split()
        assert actual == name and re.fullmatch("[0-9a-f]{16}", low) and re.fullmatch("[0-9a-f]{16}", high)
        value = int(low,16) | (int(high,16)<<64)
        assert value == want
        values.append(value)
    return values


def qemu_import(probe, integer, root, importer_revision):
    assert revision(root / "source-revision.txt") == qemu.PIN
    capture_revision = revision(root / "reference-revision.txt")
    assert (root / "post-build.diff").read_bytes() == b""
    assert (root / "submodules.txt").read_bytes() == (root / "post-build-submodules.txt").read_bytes()
    d = root / "matched"
    report = read_json(d / "report.json")
    assert (report["schema"],report["peer_revision"],report["peer_lineage"],report["target"],
            report["elf_flags"],report["mode"],report["scalar_fields"]) == (
            "original-r5900-linux-user-v1",qemu.PIN,"qemu","mips64el-linux-user",
            f"{qemu.FLAGS:08x}","n64 Linux-user","low64 only")
    binary = require_hash(report["binary_sha256"])
    assert (root / "executable.sha256").read_text().split()[0] == binary
    rows = qemu.corpus()
    assert report["scalar_cases_per_mode"] == len(rows)
    assert report["scalar_cases"] == [{"name":n,"word":f"{op:08x}",
             "inputs_low64":[f"{v&qemu.M64:016x}" for v in regs],
             "expected_low64":f"{want&qemu.M64:016x}"} for n,op,regs,want in rows]
    # The ELF initializes only the low halves. Match those inputs for the native scalar projection.
    scalar = [qemu.case(n,((op>>21)&31,(op>>16)&31,(op>>11)&31),
                       tuple(v&qemu.M64 for v in regs)) for n,op,regs,_ in rows]
    native = native_integer(integer, scalar)
    image, expected = qemu.scalar_fixture(rows)
    packed = [qemu.case(n,(1,2,3),(0x1234,0x5678,0)) for n in qemu.PACKED]
    native_packed = native_integer(integer, packed)
    copy, copy_expected = qemu.copy_fixture()
    generic, _ = qemu.copy_fixture(qemu.FLAGS & ~0x00ff0000)
    fixtures = {"scalar-auto":image,"scalar-explicit":image,"copy-auto":copy,
                "copy-explicit":copy,"generic-copy":generic}
    fixtures.update({r[0]:qemu.scalar_fixture([r])[0] for r in packed})
    results = {r["fixture"]:r for r in report["results"]}
    assert len(results) == len(report["results"]) and results.keys() == fixtures.keys()
    provenance = []
    for name, fixture in fixtures.items():
        result = results[name]
        raw = (d / (name+".stdout")).read_bytes()
        assert (d / (name+".elf")).read_bytes() == fixture
        assert result["sha256"] == sha(fixture) and result["actual_hex"] == raw.hex()
        assert result["mode"] == ("auto" if name.endswith("-auto") or name=="generic-copy" else "explicit")
        if name.startswith(("scalar-","copy-")):
            want = expected if name.startswith("scalar-") else copy_expected
            assert result["status"] == "complete" and result["returncode"] == 0
            assert result["expected_hex"] == want.hex() and len(raw) == len(want)
        else:
            assert result["status"] == "unsupported" and result["returncode"] == -4 and not raw
            assert result["expected_hex"] == ""
        provenance.append({"fixture":name,"sha256":sha(fixture),"stdout_sha256":sha(raw),
                           "status":result["status"],"returncode":result["returncode"],
                           "mode":result["mode"]})
    sources = [
        source(1,1,"independent_mathematical_projection",revision=importer_revision),
        source(2,1,"native_reference",revision=importer_revision,
               binary_sha256=sha(Path(integer).read_bytes())),
        source(4,3,"qemu_auto",revision=qemu.PIN,binary_sha256=binary,mode="n64 ELF-selected R5900"),
        source(5,3,"qemu_explicit",revision=qemu.PIN,binary_sha256=binary,mode="n64 explicit R5900"),
        hardware()]
    auto, explicit = [bytes.fromhex(results["scalar-"+mode]["actual_hex"]) for mode in ("auto","explicit")]
    partitions = [group(probe,"r5900_scalar_low64",20,0,sources,
                        [(expected[i*8:i*8+8],word(v&qemu.M64,8),auto[i*8:i*8+8],
                          explicit[i*8:i*8+8],MISSING) for i,v in enumerate(native)])]
    partitions.append(group(probe,"r5900_packed_unsupported",21,0,sources,
                            [(word(r[3],16),word(v,16),MISSING,UNKNOWN,MISSING)
                             for r,v in zip(packed,native_packed,strict=True)],
                            [{"ordinal":i,"source_id":5,"reason":"unsupported_SIGILL",
                              "instruction":r[0],"fixture_sha256":results[r[0]]["sha256"]}
                             for i,r in enumerate(packed)]))
    ca,ce = [bytes.fromhex(results["copy-"+mode]["actual_hex"]) for mode in ("auto","explicit")]
    partitions.append(group(probe,"r5900_copy_control",22,0,sources,
                            [(copy_expected[i:i+8],MISSING,ca[i:i+8],ce[i:i+8],MISSING)
                             for i in (0,8)]))
    return {"peer":"qemu","capture_revision":capture_revision,"report_sha256":sha((d/"report.json").read_bytes()),
            "provenance":provenance,"partitions":partitions,
            "lineage_note":"auto and explicit use the same binary/lineage; unsupported has no numeric value; "
                           "generic control is capability evidence, not an R5900 numeric observation"}


def self_test(probe):
    sources = [source(1,1,"math"),source(2,1,"native"),source(3,2,"peer"),hardware()]
    r = group(probe,"synthetic",99,0,sources,[(b"a",b"a",b"b",MISSING),
        (b"a",b"b",UNKNOWN,MISSING),(b"a",b"ab",b"a",MISSING),
        (UNKNOWN,MISSING,b"a",MISSING)])
    assert len(r["differences"]) == 3
    assert r["differences"][1]["lineage_conflict"]
    assert r["differences"][2]["extent_mismatch"]
    assert r["state_counts"][-1]["missing"] == 4
    for bad in ("", "0\n", "2 1 1 1 2\n0 1 0 aa bb\n",
                "1 1 1\n0 0 0 z0\n","1 1 1\n0 0 0 -\n",
                "1 1 1\n0 0 0 a\n","1 1 1\n0 0 0 aa\n0 0 0 aa\n",
                "2 1 1 2 2\n0 0 0 aa\n","1 1 1\n0 0 0 aa extra\n"):
        p = invoke(probe,bad)
        assert p.returncode != 0 and not p.stdout
    print("native multi-oracle transport and independent group checks passed")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--probe",required=True)
    p.add_argument("--integer")
    p.add_argument("--play",type=Path)
    p.add_argument("--qemu",type=Path)
    p.add_argument("--revision")
    p.add_argument("--output",type=Path)
    args = p.parse_args()
    self_test(args.probe)
    if not (args.play or args.qemu):
        return
    assert args.output and args.revision and re.fullmatch("[0-9a-f]{40}",args.revision)
    reports = []
    if args.play:
        reports.append(play_import(args.probe,args.play))
    if args.qemu:
        assert args.integer
        reports.append(qemu_import(args.probe,args.integer,args.qemu,args.revision))
    result = {"schema":"original-peer-multi-oracle-v1","importer_revision":args.revision,
              "comparator_sha256":sha(Path(args.probe).read_bytes()),"peers":reports,
              "note":"group labels are source array indices, never votes or hardware proof"}
    args.output.write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    for report in reports:
        print(report["peer"],"partitions",len(report["partitions"]),
              "differing coordinates",sum(len(x["differences"]) for x in report["partitions"]))


if __name__ == "__main__":
    main()
