"""Convert explicitly paired CCC v15 JSON and ELF32 into function hints.

This is an independently written, read-only adapter. No CCC executable
or demangler is required. The caller supplies the corresponding ELF;
the two SHA-256 values identify inputs, not a verified association.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path

MAX_BYTES = 256 * 1024 * 1024
MAX_FUNCTIONS = 1000000
LIMIT = 1 << 32


def read_bounded(path):
    with path.open("rb") as stream:
        data = stream.read(MAX_BYTES + 1)
    if len(data) > MAX_BYTES:
        raise ValueError("input exceeds 256 MiB")
    return data


def uint32(value):
    return type(value) is int and 0 <= value < LIMIT


def executable_ranges(data):
    if len(data) < 52 or data[:7] != b"\x7fELF\x01\x01\x01":
        raise ValueError("expected little-endian ELF32")
    kind, machine, version, entry, phoff, shoff, flags, ehsize, stride, count, *_ = (
        struct.unpack_from("<HHIIIIIHHHHHH", data, 16))
    if (kind != 2 or machine != 8 or version != 1 or ehsize != 52 or
            count == 0 or count == 65535 or stride < 32 or stride % 4 or
            phoff < 52 or phoff % 4 or phoff + stride * count > len(data)):
        raise ValueError("expected bounded linked MIPS executable program headers")
    ranges = []
    for i in range(count):
        typ, off, vaddr, paddr, filesz, memsz, pflags, align = struct.unpack_from(
            "<8I", data, phoff + stride * i)
        if typ != 1:
            continue
        if (filesz > memsz or off + filesz > len(data) or vaddr + memsz > LIMIT or
                (align > 1 and (align & (align - 1) or (vaddr - off) % align))):
            raise ValueError("invalid PT_LOAD")
        if memsz:
            ranges.append((vaddr, vaddr + memsz, vaddr + filesz, off, i, pflags))
    return ranges


def hints(elf, database):
    ranges = executable_ranges(elf)
    if (not isinstance(database, dict) or database.get("format") != "CCC Symbol Database" or
            type(database.get("version")) is not int or database["version"] != 15 or
            not isinstance(database.get("functions"), list)):
        raise ValueError("expected CCC Symbol Database version 15")
    functions = database["functions"]
    if len(functions) > MAX_FUNCTIONS or len(functions) * len(ranges) > 16000000:
        raise ValueError("function count or mapping work exceeds limit")
    # Keep conflicting symbols and names as independent hints. Reject
    # overlapping segment mappings rather than selecting an arbitrary owner.
    accepted = []
    rejected = {}
    for index, function in enumerate(functions):
        reason = None
        if not isinstance(function, dict):
            reason = "invalid_record"
        else:
            address = function.get("address")
            size = function.get("size", 0)
            name = function.get("name")
            if not uint32(address) or address % 4:
                reason = "invalid_address"
            elif not uint32(size) or size % 4 or address + max(size, 4) > LIMIT:
                reason = "invalid_size"
            elif name is not None and (not isinstance(name, str) or len(name) > 4096):
                reason = "invalid_name"
            else:
                end = address + max(size, 4)
                matches = [(start, file_end, offset, segment)
                           for start, _, file_end, offset, segment, flags in ranges
                           if flags & 1 and start <= address and end <= file_end]
                overlaps = sum(start < end and address < stop for start, stop, *_ in ranges)
                if len(matches) != 1 or overlaps != 1:
                    reason = "not_unique_executable_file_range"
                else:
                    start, _, offset, segment = matches[0]
                    hint = {"symbol_index": index, "address": address,
                            "size": size or None, "name": name,
                            "program_header": segment, "file_offset": offset + address - start}
                    frame = function.get("stack_frame_size")
                    if type(frame) is int and 0 <= frame < LIMIT:
                        hint["stack_frame_size"] = frame
                    module = function.get("module")
                    if uint32(module):
                        hint["module_index_raw"] = module
                    accepted.append(hint)
        if reason:
            rejected[reason] = rejected.get(reason, 0) + 1
    accepted.sort(key=lambda x: (x["address"], x["symbol_index"]))
    return {"kind": "ccc_function_hints", "interchange_version": 1,
            "source_format_version": 15, "association": "caller_supplied_unverified",
            "evidence": "debug_symbol_candidate", "hints": accepted,
            "input_functions": len(functions), "rejected": rejected}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--ccc", type=Path, required=True)
    args = parser.parse_args()
    try:
        elf = read_bounded(args.elf)
        raw = read_bounded(args.ccc)
        result = hints(elf, json.loads(raw))
        result["elf_sha256"] = hashlib.sha256(elf).hexdigest()
        result["ccc_sha256"] = hashlib.sha256(raw).hexdigest()
        print(json.dumps(result, ensure_ascii=True, separators=(",", ":")))
    except (OSError, ValueError, RecursionError) as error:
        parser.exit(1, f"error: {error}\n")


if __name__ == "__main__":
    main()
