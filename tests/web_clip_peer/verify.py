"""Extract exact pinned peer history classes, or check the original probe's output."""
import argparse
import csv
import hashlib
from pathlib import Path

PINS = (
    ("old", "d98afb748be31395b27db3f03405cdb9db8e52ad",
     "f410e37138cf42d228cd8562ea9364a4bdf1dde5ae4645ea2ee2d6c6ff51966f"),
    ("new", "cc5b017f2d2566c2d9887450f3a6b0d6888cc535",
     "cee077d864e5eae8285bff16f2d2c5e027c14029bcc5de9b14ab33238083bc00"),
)
CASES = {
    "idle": ".........", "clip": "C........", "set": "S........",
    "clip_set": "CS.......", "set_clip": "SC.......", "two_clip_set": "CC.S.....",
    "tie": "C...S....", "set_after_retire": "C....S...", "clip_set_clip": "CSC......",
    "same_pair": "B........", "elapsed_stall": "CSW......",
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def extract(paths, output):
    for path, (name, blob, digest) in zip(paths, PINS, strict=True):
        data = path.read_bytes()
        require(hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest() == blob,
                f"wrong {name} header identity")
        marker = b"struct FlagPipe {"
        require(data.count(marker) == 1, "ambiguous class")
        start = data.index(marker)
        end = data.index(b"\n};", start) + 3
        body = data[start:end] + b"\n"
        require(hashlib.sha256(body).hexdigest() == digest, f"wrong {name} class identity")
        (output / (name + ".inc")).write_bytes(body)


def expected():
    # Independent event-list evaluator: no ring implementation, no peer code.
    for name, sequence in CASES.items():
        time, native, issue_history = 0, 0x15, 0x15
        pending = []
        peer = [(0, 0x15)]
        yield [name, time, native, native, native, native]
        for event in sequence:
            if event in "SB":
                pending.append((time + 4, "S"))
                issue_history = 0x123
                peer.append((time, issue_history))
            elif event == "C":
                pending.append((time + 4, "C"))
                issue_history = ((issue_history << 6) | 1) & 0xffffff
                peer.append((time + 4, issue_history))
            time += 4 if event == "W" else 1
            due = [item for item in pending if item[0] <= time]
            pending = [item for item in pending if item[0] > time]
            for _, kind in due:
                native = 0x123 if kind == "S" else ((native << 6) | 1) & 0xffffff
            ready = [(when, index, value) for index, (when, value) in enumerate(peer) if when <= time]
            old = max(ready, key=lambda item: item[1])[2]
            new = max(ready)[2]
            yield [name, time, native, old, new, native & 0xfff]


def verify(path):
    with path.open(newline="", encoding="ascii") as stream:
        actual = [[row[0], *map(int, row[1:])] for row in csv.reader(stream)]
    require(actual == list(expected()), "unexpected observation rows")
    old_diff = sum(row[2] != row[3] for row in actual)
    new_diff = sum(row[2] != row[4] for row in actual)
    peer_diff = sum(row[3] != row[4] for row in actual)
    require((len(actual), old_diff, new_diff, peer_diff) == (110, 25, 36, 21), "unexpected totals")
    print(f"{len(actual)} observations; native/old {old_diff}, native/new {new_diff}, old/new {peer_diff} differences")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    actions = parser.add_subparsers(dest="action", required=True)
    extract_args = actions.add_parser("extract")
    extract_args.add_argument("old", type=Path)
    extract_args.add_argument("new", type=Path)
    extract_args.add_argument("output", type=Path)
    verify_args = actions.add_parser("verify")
    verify_args.add_argument("report", type=Path)
    args = parser.parse_args()
    if args.action == "extract":
        extract((args.old, args.new), args.output)
    else:
        verify(args.report)
