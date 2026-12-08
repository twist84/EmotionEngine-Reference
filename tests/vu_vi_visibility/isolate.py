"""Isolate exact pinned source ranges; never publish the extracted code."""
import pathlib
import sys

source = pathlib.Path(sys.argv[1]).read_text(encoding="utf-8").splitlines()
ranges = ((13, 33), (420, 434), (998, 1068), (1440, 1571), (1597, 1619))
anchors = (
    (13, "#define _Ft_"),
    (33, "#define VI_BACKUP"),
    (420, "__fi void _vuBackupVI"),
    (434, "}"),
    (998, "static __fi void _vuIADDI("),
    (1068, "}"),
    (1440, "s32 _branchAddr("),
    (1571, "}"),
    (1597, "static __ri void _vuJR("),
    (1619, "}"),
)
for line, prefix in anchors:
    if not source[line - 1].startswith(prefix):
        raise ValueError(f"pinned boundary mismatch at {line}")
pathlib.Path(sys.argv[2]).write_text(
    "\n\n".join("\n".join(source[a - 1:b]) for a, b in ranges) + "\n",
    encoding="utf-8",
)
