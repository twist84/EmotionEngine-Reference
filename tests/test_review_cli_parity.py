"""Byte-for-byte comparison of ordinary original synthetic ELF CLI outputs."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from audit_reference_code import symbol_fixture


def main():
    baseline, current, build, output = map(Path, sys.argv[1:])
    cases = [
        ("elf-text", [], build / "synthetic.elf"),
        ("elf-jsonl", ["--jsonl"], build / "synthetic.elf"),
        ("irx-text", ["--irx-libraries"], build / "synthetic.irx"),
        ("irx-jsonl", ["--irx-libraries-jsonl"], build / "synthetic.irx"),
        ("entries", ["--entries-json"], build / "discovery.elf"),
        ("calls", ["--calls-json"], build / "discovery.elf"),
        ("gp", ["--gp-json"], build / "discovery.elf"),
    ]
    report = []
    with tempfile.TemporaryDirectory() as directory:
        repeated = Path(directory) / "repeated-symbols.elf"
        repeated.write_bytes(symbol_fixture(129, 4096))
        cases.extend([
            ("repeated-text", [], repeated),
            ("repeated-jsonl", ["--jsonl"], repeated),
            ("repeated-entries", ["--entries-json"], repeated),
        ])
        for name, mode, path in cases:
            results = [subprocess.run([str(exe.resolve()), *mode, str(path)],
                                      capture_output=True, timeout=30, check=False)
                       for exe in (baseline, current)]
            equal = (results[0].returncode == results[1].returncode == 0 and
                     results[0].stdout == results[1].stdout and
                     results[0].stderr == results[1].stderr)
            report.append({
                "case": name,
                "input_sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
                "exit_codes": [r.returncode for r in results],
                "stdout_sha256": [hashlib.sha256(r.stdout).hexdigest() for r in results],
                "stderr_sha256": [hashlib.sha256(r.stderr).hexdigest() for r in results],
                "equal": equal,
            })
    output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    passed = sum(row["equal"] for row in report)
    print(f"{passed}/{len(report)} synthetic CLI byte-parity comparisons passed")
    return 0 if passed == len(report) else 1


if __name__ == "__main__":
    raise SystemExit(main())
