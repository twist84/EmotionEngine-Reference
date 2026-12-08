"""Isolate the exact pinned upstream type definitions and probe body."""
import pathlib
import sys

root = pathlib.Path(sys.argv[1])
header = (root / "R5900.h").read_text(encoding="utf-8").splitlines()
body = (root / "COP0.cpp").read_text(encoding="utf-8").splitlines()
assert header[166].strip() == "union PageMask_t"
assert header[228].strip() == "};"
assert body[456].strip() == "void TLBP()"
assert body[485].strip() == "}"
# The peer's anonymous structures use its existing compiler extension;
# suppress only this diagnostic around the exact upstream type fragment.
(root / "cop0.inc").write_text(
    '#pragma GCC diagnostic push\n#pragma GCC diagnostic ignored "-Wpedantic"\n'
    + "\n".join(header[166:229])
    + "\n#pragma GCC diagnostic pop\n"
    + "static tlbs tlb[48];\n"
    + "\n".join(body[456:486]) + "\n", encoding="utf-8")
