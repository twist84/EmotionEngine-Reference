"""Matched original VU1 microprograms; raw VF-only observations, not silicon proof."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile

from test_vu_exact_micro_oracle import VF0, OPS, corpus, expected

PIN = "1f27232772e484bfb79364b751b84f41f4c87481"
WORD = re.compile(r"[0-9a-fA-F]{8}\Z")


def cases():
    result = []
    index = 0
    for name, code, width, unit, mask, layout, vectors, upper in corpus():
        if unit != 1:
            continue
        # First directed and last pseudorandom vector in each context.
        if index % 16 in (0, 15):
            dest = layout[-1]
            snapshot = [list(reg) for reg in (VF0, *vectors)]
            snapshot[dest] = list(expected(name, code, width, mask, layout, vectors)[:4])
            result.append((name, upper, vectors, [x for reg in snapshot for x in reg]))
        index += 1
    assert len(result) == 2880
    return result


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def decode(data, count, words=16):
    rows = data.decode("ascii").splitlines()
    if len(rows) != count:
        raise ValueError(f"extent {len(rows)} != {count}")
    result = []
    for ordinal, row in enumerate(rows):
        fields = row.split()
        if len(fields) != words + 1 or not all(WORD.fullmatch(x) for x in fields):
            raise ValueError(f"invalid row {ordinal}")
        values = [int(x, 16) for x in fields]
        if values[0] != ordinal:
            raise ValueError(f"ordinal mismatch {ordinal}")
        result.append(values[1:])
    return result


def execute(tool, payload, directory, name, count, flags=False):
    try:
        p = subprocess.run([tool] + (["--flags"] if flags else []), input=payload, capture_output=True, timeout=180)
    except subprocess.TimeoutExpired as exc:
        (directory / f"{name}.stdout").write_bytes(exc.stdout or b"")
        (directory / f"{name}.stderr").write_bytes(exc.stderr or b"")
        raise
    (directory / f"{name}.stdout").write_bytes(p.stdout)
    (directory / f"{name}.stderr").write_bytes(p.stderr)
    if p.returncode:
        raise RuntimeError(f"{name} exit {p.returncode}")
    return decode(p.stdout, count, 19 if flags else 16)


def targeted_cases(original):
    ftoi = (797, 809, 845, 857, 865, 867, 877, 879, 889, 891, 893, 901,
            903, 905, 913, 915, 925, 927, 937, 939, 941, 949, 951, 953)
    old = sorted([x + delta for x in ftoi for delta in (0, 192, 384, 576)] +
                 [1951, 1963, 1999, 2011, 2023, 2035, 2047, 2059, 2071, 2083, 2095, 2107])
    rows = [(name, upper, vectors, want, ordinal)
            for ordinal in old for name, upper, vectors, want in [original[ordinal]]]
    assert len(rows) == 108 and all(x[0].startswith("ftoi") or x[0] == "mul" for x in rows)
    sentinel = (0x3f123456, 0xbf234567, 0x12345678, 0x87654321)

    def append(name, code, width, mask, layout, vectors):
        if width is not None:
            fs, dest = layout
            upper = code | dest << 16 | fs << 11 | mask << 21
        else:
            fs, ft, dest = layout
            upper = code | dest << 6 | fs << 11 | ft << 16 | mask << 21
        snapshot = [list(reg) for reg in (VF0, *vectors)]
        snapshot[dest] = list(expected(name, code, width, mask, layout, vectors)[:4])
        rows.append((name, upper, vectors, [x for reg in snapshot for x in reg], None))

    for name, code, width in OPS:
        if name.startswith("ftoi"):
            # 2^(31-width) is the signed fixed-point conversion boundary.
            threshold = (127 + 31 - width) << 23
            for delta in (-2, -1, 0, 1, 2):
                for sign in (0, 0x80000000):
                    word = (threshold + delta) | sign
                    vectors = ((word,) * 4, sentinel, sentinel)
                    for mask in (8, 5, 15):
                        for layout in ((1, 2), (1, 1)):
                            append(name, code, width, mask, layout, vectors)
        elif name == "mul":
            for lhs, rhs in ((0x7f7fffff, 0x3f800000),
                             (0x7fffffff, 0x3f800000),
                             (0x7f7fffff, 0x40000000),
                             (0x7fffffff, 0x40000000)):
                for sign_a in (0, 0x80000000):
                    for sign_b in (0, 0x80000000):
                        vectors = (((lhs | sign_a),) * 4, ((rhs | sign_b),) * 4, sentinel)
                        for mask in (8, 5, 15):
                            for layout in ((1, 2, 3), (1, 2, 1), (1, 2, 2)):
                                append(name, code, width, mask, layout, vectors)
    assert len(rows) == 492
    return rows


def run_targeted(native, peer, out, original):
    out.mkdir(parents=True, exist_ok=True)
    rows = targeted_cases(original)
    payload = "".join(" ".join(f"{x:08x}" for x in
                      (i, upper, *(x for reg in vectors for x in reg))) + "\n"
                      for i, (_, upper, vectors, _, _) in enumerate(rows)).encode("ascii")
    (out / "fixtures.txt").write_bytes(payload)
    reference = execute(native, payload, out, "reference", len(rows), flags=True)
    observed = execute(peer, payload, out, "play", len(rows), flags=True)
    observations = []
    for i, ((name, upper, vectors, want, prior), a, b) in enumerate(zip(rows, reference, observed, strict=True)):
        assert a[:16] == want, (i, name, want, a)
        observations.append({"ordinal": i, "original_ordinal": prior, "operation": name,
            "upper": f"{upper:08x}", "input_vf": [[f"{x:08x}" for x in reg] for reg in vectors],
            "reference": [f"{x:08x}" for x in a], "peer": [f"{x:08x}" for x in b],
            "different_fields": [j for j in range(19) if a[j] != b[j]]})
    report = {"schema": "vu1-discrepancy-witness-v1", "peer_revision": PIN,
        "pairs": 10, "fields": [f"vf{r}.{lane}" for r in range(4) for lane in "xyzw"] +
        ["FMAND", "FSAND", "FCGET"], "fixture_sha256": digest(out / "fixtures.txt"),
        "reference_executable_sha256": digest(native), "peer_executable_sha256": digest(peer),
        "original_cases": 108, "new_cases": len(rows) - 108, "observations": observations}
    (out / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    print("targeted VU", len(rows), "programs;",
          sum(bool(x["different_fields"]) for x in observations), "differing programs")


def run(native, peer, out):
    out.mkdir(parents=True, exist_ok=True)
    rows = cases()
    payload = "".join(" ".join(f"{x:08x}" for x in
                      (i, upper, *(x for reg in vectors for x in reg)))+"\n"
                      for i, (_, upper, vectors, _) in enumerate(rows)).encode("ascii")
    (out / "fixtures.txt").write_bytes(payload)
    reference = execute(native, payload, out, "reference", len(rows))
    counts = {}
    for i, ((name, _, _, want), actual) in enumerate(zip(rows, reference, strict=True)):
        if want != actual:
            raise AssertionError((i, name, want, actual))
        counts.setdefault(name, {"cases": 0, "different_cases": 0, "different_words": 0})["cases"] += 1
    report = {"schema": "original-vu1-peer-vf-v1", "unit": "vu1",
              "checkpoint": "after E delay pair", "pairs": 8,
              "lower_nop": "8000033c", "upper_nop": "000002ff", "end_pair": 6,
              "fields": [f"vf{r}.{lane}" for r in range(4) for lane in "xyzw"],
              "cases": len(rows), "fixture_sha256": digest(out / "fixtures.txt"),
              "reference_executable_sha256": digest(native), "reference_lineage": "ee_reference",
              "peer_status": "not_run", "by_operation": counts, "differences": []}
    if peer:
        observed = execute(peer, payload, out, "play", len(rows))
        report.update(peer_status="complete", peer_revision=PIN, peer_lineage="play",
                      peer_executable_sha256=digest(peer), peer_rounding="toward_zero",
                      peer_denormals="upstream FpUtils setting",
                      peer_required_termination="MIPS_EXCEPTION_VU_EBIT",
                      peer_required_end_pc=64)
        for i, (a, b) in enumerate(zip(reference, observed, strict=True)):
            fields = [j for j in range(16) if a[j] != b[j]]
            if fields:
                op = rows[i][0]
                counts[op]["different_cases"] += 1
                counts[op]["different_words"] += len(fields)
                report["differences"].append({"ordinal": i, "operation": op, "fields": fields,
                                              "reference": [f"{x:08x}" for x in a],
                                              "peer": [f"{x:08x}" for x in b]})
    (out / "report.json").write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    print(f"{len(rows)} complete reference programs; peer={report['peer_status']}; "
          f"different_cases={len(report['differences'])}")
    if peer:
        run_targeted(native, peer, out / "targeted", rows)
    # Differences are evidence, not a failed numerical gate. Incomplete
    # output, process failure or invalid reference projections are failures.


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--native", required=True)
    p.add_argument("--peer")
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    # Missing, truncated, duplicated and out-of-order rows cannot compare equal.
    good = ("00000000 " + "00000000 "*16 + "\n").encode()
    assert len(decode(good, 1)) == 1
    for bad, n in ((b"", 1), (good, 2), (good+good, 2), (good[:-12], 1),
                   (good.replace(b"00000000", b"zzzzzzzz", 1), 1)):
        try:
            decode(bad, n)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted invalid capture")
    if args.output:
        run(args.native, args.peer, args.output)
    else:
        with tempfile.TemporaryDirectory() as d:
            run(args.native, args.peer, Path(d))


if __name__ == "__main__":
    main()
