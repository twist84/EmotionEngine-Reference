"""Compare original native candidate and actual pinned VCL observation rows."""
import argparse
from pathlib import Path


def read_rows(path):
    rows = {}
    for line in path.read_text(encoding="ascii").splitlines():
        fields = line.split()
        if len(fields) < 2 or fields[0] not in ("add", "div"):
            raise ValueError(f"invalid row: {line}")
        key = (fields[0], int(fields[1]))
        count = 6 if key[0] == "add" else 2
        if key in rows or len(fields) != count + 2:
            raise ValueError(f"duplicate or invalid extent: {line}")
        if any(len(v) != 8 or any(c not in "0123456789abcdef" for c in v) for v in fields[2:]):
            raise ValueError(f"invalid word: {line}")
        rows[key] = tuple(int(v, 16) for v in fields[2:])
    expected = {("add", i) for i in range(1, 16)} | {("div", i) for i in range(4)}
    if rows.keys() != expected:
        raise ValueError(f"incomplete/extra observations: {rows.keys() ^ expected}")
    return rows


def expectations():
    native, peer = {}, {}
    for mask in range(1, 16):
        lanes = tuple(v if mask & (8 >> i) else 0x41000000
                      for i, v in enumerate((0, 0xc0000000, 0x40c00000, 0x40000000)))
        z = mask & 8
        s = mask & 4
        summary = int(bool(z)) | (2 * int(bool(s)))
        native[("add", mask)] = lanes + (z | (s << 4), summary | (summary << 6))
        peer[("add", mask)] = lanes + ((z << 4) | (s << 8), 0)
    for i, (n, p) in enumerate(zip(
        ((0x40000000, 0), (0x7fffffff, 0x820), (0x7fffffff, 0x410), (0xffffffff, 0x820)),
        ((0x40000000, 0), (0x7149f2ca, 0), (0, 0), (0xf149f2ca, 0))
    )):
        native[("div", i)], peer[("div", i)] = n, p
    return native, peer


def compare(native, peer):
    expected_native, expected_peer = expectations()
    totals = {"add_lane": [0, 0], "add_mac": [0, 0], "add_status": [0, 0],
              "div_q": [0, 0], "div_status": [0, 0]}
    for key in sorted(expected_native):
        n, p = native[key], peer[key]
        if n != expected_native[key] or p != expected_peer[key]:
            raise ValueError(f"unexpected observation {key}: native={n!r}, peer={p!r}; "
                             f"expected native={expected_native[key]!r}, peer={expected_peer[key]!r}")
        labels = ["add_lane"] * 4 + ["add_mac", "add_status"] if key[0] == "add" else ["div_q", "div_status"]
        for label, a, b in zip(labels, n, p):
            totals[label][int(a != b)] += 1
    for label, (same, different) in totals.items():
        print(f"{label}: exact={same} different={different}")
    print("19/19 complete scoped cases; known source-model differences retained")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--native", type=Path, required=True)
    parser.add_argument("--peer", type=Path)
    parser.add_argument("--self-control", action="store_true")
    args = parser.parse_args()
    native = read_rows(args.native)
    if args.self_control:
        if args.peer is not None:
            parser.error("self-control must not use peer input")
        print("SYNTHETIC EXPECTATION CONTROL ONLY (no peer execution)")
        compare(native, expectations()[1])
    elif args.peer is not None:
        compare(native, read_rows(args.peer))
    else:
        parser.error("actual comparison requires --peer")


if __name__ == "__main__":
    main()
