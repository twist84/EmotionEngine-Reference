"""Original masked and scalar-Q VCL controls; narrow independent exact-value evaluator."""
import argparse
from fractions import Fraction
import hashlib
import json
from pathlib import Path
import re
import subprocess

CASES = {
    "mask": (["add.xy result, aa, bb"], "out_vf.xy result(vf03)", "xy"),
    "q": (["div Q, aax, bbx", "mulq result, aa, Q"], "out_vf result(vf03)", "xyzw"),
    "p": (["esum P, aa", "mfp.xyzw result, P"], "out_vf result(vf03)", "xyzw"),
}
INPUTS = [([4, -2, 1, 0], [2, 6, 3, -1]), ([-2, 1, -4, 8], [4, -2, 0, 3]),
          ([0, 7, -3, 1], [1, 2, 4, 8])]
MNEMONIC = re.compile(r"(?<![\w.])(?:nop|add|sub|mulq|mul|move|div|waitq|esum|mfp|waitp)"
                      r"(?:\.[xyzw]+|\[[a-z]+\])*(?=\s|$)", re.I)
REG = re.compile(r"vf(\d{1,2})(?:\.?([xyzw]+))?$", re.I)


def parse(listing):
    rows = []
    for line in listing.splitlines():
        line = line.split(";", 1)[0].split("//", 1)[0].strip()
        if not line or line.startswith((".", "#")) or line.endswith(":"):
            continue
        matches = list(MNEMONIC.finditer(line))
        if len(matches) != 2 or matches[0].start() != 0:
            raise ValueError("unsupported row: " + line)
        row = []
        for i, match in enumerate(matches):
            text = match.group().lower()
            end = matches[i + 1].start() if i == 0 else len(line)
            flags = "".join(re.findall(r"\[([a-z]+)\]", text))
            name = re.sub(r"\[[a-z]+\]", "", text)
            op, _, mask = name.partition(".")
            args = [s.strip().lower() for s in line[match.end():end].split(",")]
            if args == [""]:
                args = []
            if len(args) != {"nop": 0, "waitq": 0, "waitp": 0, "esum": 2, "mfp": 2, "move": 2, "div": 3,
                             "add": 3, "sub": 3, "mul": 3, "mulq": 3}[op]:
                raise ValueError("wrong operand count: " + line)
            if flags.replace("e", "") or ("e" in flags and i != 0):
                raise ValueError("unsupported flag: " + line)
            row.append((op, mask or "xyzw", args, "e" in flags))
        rows.append(row)
    if not rows:
        raise ValueError("empty listing")
    return rows


def reg(text):
    m = REG.fullmatch(text)
    if not m or int(m.group(1)) >= 32:
        raise ValueError("unsupported vector operand: " + text)
    return int(m.group(1)), m.group(2) or ""


def evaluate(rows, a, b, wanted):
    regs = {0: [Fraction(x) for x in [0, 0, 0, 1]],
            1: list(map(Fraction, a)), 2: list(map(Fraction, b))}
    q = None
    p_value = None
    for row in rows:
        writes = {}
        new_q = None
        new_p = None
        for op, mask, args, _ in row:
            if op in ("nop", "waitq", "waitp"):
                continue
            if op == "div":
                if args[0] != "q":
                    raise ValueError("unexpected DIV destination")
                (s, f), (t, g) = reg(args[1]), reg(args[2])
                if len(f) != 1 or len(g) != 1:
                    raise ValueError("unsupported scalar fields")
                new_q = regs[s]["xyzw".index(f)] / regs[t]["xyzw".index(g)]
                continue
            if op == "esum":
                src, field = reg(args[1])
                if args[0] != "p" or field:
                    raise ValueError("unsupported ESUM operands")
                new_p = sum(regs[src])
                continue
            dst, dst_mask = reg(args[0])
            if op == "mfp":
                if args[1] != "p" or p_value is None:
                    raise ValueError("unknown P")
                if dst and dst in writes:
                    raise ValueError("same-register pair writes unsupported")
                value = list(regs.get(dst, [None] * 4))
                for lane, field in enumerate("xyzw"):
                    if field in (dst_mask or mask):
                        value[lane] = p_value
                if dst:
                    writes[dst] = value
                continue
            src, src_mask = reg(args[1])
            if dst_mask:
                if mask != "xyzw" and mask != dst_mask:
                    raise ValueError("conflicting destination fields")
                mask = dst_mask
            if src_mask and src_mask != mask:
                raise ValueError("unsupported source fields")
            if op == "mulq":
                if args[2] != "q" or q is None:
                    raise ValueError("unknown Q")
            elif op != "move":
                rhs, rhs_mask = reg(args[2])
                if rhs_mask and rhs_mask != mask:
                    raise ValueError("unsupported right fields")
            if dst and dst in writes:
                raise ValueError("same-register pair writes unsupported")
            value = list(regs.get(dst, [None] * 4))
            for lane, field in enumerate("xyzw"):
                if field not in mask:
                    continue
                left = regs[src][lane]
                if op == "move":
                    value[lane] = left
                elif op == "mulq":
                    value[lane] = left * q
                else:
                    right = regs[rhs][lane]
                    value[lane] = {"add": lambda: left + right, "sub": lambda: left - right,
                                   "mul": lambda: left * right}[op]()
            if dst:
                writes[dst] = value
        regs.update(writes)
        if new_q is not None:
            q = new_q
        if new_p is not None:
            p_value = new_p
    return [float(regs[3]["xyzw".index(field)]) for field in wanted]


def structure(rows, fixture):
    end = [i for i, row in enumerate(rows) if row[0][3]]
    producer = [i for i, row in enumerate(rows) if any(x[0] == "div" for x in row)]
    waits = [i for i, row in enumerate(rows) if any(x[0] == "waitq" for x in row)]
    uses = [i for i, row in enumerate(rows) if any(x[0] == "mulq" for x in row)]
    # OpenVCL may pad the listing after E+delay. Accept only pure NOP
    # padding; do not execute it as part of the terminated program.
    end_ok = (len(end) == 1 and end[0] + 1 < len(rows) and
              all(op[0] == "nop" for row in rows[end[0] + 2:] for op in row))
    q_status = "not_applicable" if fixture != "q" and not producer and not uses else "invalid"
    if fixture == "q" and len(producer) == len(uses) == 1 and producer[0] < uses[0]:
        if uses[0] - producer[0] >= 7:
            q_status = "minimum_row_gap"
        elif any(producer[0] < w < uses[0] for w in waits):
            q_status = "prior_wait"
        elif uses[0] in waits:
            q_status = "same_pair_wait_unresolved"
    p_producers = [i for i, row in enumerate(rows) if any(x[0] == "esum" for x in row)]
    p_waits = [i for i, row in enumerate(rows) if any(x[0] == "waitp" for x in row)]
    p_uses = [i for i, row in enumerate(rows) if any(x[0] == "mfp" for x in row)]
    p_status = "not_applicable" if fixture != "p" and not p_producers and not p_uses else "invalid"
    if fixture == "p" and len(p_producers) == len(p_uses) == 1 and p_producers[0] < p_uses[0]:
        if any(p_producers[0] < w < p_uses[0] for w in p_waits):
            p_status = "prior_wait"
        else:
            p_status = "readiness_unresolved"
    return {"p_producers": p_producers, "p_waits": p_waits, "p_consumers": p_uses,
            "p_order_status": p_status,
            "issue_rows": len(rows), "end_rows": end, "q_producers": producer,
            "q_waits": waits, "q_consumers": uses, "end_ok": end_ok,
            "q_order_status": q_status,
            "q_order_ok": q_status in ("not_applicable", "minimum_row_gap", "prior_wait")}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--oxide", type=Path, required=True)
    parser.add_argument("--openvcl", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    records = []
    for fixture, (body, exit_decl, wanted) in CASES.items():
        src = args.output / (fixture + ".vcl")
        src.write_text("\n".join([".init_vf_all", "--enter", "in_vf aa(vf01)",
                                 "in_vf bb(vf02)", "--endenter", *body,
                                 "--exit", exit_decl, "--endexit", ""]), encoding="utf-8")
        for compiler, exe in (("oxide", args.oxide), ("openvcl", args.openvcl)):
            stem = args.output / (fixture + "-" + compiler)
            out = stem.with_suffix(".vsm")
            if compiler == "oxide":
                command = [str(exe.resolve()), "--fix=end", "-o" + str(out.resolve()), str(src.resolve())]
            else:
                command = [str(exe.resolve()), str(src.resolve()), "-o", str(out.resolve())]
            run = subprocess.run(command, capture_output=True, timeout=60, check=False)
            stem.with_suffix(".stdout").write_bytes(run.stdout)
            stem.with_suffix(".stderr").write_bytes(run.stderr)
            record = {"fixture": fixture, "compiler": compiler, "exit": run.returncode,
                      "input_sha256": hashlib.sha256(src.read_bytes()).hexdigest(), "passed": False}
            if run.returncode == 0 and out.exists():
                try:
                    rows = parse(out.read_text(encoding="utf-8"))
                    record.update(structure(rows, fixture))
                    checks = []
                    for a, b in INPUTS:
                        expected = ([a[i] + b[i] for i in range(2)] if fixture == "mask"
                                    else [float(Fraction(a[0], b[0]) * x) for x in a])
                        if fixture == "p":
                            expected = [sum(a)] * 4
                        checks.append({"a": a, "b": b, "expected": expected,
                                       "observed": evaluate(rows[:record["end_rows"][0] + 2], a, b, wanted) if record["end_ok"] else []})
                    record["comparisons"] = checks
                    # A recognized same-pair wait is an observation, not an accepted
                    # timing result. This gate checks arithmetic and listing structure.
                    record["passed"] = record["end_ok"] and record["q_order_status"] != "invalid" and record["p_order_status"] != "invalid" and all(
                        row["expected"] == row["observed"] for row in checks)
                except (ValueError, KeyError, IndexError, TypeError, ZeroDivisionError) as exc:
                    record["unsupported"] = str(exc)
            records.append(record)
    passed = all(row["passed"] for row in records)
    report = {"schema_version": 1, "passed": passed, "records": records}
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
