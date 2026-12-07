"""Matched guest-visible VU1 flag reads, retaining unsupported bits separately."""
import argparse
import json
from pathlib import Path
import tempfile

from test_vu_exact_micro_oracle import corpus, expected
from test_vu_peer_capture import PIN, cases, decode, digest, execute

MASKS = (0xff, 0xc3, 0xfff)
FIELDS = ("fmand", "fsand", "fcget")


def flag_expectations():
    values = []
    index = 0
    for name, code, width, unit, mask, layout, vectors, upper in corpus():
        if unit != 1:
            continue
        if index % 16 in (0, 15):
            mac = expected(name, code, width, mask, layout, vectors)[4] if width is None else 0
            summary = sum(1 << group for group in range(4) if mac & (0xf << (group * 4)))
            values.append((upper, [mac, summary | (summary << 6), 0]))
        index += 1
    return values


def run(native, peer, out):
    out.mkdir(parents=True, exist_ok=True)
    rows = cases()
    flags = flag_expectations()
    assert len(flags) == len(rows)
    payload = "".join(" ".join(f"{x:08x}" for x in
                      (i, upper, *(x for reg in vectors for x in reg))) + "\n"
                      for i, (_, upper, vectors, _) in enumerate(rows)).encode("ascii")
    (out / "fixtures.txt").write_bytes(payload)
    reference = execute(native, payload, out, "reference", len(rows), flags=True)
    for i, ((_, upper, _, vf), (flag_upper, want_flags), actual) in enumerate(
            zip(rows, flags, reference, strict=True)):
        assert upper == flag_upper
        if actual != vf + want_flags:
            raise AssertionError((i, vf + want_flags, actual))
    report = {
        "schema": "original-vu1-peer-guest-flags-v1",
        "unit": "vu1", "pairs": 10, "end_pair": 8,
        "read_pairs": [5, 6, 7], "read_lower_words": ["34052000", "2c2607ff", "38070000"],
        "initial_vi": {"4": "ffff", "5": "a5a5", "6": "a5a5", "7": "a5a5"},
        "fields": FIELDS, "comparable_masks": [f"{x:08x}" for x in MASKS],
        "comparison_scope": "MAC sign/zero, STATUS sign/zero current/sticky, FCGET low12 reset control",
        "excluded": "MAC U/O, STATUS other bits, full CLIP history, exact latency, hardware correctness",
        "cases": len(rows), "fixture_sha256": digest(out / "fixtures.txt"),
        "reference_executable_sha256": digest(native), "reference_lineage": "ee_reference",
        "peer_status": "not_run", "raw_differences": [], "by_operation": {}
    }
    if peer:
        observed = execute(peer, payload, out, "play", len(rows), flags=True)
        report.update(peer_status="complete", peer_revision=PIN, peer_lineage="play",
                      peer_executable_sha256=digest(peer), peer_rounding="toward_zero",
                      peer_denormals="upstream FpUtils setting",
                      peer_required_termination="MIPS_EXCEPTION_VU_EBIT", peer_required_end_pc=80)
        for i, (a, b) in enumerate(zip(reference, observed, strict=True)):
            name = rows[i][0]
            count = report["by_operation"].setdefault(
                name, {"cases": 0, "vf_differing_words": 0,
                       "raw_flag_differences": [0, 0, 0], "comparable_differences": [0, 0, 0]})
            count["cases"] += 1
            vf_diff = [j for j in range(16) if a[j] != b[j]]
            count["vf_differing_words"] += len(vf_diff)
            raw = [j for j in range(3) if a[16+j] != b[16+j]]
            comparable = [j for j in raw if (a[16+j] ^ b[16+j]) & MASKS[j]]
            for j in raw:
                count["raw_flag_differences"][j] += 1
            for j in comparable:
                count["comparable_differences"][j] += 1
            # Retain full raw observations even for excluded bits.
            if raw or vf_diff:
                report["raw_differences"].append({
                    "ordinal": i, "operation": name, "vf_fields": vf_diff,
                    "raw_flag_fields": raw, "comparable_flag_fields": comparable,
                    "reference": [f"{x:08x}" for x in a],
                    "peer": [f"{x:08x}" for x in b]})
    (out / "report.json").write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    print(f"{len(rows)} complete native flag programs; peer={report['peer_status']}; "
          f"raw differing cases={len(report['raw_differences'])}")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--native", required=True)
    p.add_argument("--peer")
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    good = ("00000000 " + "00000000 "*19 + "\n").encode()
    assert len(decode(good, 1, 19)[0]) == 19
    for bad in (good[:-12], good+good, good.replace(b"00000000", b"00000001", 1)):
        try:
            decode(bad, 1, 19)
        except ValueError:
            pass
        else:
            raise AssertionError("accepted invalid flag capture")
    if args.output:
        run(args.native, args.peer, args.output)
    else:
        with tempfile.TemporaryDirectory() as d:
            run(args.native, args.peer, Path(d))


if __name__ == "__main__":
    main()
