"""Verify an exact host-keyed toolchain cache; never cache fixture results."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess

MANIFEST = ".reference-cache-manifest.json"


def digest(path):
    with path.open("rb") as stream:
        checksum = hashlib.sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            checksum.update(block)
        return checksum.hexdigest()


def host_key():
    identity = {
        "architecture": platform.machine(),
        "image_os": os.environ.get("ImageOS", ""),
        "image_version": os.environ.get("ImageVersion", ""),
        "workspace": os.environ["GITHUB_WORKSPACE"],
        "runner_temp": os.environ["RUNNER_TEMP"],
        "os_release": Path("/etc/os-release").read_text(),
        "tools": {},
    }
    for command in (("gcc", "--version"), ("g++", "--version"),
                    ("clang", "--version"), ("clang++", "--version"),
                    ("ld", "--version"), ("cmake", "--version"),
                    ("ninja", "--version"), ("make", "--version"),
                    ("dpkg-query", "-W", "-f=${Package}=${Version}\\n")):
        result = subprocess.run(command, check=True, capture_output=True, text=True)
        identity["tools"][command[0]] = result.stdout
    return hashlib.sha256(json.dumps(identity, sort_keys=True).encode()).hexdigest()


def inventory(root):
    entries = {}
    for path in sorted(root.rglob("*")):
        name = path.relative_to(root).as_posix()
        if name == MANIFEST:
            continue
        if path.is_symlink():
            entries[name] = {"symlink": os.readlink(path)}
        elif path.is_file():
            entries[name] = {"sha256": digest(path), "mode": path.stat().st_mode & 0o777}
        elif not path.is_dir():
            raise ValueError("unsupported cache entry: " + name)
    if not entries:
        raise ValueError("empty cache inventory")
    return entries


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("host", "seal", "verify"))
    parser.add_argument("--root", type=Path)
    parser.add_argument("--key")
    args = parser.parse_args()
    if args.mode == "host":
        print(host_key())
        return 0
    if args.root is None or not args.key:
        parser.error("seal/verify require --root and --key")
    manifest = args.root / MANIFEST
    actual = {"schema": 1, "key": args.key, "files": inventory(args.root)}
    if args.mode == "seal":
        manifest.write_text(json.dumps(actual, indent=2, sort_keys=True) + "\n",
                            encoding="utf-8")
    elif json.loads(manifest.read_text(encoding="utf-8")) != actual:
        raise ValueError("toolchain cache inventory mismatch")
    print(f"{args.mode}: {len(actual['files'])} entries, key={args.key}, "
          f"manifest_sha256={digest(manifest)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
