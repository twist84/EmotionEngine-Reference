"""Compile original probes with an explicitly supplied compiler and inspect ELF objects.

No downloads, SDK, linker, game files or compiler discovery. Output stays local.
The caller supplies lawful executable(s) and compiler-specific flags.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys

FIXTURE_ROOT = Path(__file__).resolve().parents[1] / "tests" / "fixtures" / "mwcc"
SOURCES = ("calls.c", "layout.c", "objects.cpp")


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def identity(path):
    return {"path": str(path), "sha256": sha256(path)}


def run(argv, cwd, stdout, stderr):
    with stdout.open("wb") as out, stderr.open("wb") as err:
        subprocess.run(argv, cwd=cwd, stdout=out, stderr=err, check=True, timeout=120)


def collect(args):
    compiler = args.compiler.resolve(strict=True)
    inspector = args.elf_tool.resolve(strict=True)
    runner = args.runner.resolve(strict=True) if args.runner else None
    if args.runner_arg and not runner:
        raise ValueError("--runner-arg requires --runner")
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    manifest = {
        "schema_version": 1,
        "label": args.label,
        "compiler": identity(compiler),
        "runner": identity(runner) if runner else None,
        "runner_args": args.runner_arg,
        "elf_tool": identity(inspector),
        "common_flags": args.common_flag,
        "c_flags": args.c_flag,
        "cxx_flags": args.cxx_flag,
        "objects": [],
        "limitations": "Unlinked ELF32/MIPS object observations; no SDBZ attribution or linked-address claims.",
    }
    prefix = ([str(runner), *args.runner_arg] if runner else []) + [str(compiler)]
    for name in SOURCES:
        source = FIXTURE_ROOT / name
        obj = output / (source.stem + ".o")
        report = output / (source.stem + ".elf.jsonl")
        source_hash = sha256(source)
        language_flags = args.c_flag if source.suffix == ".c" else args.cxx_flag
        argv = [*prefix, *args.common_flag, *language_flags, "-c", "-o", str(obj), str(source)]
        run(argv, output, output / (source.stem + ".compile.stdout"),
            output / (source.stem + ".compile.stderr"))
        if not obj.is_file() or sha256(source) != source_hash:
            raise ValueError("compiler did not produce a fresh object or source changed")
        run([str(inspector), "--jsonl", str(obj)], output, report,
            output / (source.stem + ".inspect.stderr"))
        rows = [json.loads(line) for line in report.read_text(encoding="utf-8").splitlines()]
        if (not rows or rows[0].get("kind") != "elf_header"
                or rows[0].get("type") != 1 or rows[0].get("machine") != 8
                or rows[-1].get("kind") != "elf_inspection_summary"
                or any(row.get("interchange_version") != 1 for row in rows)):
            raise ValueError("expected complete native ELF32/MIPS relocatable inspection")
        manifest["objects"].append({
            "source": name, "source_sha256": source_hash,
            "argv": argv, "object": obj.name, "object_sha256": sha256(obj),
            "inspection": report.name, "inspection_sha256": sha256(report),
            "elf_flags": rows[0]["flags"], "r5900_flag": rows[0]["r5900_flag"],
        })
    for path, expected in ((compiler, manifest["compiler"]), (inspector, manifest["elf_tool"]),
                           (runner, manifest["runner"])):
        if path is not None and sha256(path) != expected["sha256"]:
            raise ValueError("tool changed during collection")
    (output / "manifest.json").write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n",
                                          encoding="utf-8")
    return manifest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--elf-tool", required=True, type=Path)
    parser.add_argument("--runner", type=Path)
    parser.add_argument("--runner-arg", action="append", default=[])
    parser.add_argument("--label", required=True)
    parser.add_argument("--common-flag", action="append", default=[])
    parser.add_argument("--c-flag", action="append", default=[])
    parser.add_argument("--cxx-flag", action="append", default=[])
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    try:
        report = collect(args)
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        print(f"collection failed: {exc}", file=sys.stderr)
        return 1
    print(f"Collected {len(report['objects'])} unlinked probe objects; no compiler attribution.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
