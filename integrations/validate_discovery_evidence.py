"""Validate a version-1 discovery evidence envelope without external dependencies."""
import argparse
import json
from pathlib import Path

from discovery_evidence import read_bounded, validate_bundle


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bundle", type=Path)
    parser.add_argument("--elf", type=Path, help="verify primary ELF and placed DVP bytes")
    args = parser.parse_args()
    try:
        validate_bundle(json.loads(read_bounded(args.bundle)),
                        read_bounded(args.elf) if args.elf else None)
    except (OSError, ValueError, KeyError, TypeError, IndexError, AttributeError, RecursionError) as error:
        parser.exit(1, f"error: {error}\n")
    print("Discovery evidence envelope: valid")


if __name__ == "__main__":
    main()
