"""Read-only bridge from explicit byte ranges to the reference CLI.

The standard-library path is usable without IDA. IDAPython is imported only
by inspect_ida_range; no database writes, processor hooks or auto-analysis.
"""
import json
import struct
import subprocess
import tempfile
from pathlib import Path

MAX_RECORDS = 4096
INTERCHANGE_VERSION = 1
STRIDES = {"ee": 4, "vu0": 8, "vu1": 8}
LIMITS = {"ee": 1 << 32, "vu0": 4096, "vu1": 16384}


def validate_range(mode, pc, size):
    if mode not in STRIDES:
        raise ValueError("expected ee, vu0 or vu1")
    stride = STRIDES[mode]
    if (type(pc) is not int or type(size) is not int or
            pc < 0 or pc >= LIMITS[mode] or pc % stride or
            size < 0 or size % stride or size > MAX_RECORDS * stride or
            size > LIMITS[mode] - pc):
        raise ValueError("unaligned, oversized or out-of-domain byte range")
    return stride


def validate_record(record, kind, pc):
    if (not isinstance(record, dict) or
            type(record.get("interchange_version")) is not int or
            record["interchange_version"] != INTERCHANGE_VERSION or
            record.get("kind") != kind or record.get("pc") != pc):
        raise ValueError("unexpected reference interchange record")


def validate_instruction(record, pc, raw):
    validate_record(record, "instruction", pc)
    if (type(record.get("raw")) is not int or record["raw"] != raw or
            record.get("status") not in ("recognized", "outside_observed_support",
                                         "unknown", "literal") or
            not isinstance(record.get("text"), str) or
            not isinstance(record.get("operands"), list)):
        raise ValueError("invalid instruction record")


def inspect_bytes(tool, data, mode, pc, timeout=60):
    """Return validated disassembly records; no file or database is changed."""
    if not isinstance(data, bytes):
        raise TypeError("expected immutable bytes")
    stride = validate_range(mode, pc, len(data))
    executable = Path(tool).expanduser().resolve(strict=True)
    if not executable.is_file():
        raise ValueError("expected a local ee-disasm executable")
    with tempfile.TemporaryDirectory(prefix="ee-reference-") as directory:
        path = Path(directory) / "capture.bin"
        path.write_bytes(data)
        completed = subprocess.run(
            [str(executable), "--jsonl", "--pc", str(pc), mode, "--file", str(path)],
            capture_output=True, text=True, encoding="utf-8", check=True, timeout=timeout)
    lines = completed.stdout.splitlines()
    if len(lines) != len(data) // stride:
        raise ValueError("reference record count does not match input")
    records = []
    for index, line in enumerate(lines):
        record = json.loads(line)
        offset = index * stride
        address = pc + offset
        lower = struct.unpack_from("<I", data, offset)[0]
        if mode == "ee":
            validate_instruction(record, address, lower)
        else:
            validate_record(record, "vu_pair", address)
            upper = struct.unpack_from("<I", data, offset + 4)[0]
            if record.get("unit") != mode or record.get("control_bits") != upper >> 27:
                raise ValueError("unexpected VU pair controls")
            validate_instruction(record.get("lower"), address, lower)
            validate_instruction(record.get("upper"), address, upper)
            if (upper >> 31 != 0) != (record["lower"]["status"] == "literal"):
                raise ValueError("VU literal selection disagrees with raw upper word")
        records.append(record)
    return records


def read_ida_bytes(start, size, ida_bytes):
    """Read only initialized 8-bit database bytes, never debugger memory."""
    if type(start) is not int or start < 0 or type(size) is not int or size < 0:
        raise ValueError("invalid database range")
    if size > MAX_RECORDS * 8 or start + size > 1 << 64:
        raise ValueError("database range exceeds bridge limits")
    result = bytearray()
    for address in range(start, start + size):
        if ida_bytes.nbits(address) != 8 or not ida_bytes.is_loaded(address):
            raise ValueError(f"uninitialized or non-octet byte at {address:#x}")
        result.append(ida_bytes.get_db_byte(address))
    return bytes(result)


def inspect_ida_range(tool, start, end, mode="ee", pc=None, timeout=60):
    """Inspect an explicitly selected half-open database range.

    EE defaults PC to database start. For VU, callers must supply the
    micro-memory PC explicitly; database addresses need not match VU PCs.
    Call only on the IDA main thread with a static database and a known
    little-endian range. This bridge does not auto-detect architecture.
    """
    if type(start) is not int or type(end) is not int or start < 0 or end < start:
        raise ValueError("invalid database range")
    if pc is None:
        if mode != "ee":
            raise ValueError("VU requires an explicit micro-memory PC")
        pc = start
    validate_range(mode, pc, end - start)
    import ida_bytes
    data = read_ida_bytes(start, end - start, ida_bytes)
    return inspect_bytes(tool, data, mode, pc, timeout)
