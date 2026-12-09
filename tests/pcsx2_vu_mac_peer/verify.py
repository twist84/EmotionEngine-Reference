"""Independent descriptor categories and chronological flag event oracle."""
import csv
import itertools
from pathlib import Path
import sys

STATUS, MAC, CLIP, ACC = (1 << n for n in range(16, 20))
ARITHMETIC = ("ADD", "SUB", "MUL", "MADD", "MSUB")
OPS = [root + dest + suffix for root in ARITHMETIC for dest in ("", "A")
       for suffix in ("", "i", "q", "x", "y", "z", "w")]
OPS += [root + suffix for root in ("MAX", "MINI") for suffix in ("", "i", "x", "y", "z", "w")]
OPS += ["ABS", "FTOI0", "FTOI4", "FTOI12", "FTOI15", "ITOF0", "ITOF4", "ITOF12", "ITOF15",
        "OPMULA", "OPMSUB", "CLIP", "NOP"]


def descriptor(name, mask, fd, fs, ft, candidate):
    base = name.rstrip("iqxyzw")
    acc_dest = base in {root + "A" for root in ARITHMETIC} or name == "OPMULA"
    acc_read = base.startswith(("MADD", "MSUB")) or name in ("OPMULA", "OPMSUB") or (acc_dest and mask != 15)
    arithmetic = base in {root + dest for root in ARITHMETIC for dest in ("", "A")} or name in ("OPMULA", "OPMSUB")
    vi_write = (ACC if acc_dest else 0) | (MAC if candidate and arithmetic else 0)
    if name == "CLIP":
        vi_write = CLIP
    vf_write, read0, read1, write_mask = fd, fs, ft, mask
    if name == "NOP":
        return (0, 0, 0, 0, 0, 0, False)
    if name == "CLIP":
        vf_write, write_mask = 0, 0
    elif name.startswith(("ABS", "FTOI", "ITOF")):
        vf_write, read1 = ft, 0
    elif name in ("OPMULA", "OPMSUB"):
        vf_write, write_mask = (0 if acc_dest else fd), 14
    else:
        if acc_dest:
            vf_write = 0
        if name.endswith(("i", "q")):
            read1 = 0
    return (1, vf_write, read0, read1, write_mask, vi_write, acc_read)


def retirement(bits, count, now, forced, candidate):
    status, mac, clip, cycle = 0xa35, 0x1234, 0x234567, now
    retired = 0
    for j in range(count):
        if not forced and now < j + 4:
            break
        marker = bits if j == 0 else bits ^ 15
        saved_status = (0x48a, 0x907)[j]
        if marker & 4:
            clip = (0xabcdef, 0x654321)[j]
        current = saved_status % 16
        if marker & 1:
            status = (status & 0x30) + (saved_status & 0xfc0) + current
        elif not candidate or forced or marker & 2:
            status = (status & ~15) | current | current * 64
        mac = (0x4567, 0x89ab)[j]
        if forced:
            cycle = max(cycle, j + 4)
        retired += 1
    return status, mac, clip, cycle, count - retired, (3 + retired) % 4


def check(path, candidate):
    seen_d, seen_r = set(), set()
    with path.open(newline="") as stream:
        for row in csv.reader(stream):
            if row[0] == "D":
                name = row[1]
                mask, fd, fs, ft, pipe, dest, r0, r1, wm, viw, vir = map(int, row[2:])
                key = (name, mask, fd, fs, ft)
                assert key not in seen_d
                seen_d.add(key)
                assert (pipe, dest, r0, r1, wm, viw, bool(vir & ACC)) == descriptor(*key, candidate), row
            elif row[0] == "R":
                bits, count, now, forced, *result = map(int, row[1:])
                key = (bits, count, now, forced)
                assert key not in seen_r
                seen_r.add(key)
                assert tuple(result) == retirement(*key, candidate), row
            else:
                raise ValueError(row)
    assert seen_d == set(itertools.product(OPS, (0, 1, 5, 15), (0, 7), (0, 3), (0, 5)))
    assert seen_r == set(itertools.product(range(16), (1, 2), (3, 4, 5), (0, 1)))
    print(f"{path.name}: {len(seen_d)} descriptor and {len(seen_r)} retirement rows verified")


def main():
    evidence = Path(sys.argv[1])
    for variant in ("old", "new"):
        release = evidence / f"{variant}-release.csv"
        sanitizer = evidence / f"{variant}-sanitizer.csv"
        check(release, variant == "new")
        check(sanitizer, variant == "new")
        assert release.read_bytes() == sanitizer.read_bytes()
    print("Exact Release/sanitizer parity for both revisions")


if __name__ == "__main__":
    main()
