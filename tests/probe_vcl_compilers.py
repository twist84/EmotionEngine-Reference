"""Original VCL inputs and independent narrow paired-assembly value checks."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

CASES = {
    "chain": (["add temp, aa, bb", "mul result, temp, aa"],
              lambda a, b: [(x + y) * x for x, y in zip(a, b)]),
    "diamond": (["add temp, aa, bb", "sub other, aa, bb",
                 "mul result, temp, other"],
                lambda a, b: [(x + y) * (x - y) for x, y in zip(a, b)]),
    "independent": (["mul temp, aa, bb", "add other, aa, bb",
                     "sub result, temp, other"],
                    lambda a, b: [x * y - x - y for x, y in zip(a, b)]),
}
VECTORS = [([1, 2, 3, 4], [4, 3, 2, 1]), ([-3, 0, 2, -1], [1, -2, 3, 0]),
           ([0, 1, -1, 2], [0, 1, -1, -2])]
MNEMONIC = re.compile(r"(?<![\w.])(?:nop|add|sub|mul|move)(?:\.[xyzw]+)?(?:\[[a-z]+\])?(?=\s|$)", re.I)


def parse(text):
    rows = []
    for line in text.splitlines():
        line = line.split(";", 1)[0].split("//", 1)[0].strip()
        if not line or line.startswith((".", "#")) or line.endswith(":"):
            continue
        matches = list(MNEMONIC.finditer(line))
        if len(matches) != 2 or matches[0].start() != 0:
            raise ValueError("unsupported assembly row: " + line)
        row = []
        for i, match in enumerate(matches):
            end = matches[i + 1].start() if i == 0 else len(line)
            name = match.group().lower().split("[", 1)[0]
            op, _, mask = name.partition(".")
            if mask and mask != "xyzw":
                raise ValueError("unsupported partial vector mask: " + name)
            operands = line[match.end():end].strip()
            regs = []
            if operands:
                for operand in operands.split(","):
                    register = re.fullmatch(r"vf(\d{1,2})(?:\.xyzw)?", operand.strip(), re.I)
                    if not register or int(register.group(1)) >= 32:
                        raise ValueError("unsupported operand: " + operand)
                    regs.append(int(register.group(1)))
            if len(regs) != {"nop": 0, "move": 2, "add": 3, "sub": 3, "mul": 3}[op]:
                raise ValueError("wrong operand count")
            row.append((op, regs))
        rows.append(row)
    if not rows:
        raise ValueError("no paired rows")
    return rows


def evaluate(rows, a, b):
    regs = {0: [0, 0, 0, 1], 1: a, 2: b}
    for row in rows:
        writes = {}
        for op, args in row:
            if op == "nop":
                continue
            dst, src = args[:2]
            left = regs[src]
            if op == "move":
                value = left
            else:
                right = regs[args[2]]
                fn = {"add": lambda x, y: x + y, "sub": lambda x, y: x - y,
                      "mul": lambda x, y: x * y}[op]
                value = [fn(x, y) for x, y in zip(left, right)]
            if dst and dst in writes:
                raise ValueError("multiple writes to one vector in a pair")
            if dst:
                writes[dst] = value
        regs.update(writes)
    return regs[3]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--oxide", type=Path, required=True)
    parser.add_argument("--openvcl", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    results = []
    for name, (body, expected) in CASES.items():
        src = args.output / (name + ".vcl")
        src.write_text("\n".join([".init_vf_all", "--enter", "in_vf aa(vf01)",
                                 "in_vf bb(vf02)", "--endenter", *body,
                                 "--exit", "out_vf result(vf03)", "--endexit", ""]),
                       encoding="utf-8")
        for compiler, executable in (("oxide", args.oxide), ("openvcl", args.openvcl)):
            stem = args.output / (name + "-" + compiler)
            out = stem.with_suffix(".vsm")
            if compiler == "oxide":
                command = [str(executable.resolve()), "-o" + str(out.resolve()),
                           str(src.resolve())]
            else:
                command = [str(executable.resolve()), str(src.resolve()), "-o",
                           str(out.resolve())]
            run = subprocess.run(command, capture_output=True, timeout=60, check=False)
            stem.with_suffix(".stdout").write_bytes(run.stdout)
            stem.with_suffix(".stderr").write_bytes(run.stderr)
            record = {"fixture": name, "compiler": compiler, "exit": run.returncode,
                      "source_sha256": hashlib.sha256(src.read_bytes()).hexdigest()}
            if run.returncode == 0 and out.exists():
                try:
                    rows = parse(out.read_text(encoding="utf-8"))
                    record["issue_rows"] = len(rows)
                    record["comparisons"] = [
                        {"a": a, "b": b, "expected": expected(a, b),
                         "observed": evaluate(rows, a, b)} for a, b in VECTORS]
                    record["passed"] = all(x["expected"] == x["observed"]
                                           for x in record["comparisons"])
                except (ValueError, KeyError, UnicodeError) as exc:
                    record["unsupported"] = str(exc)
            results.append(record)
    passed = all(row.get("passed", False) for row in results)
    report = {"schema_version": 1, "passed": passed, "records": results,
              "executables": {name: hashlib.sha256(path.read_bytes()).hexdigest()
                              for name, path in (("oxide", args.oxide), ("openvcl", args.openvcl))}}
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
