"""Authenticate full pinned files; extract exact source in a temporary build directory."""
import argparse
import hashlib
from pathlib import Path
import subprocess

PINS = {
    "old": ("ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880",
            "617532c431f64147e87bf5387913cde53fd287f9"),
    "new": ("8173f53eccd41abf89b64aa7302441d3c71ab57f",
            "da08e9f77d01aa09ed00e7b11431c456040eac63"),
}


def authenticated(root, name, expected):
    data = (root / "pcsx2" / name).read_bytes()
    digest = hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()
    if digest != expected:
        raise ValueError(f"{name}: {digest} != {expected}")
    return data


def extract(data, ranges):
    lines = data.splitlines(keepends=True)
    return b"\n".join(b"".join(lines[a - 1:b]) for a, b in ranges)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("variant", choices=PINS)
    parser.add_argument("root", type=Path)
    parser.add_argument("build", type=Path)
    parser.add_argument("evidence", type=Path)
    args = parser.parse_args()
    revision, blob = PINS[args.variant]
    actual = subprocess.check_output(["git", "-C", str(args.root), "rev-parse", "HEAD"], text=True).strip()
    if actual != revision:
        raise ValueError("checkout revision mismatch")
    source = authenticated(args.root, "VUops.cpp", blob)
    header = authenticated(args.root, "VU.h", "502b644490a01333354f52b75d0ea0e8af971b69")
    descriptors = authenticated(args.root, "VUops.h", "e5c8766cfbea53ff247a4fc87b10e522c623c78e")
    args.build.mkdir(parents=True, exist_ok=True)
    args.evidence.mkdir(parents=True, exist_ok=True)
    # No excerpts are published or included in evidence.
    types = extract(header, [(7, 23), (202, 211)]) + b"\n" + extract(descriptors, [(8, 19)])
    functions = extract(source, [(13, 25), (37, 72), (130, 186), (325, 349), (1925, 2304)])
    (args.build / "peer_types.inc").write_bytes(types)
    (args.build / "peer_functions.inc").write_bytes(functions)
    lines = [revision]
    for name, data in [("VUops.cpp", source), ("VU.h", header), ("VUops.h", descriptors),
                       ("types-excerpt", types), ("functions-excerpt", functions)]:
        lines.append(f"{hashlib.sha256(data).hexdigest()}  {name}")
    (args.evidence / f"{args.variant}-identity.txt").write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
