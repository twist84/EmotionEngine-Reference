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
               r["evidence"] in ("reference_model", "trace_record") for r in records)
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
unknown, = run("vif", "0x73000000", 1, 1)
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

# Layout fields are independently checked against raw bit slices.
def check_layout(record, low, high=0):
    layout = record["layout"]
    assert layout is not None and layout["fields"]
    raw = low | (high << 64)
    for field in layout["fields"]:
        value = (raw >> field["lsb"]) & ((1 << field["width"]) - 1)
        assert field["value"] == f"0x{value:016x}"


low, high = 0xfedcba9876543210, 0x0123456789abcdef
layout, = run("layout", "hardware/bitfields.json", "gif_tag", hex(low), hex(high))
assert layout["raw_low"] == f"0x{low:016x}"
assert layout["raw_high"] == f"0x{high:016x}"
check_layout(layout, low, high)
missing, = run("layout", 'missing"\\', "unknown", 0, success=False)
assert missing["requested_source"] == 'missing"\\' and missing["layout"] is None

gs, = run("gs-ad", 7, hex(low))
assert gs["layout"]["name"] == "gs_tex0"
assert gs["value"] == f"0x{low:016x}"
check_layout(gs, low)
unknown, = run("gs-ad", "0xffffffff", 0)
assert unknown["name"] is None and unknown["layout"] is None
priv, = run("gs-priv", "0x12000000", 7)
assert priv["kind"] == "gs_privileged" and priv["name"] == "pmode"
check_layout(priv, 7)

ipu, = run("ipu", "0x80000000")
assert ipu["name"] == "pack" and ipu["pinned_runtime_handler"] is False
unknown, = run("ipu", "0xf0000000")
assert unknown["name"] is None and unknown["pinned_runtime_handler"] is None
assert unknown["layout"] is None

sif, = run("sif", "0x12345610", 0, "0x8000000a", "0xffffffff")
assert sif["name"] == "rpc_call" and sif["psize"] == 16 and sif["dsize"] == 0x123456
assert sif["raw"] == [0x12345610, 0, 0x8000000a, 0xffffffff]
unknown, = run("sif", 0, 0, "0xffffffff", 0)
assert unknown["name"] is None

timer, = run("timer", "0xabcdef01")
check_layout(timer, 0xabcdef01)
mmio, = run("mmio", "0x1000e010")
assert mmio["observed_policy"]["policy"] == "split"
assert mmio["observed_policy"]["fields"]
mailbox, = run("mmio", "0x1d000020")
assert mailbox["sif_mailboxes"][0]["name"] == "msflag"
assert mailbox["sif_mailboxes"][0]["side"] == "iop"
assert mailbox["sif_mailboxes"][0]["observed_write"] == "clear_bits"
unknown, = run("mmio", "0xffffffff")
assert unknown["name"] is None and unknown["names"] == []
assert unknown["observed_policy"] is None and unknown["sif_mailboxes"] == []

with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "capture"
    path.write_bytes(struct.pack("<11I", 0x4a0201ff, 0x12345678, 0x800002ff,
                                 0x11111111, 0x2ff, 0x14000000, 0x4a010000,
                                 0x22222222, 0x800002ff, 0x15000200, 0x1700ffff))
    first, second, resume, final, summary = run("mpg-launches", path, "vu0")
    assert first["candidate_pc"] == second["candidate_pc"] == 0
    assert first["slots"][0]["lower"] == 0x11111111
    assert second["slots"][0]["lower"] == 0x22222222
    assert second["slots"][0]["writes"] == 2
    assert first["slots"][1]["pc"] == 0xff8
    assert first["slot_count"] == 512 and first["known_pairs"] == 2
    assert first["sparse_fnv1a64"] != second["sparse_fnv1a64"]
    assert resume["candidate_pc"] is None and resume["entry_known"] is None
    assert resume["command_offset"] == 40 and resume["raw"] == 0x1700ffff
    assert final["kind"] == "static_mpg_image" and final["slots"] == resume["slots"]
    assert summary["entries"] == 3
    image, = run("mpg-stream", path, "vu1")
    assert image["slot_count"] == 2048 and image["known_pairs"] == 3
    assert image["overwritten_pairs"] == 0
    path.write_bytes(path.read_bytes()[:35])
    run("mpg-launches", path, "vu0", success=False)

    # VUTR v3 initial image, followed by a delta TPC at the last valid pair.
    registers = bytes(67 * 16)
    code = bytearray(16384)
    struct.pack_into("<2I", code, 0x3ff8, 0xabcdef01, 0x12345678)
    trace = (b"VUTR" + struct.pack("<I", 3) + b"R" + registers +
             b"M" + bytes(16384) + b"I" + code + b"P" +
             b"r" + bytes([58]) + struct.pack("<2Q", 0x3ff8, 0xffffffffffffffff) +
             b"L" + struct.pack("<2I", 0x3ffc, 4) + b"P")
    path.write_bytes(trace)
    first, last, summary = run("vutrace", path)
    assert first["index"] == 0 and first["load"] is None and first["store"] is None
    assert last["evidence"] == "trace_record" and last["trace_version"] == 3
    assert last["pc"] == 0x3ff8 and last["packet_offset"] == len(trace) - 1
    assert last["lower"] == 0xabcdef01 and last["upper"] == 0x12345678
    assert last["tpc_raw_high"] == "0xffffffffffffffff"
    assert last["load"] == {"address": 0x3ffc, "size": 4}
    assert summary["entries"] == 2
    path.write_bytes(trace[:-1])
    run("vutrace", path, success=False)
    path.write_bytes(b"VUTR" + struct.pack("<I", 2))
    run("vutrace", path, success=False)

# Separate opt-in primary inventory; legacy evidence labels unchanged.
from collections import Counter
result = subprocess.run([str(exe), "--json", "primary-inventory"],
                        capture_output=True, text=True, check=True)
inventory = json.loads(result.stdout)
assert inventory["kind"] == "primary_hardware_inventory"
assert inventory["interchange_version"] == 1
assert inventory["evidence"] == "primary_specification"
rows = inventory["registers"]
assert inventory["count"] == len(rows) == 137
assert Counter(row["domain"] for row in rows) == {
    "intc": 2, "timer": 14, "dmac": 9, "dmac_channel": 44,
    "vif": 42, "gif": 10, "gs_transfer": 5, "gs_privileged": 4,
    "ipu": 6, "sif": 1,
}
assert len({(row["space"], row["location"]) for row in rows}) == len(rows)
assert all(row["edition"] == "6.0" and 0 < row["first_page"] <= row["last_page"]
           for row in rows)
by_id = {(row["space"], row["location"]): row for row in rows}
imr = by_id["gs_privileged_index", 0x41]
assert imr["required_one_mask"] == "0x0000000000006000"
assert imr["write_mask"] == "0x0000000000001f00"
assert by_id["gs_ad", 0x54]["documented_mask"] == "0xffffffffffffffff"
assert by_id["ee_mmio", 0x10002010]["write_mask"] == "0x0000000047f30000"
assert by_id["ee_mmio", 0x10003c60]["width_conflict"] is True
sif = by_id["ee_mmio", 0x1000f230]
assert all(sif[key] is None for key in ("access", "documented_mask", "read_mask", "write_mask"))
assert by_id["ee_mmio", 0x10007010]["width_bits"] == 128
assert by_id["ee_mmio", 0x10003810]["write_mask"] == "0x000000000000000f"
for args in (("primary-inventory",), ("--json", "primary-inventory", "1")):
    bad = subprocess.run([str(exe), *args], capture_output=True, text=True, check=False)
    assert bad.returncode != 0 and not bad.stdout
