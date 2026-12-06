"""Exercise actual ee-hw JSON and JSON Lines output with synthetic captures."""
import json
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1]).resolve()


def run(*args, success=True):
    result = subprocess.run([str(exe), "--json", *map(str, args)],
                            capture_output=True, text=True, check=False)
    assert (result.returncode == 0) == success, (args, result.stderr)
    records = [json.loads(line) for line in result.stdout.splitlines()]
    assert all(r["interchange_version"] == 1 and
               r["evidence"] == "reference_model" for r in records)
    if not success:
        assert all(r["kind"] != "device_stream_summary" for r in records)
    return records


dma, = run("dma", "0x8000080050000002", "0xffffffffffffffff")
assert dma["kind"] == "dma_tag"
assert dma["raw_low"] == "0x8000080050000002"
assert dma["raw_high"] == "0xffffffffffffffff"
assert dma["id"] == 5 and dma["qwc"] == 2 and dma["spr"] is True
assert dma["address"] == 0x800

vif, = run("vif", "0x6c000000", 1, 1)
assert vif["payload"] == {"words": 1024, "consumed_vectors": 256}
assert vif["num"] == 0 and vif["name"] == "UNPACK"
unknown, = run("vif", "0x6c000000")
assert unknown["cycle"] is None and unknown["payload"] is None
unknown, = run("vif", "0x7f000000", 1, 1)
assert unknown["unpack"] is None or not unknown["unpack"]["defined_in_peer"]
assert unknown["payload"] is None

gif, = run("gif", 2, "0xfedcba9876543210")
assert gif["nreg_raw"] == 0 and gif["nreg"] == 16
assert gif["payload_qwords"] == 32 and gif["descriptors"] == list(range(16))
assert gif["raw_high"] == "0xfedcba9876543210"
image, = run("gif", hex((2 << 58) | 3), "0xffffffffffffffff")
assert image["payload_qwords"] == 3 and image["descriptors"] == []

with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "capture"
    path.write_bytes(struct.pack("<7I", 0x01000101, 0x6c010000, 1, 2, 3, 4, 0))
    stcycl, unpack, nop, summary = run("vif-stream", path)
    assert stcycl["cycle"] is None and stcycl["next_cycle"] == {"cl": 1, "wl": 1}
    assert unpack["offset"] == 4 and unpack["next_offset"] == 24
    assert unpack["payload"] == {"words": 4, "consumed_vectors": 1}
    assert nop["offset"] == 24 and summary["entries"] == 3
    path.write_bytes(path.read_bytes()[:-5])
    run("vif-stream", path, success=False)

    path.write_bytes(struct.pack("<4Q", (1 << 60) | 0x8001, 14, 0, 0))
    packet, summary = run("gif-stream", path)
    assert packet["offset"] == 0 and packet["next_offset"] == 32
    assert packet["eop"] is True and packet["descriptors"] == [14]
    assert summary["entries"] == 1
    path.write_bytes(path.read_bytes()[:-1])
    run("gif-stream", path, success=False)

    path.write_bytes(struct.pack("<2Q", 0x70000000, 0xffffffffffffffff))
    entry, summary = run("dma-chain", path, "0x100", "0x100")
    assert entry["terminal"] is True and entry["tag_offset"] == 0
    assert entry["tadr"] == 0x100 and entry["payload_offset"] is None
    assert entry["raw_high"] == "0xffffffffffffffff"
    assert summary["entries"] == 1
    path.write_bytes(struct.pack("<2Q", (0x100 << 32) | 0x20000000, 0))
    run("dma-chain", path, "0x100", "0x100", success=False)
    path.write_bytes(b"")
    summary, = run("gif-stream", path)
    assert summary["entries"] == 0

run("dma", "0x10000000000000000", 0, success=False)
run("vif", 0, 256, 1, success=False)
run("gif", 1, success=False)
