"""Optional code-audit observations; not an architectural oracle.

The CLI probes report current behaviour rather than accepting known defects
as regression expectations. All ELF images are original synthetic fixtures.
No large diagnostic output is retained.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]


def sha(data):
    return hashlib.sha256(data).hexdigest()


def headers(compiler, workers):
    paths = sorted((ROOT / "include/ee_reference").glob("*.hpp"))

    def compile_header(path):
        command = [compiler, "-std=c++23", "-Wall", "-Wextra", "-Wpedantic",
                   "-Werror", "-fsyntax-only", "-I" + str(ROOT / "include"),
                   "-x", "c++", "-"]
        result = subprocess.run(command, text=True, capture_output=True,
                                input=f"#include <ee_reference/{path.name}>\n",
                                timeout=60, check=False)
        return {"path": str(path.relative_to(ROOT)), "sha256": sha(path.read_bytes()),
                "exit": result.returncode, "diagnostics": result.stderr}

    with ThreadPoolExecutor(max_workers=workers) as pool:
        return list(pool.map(compile_header, paths))


def elf_header(data, kind, sections, flags):
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, kind, 8, 1, 0, 0, 52,
                     flags, 52, 0, 0, 40, sections, 0)


def symbol_fixture(count, name_size):
    # One required null symbol, then unnamed-type symbols sharing
    # a long but valid raw name. No executable ownership is asserted.
    symoff = 52 + 3 * 40
    stroff = symoff + count * 16
    data = bytearray(stroff + name_size + 2)
    elf_header(data, 2, 3, 0x20920000)
    struct.pack_into("<10I", data, 92, 0, 2, 0, 0, symoff,
                     count * 16, 2, 1, 4, 16)
    struct.pack_into("<10I", data, 132, 0, 3, 0, 0, stroff,
                     name_size + 2, 0, 0, 1, 0)
    for index in range(1, count):
        struct.pack_into("<IIIBBH", data, symoff + index * 16,
                         1, 0, 0, 0, 0, 0)
    data[stroff + 1:stroff + 1 + name_size] = b"a" * name_size
    return data


def irx_fixture(full_records=245, tail_entries=0):
    def record(entries):
        return (struct.pack("<IIHH8s", 0x41c00000, 0, 0x100, 0, b"audit\0\0\0")
                + struct.pack("<I", 0x1000) * entries + b"\0" * 4)

    payload = record(4096) * full_records
    if tail_entries:
        payload += record(tail_entries)
    offset = 52 + 2 * 40
    data = bytearray(offset + len(payload))
    elf_header(data, 0xff80, 2, 0x1000)
    struct.pack_into("<10I", data, 92, 0, 1, 6, 0, offset,
                     len(payload), 0, 0, 4, 0)
    data[offset:] = payload
    return data


def cli_observations(exe, directory):
    rows = []

    def run(label, mode, data, sink, **coordinates):
        path = directory / (label + ".elf")
        path.write_bytes(data)
        start = time.monotonic()
        if sink == "capture":
            result = subprocess.run([str(exe), *mode, str(path)],
                                    capture_output=True, timeout=30, check=False)
            stdout_bytes = len(result.stdout)
        else:
            with open(sink, "wb") as output:
                result = subprocess.run([str(exe), *mode, str(path)], stdout=output,
                                        stderr=subprocess.PIPE, timeout=30, check=False)
            stdout_bytes = None
        rows.append({"fixture": label, "mode": mode, "input_bytes": len(data),
                     "input_sha256": sha(data), "exit": result.returncode,
                     "stderr": result.stderr.decode("utf-8", errors="replace"),
                     "stdout_bytes": stdout_bytes, "sink": sink,
                     "elapsed_ms": round((time.monotonic() - start) * 1000),
                     **coordinates})

    if Path("/dev/full").exists():
        for mode in ([], ["--jsonl"]):
            run("output-failure", mode, symbol_fixture(2, 16), "/dev/full")
    for mode in ([], ["--jsonl"]):
        run("name-budget", mode, symbol_fixture(300, 65536), os.devnull,
            raw_name_bytes=299 * 65536)
    for count in (129, 513, 1025):
        run(f"discovery-{count}", ["--entries-json"], symbol_fixture(count, 262144),
            "capture", symbol_count=count, repeated_name_bytes=(count - 1) * 262144)
    for mode in (["--irx-libraries"], ["--irx-libraries-jsonl"]):
        run("irx-budget", mode, irx_fixture(), os.devnull, accepted_entries=245 * 4096)
    return rows


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", default="c++")
    parser.add_argument("--workers", type=int, default=4)
    parser.add_argument("--elf-tool", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if not 1 <= args.workers <= 16:
        parser.error("workers must be in 1..16")
    rows = headers(args.compiler, args.workers)
    report = {"schema_version": 1,
              "compiler": subprocess.check_output([args.compiler, "--version"], text=True),
              "headers": rows,
              "header_passes": sum(row["exit"] == 0 for row in rows)}
    if args.elf_tool:
        exe = args.elf_tool.resolve()
        with tempfile.TemporaryDirectory() as directory:
            report["elf_binary_sha256"] = sha(exe.read_bytes())
            report["cli_observations"] = cli_observations(exe, Path(directory))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f'{report["header_passes"]}/{len(rows)} standalone headers passed')
    return 0 if report["header_passes"] == len(rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
