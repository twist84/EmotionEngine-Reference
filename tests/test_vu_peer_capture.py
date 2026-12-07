"""Matched original VU1 microprograms; raw VF-only observations, not silicon proof."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile

from test_vu_exact_micro_oracle import VF0, corpus, expected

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
