"""Create a versioned discovery evidence bundle from one ELF snapshot.

Native ELF hints and optional CCC hints remain independent observations.
A temporary file contains exactly the bytes hashed in the bundle. No
database is modified and no retail image is published or copied to output.
"""
import argparse
import hashlib
import json
import subprocess
import tempfile
from pathlib import Path

from ccc.function_hints import hints, read_bounded

MAX_REPORT = 256 * 1024 * 1024


def native_hints(tool, image, calls):
    # Use an explicit, trusted local executable; never a shell command.
    executable = tool.resolve(strict=True)
    with tempfile.TemporaryDirectory(prefix="ee-discovery-") as temp:
        snapshot = Path(temp) / "image.elf"
        snapshot.write_bytes(image)
        report = Path(temp) / "native.json"
        with report.open("wb") as output:
            subprocess.run([str(executable), "--calls-json" if calls else "--entries-json",
                            str(snapshot)], stdout=output, check=True, timeout=120)
        if report.stat().st_size > MAX_REPORT:
            raise ValueError("native report exceeds limit")
        result = json.loads(report.read_bytes())
    if (not isinstance(result, dict) or result.get("kind") != "elf_function_hints" or
            result.get("interchange_version") != 1 or result.get("association") != "embedded_elf" or
            not isinstance(result.get("hints"), list)):
        raise ValueError("unexpected native discovery interchange")
    return result


def bundle(tool, image, ccc_raw=None, calls=False):
    native = native_hints(tool, image, calls)
    native_rows = native["hints"]
    records = [{"source": 0, **record} for record in native_rows]
    sources = [{"kind": "elf_function_hints", "association": "embedded_elf",
                "summary": {k: v for k, v in native.items() if k != "hints"}}]
    if ccc_raw is not None:
        ccc = hints(image, json.loads(ccc_raw))
        sources.append({"kind": "ccc_function_hints",
                        "association": "caller_supplied_unverified",
                        "sha256": hashlib.sha256(ccc_raw).hexdigest(),
                        "summary": {k: v for k, v in ccc.items() if k != "hints"}})
        records.extend({"source": 1, "evidence": "debug_symbol_candidate", **record}
                       for record in ccc["hints"])
    # Stable address order, not a merge of ownership or confidence.
    records.sort(key=lambda row: (row["address"], row["source"]))
    return {"kind": "discovery_hints", "interchange_version": 1,
            "address_space": "ee_linked_virtual_byte",
            "image_sha256": hashlib.sha256(image).hexdigest(),
            "image_size": len(image), "sources": sources,
            "hints": records}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf-tool", type=Path, required=True)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--ccc", type=Path)
    parser.add_argument("--calls", action="store_true")
    args = parser.parse_args()
    try:
        result = bundle(args.elf_tool, read_bounded(args.elf),
                        read_bounded(args.ccc) if args.ccc else None, args.calls)
        print(json.dumps(result, ensure_ascii=True, separators=(",", ":")))
    except (OSError, ValueError, KeyError, TypeError, RecursionError, subprocess.SubprocessError) as error:
        parser.exit(1, f"error: {error}\n")


if __name__ == "__main__":
    main()
