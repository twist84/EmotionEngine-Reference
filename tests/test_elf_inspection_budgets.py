"""Directed CLI boundary tests; discard large serialized output."""
import pathlib
import struct
import subprocess
import sys
import tempfile

from audit_reference_code import irx_fixture, symbol_fixture

exe = pathlib.Path(sys.argv[1]).resolve()


def check(path, data, modes, error=None):
    path.write_bytes(data)
    for mode in modes:
        result = subprocess.run([str(exe), *mode, str(path)], stdout=subprocess.DEVNULL,
                                stderr=subprocess.PIPE, check=False, timeout=180)
        if error is None:
            assert result.returncode == 0 and not result.stderr, (mode, result.stderr)
        else:
            assert result.returncode == 1 and error in result.stderr, (mode, result.stderr)


def module_fixture(name_bytes):
    # One program and one section independently observe the same file-backed
    # module name; accounting must count both observations.
    offset = 52 + 32 + 2 * 40
    size = 26 + name_bytes + 1
    data = bytearray(offset + size)
    data[:7] = b"\x7fELF\x01\x01\x01"
    struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, 0, 52, 84,
                     0x20920000, 52, 32, 1, 40, 2, 0)
    struct.pack_into("<8I", data, 52, 0x70000080, offset, 0, 0, size, size, 0, 4)
    struct.pack_into("<10I", data, 124, 0, 0x70000080, 0, 0, offset,
                     size, 0, 0, 4, 0)
    data[offset + 26:offset + 26 + name_bytes] = b"m" * name_bytes
    return data


with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "budget.elf"
    inspection_modes = ([], ["--jsonl"])
    name_error = b"inspection name budget exceeded"

    # 256 identical 65536-byte names exhaust exactly 16 MiB.
    exact = symbol_fixture(257, 65536)
    check(path, exact, inspection_modes)
    extra = symbol_fixture(258, 65536)
    struct.pack_into("<I", extra, 52 + 3 * 40 + 257 * 16, 65536)
    check(path, extra, inspection_modes, name_error)

    # A one-byte section name shares the budget with symbol names.
    struct.pack_into("<H", exact, 50, 2)
    struct.pack_into("<I", exact, 92, 65536)
    check(path, exact, inspection_modes, name_error)

    check(path, module_fixture(8 * 1024 * 1024), inspection_modes)
    check(path, module_fixture(8 * 1024 * 1024 + 1), inspection_modes, name_error)

    # 244 full candidates plus a final short candidate.
    irx_modes = (["--irx-libraries"], ["--irx-libraries-jsonl"])
    check(path, irx_fixture(244, 576), irx_modes)
    check(path, irx_fixture(244, 577), irx_modes, b"IRX aggregate entry limit exceeded")
