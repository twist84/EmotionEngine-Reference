"""Native ERX provider-policy interchange, including malformed requests."""
import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

tool = Path(sys.argv[1]).resolve()
big_id = (1 << 64) - 1
other_id = (1 << 53) + 1
header = list(struct.unpack("<8I", b"ErXsTuB\0" + struct.pack(
    "<6I", 0, 0, 0x2000, 0x12340002, 0x1000, 0x1020)))
name = "6cff"  # Arbitrary non-UTF8 byte name.
providers = [
    (big_id, 0x2000, name, 0x43210002, "sentinel", [0, 0x2000, 0]),
    (other_id, 0x3000, name, 0x12340002, "word_limit", [0, 0x3000]),
    (3, 0x4000, "6cfe", 0x12340002, "sentinel", [0, 0x4000]),
]


def request(policy="ignore", active=(big_id,), records=providers, ordinal=1,
            raw_header=header, slot=0x1008, first=0x4d, import_name=name):
    parts = ["ERX_POLICY_V1", policy, *map(str, raw_header), import_name,
             str(slot), str(first), str(0x24000000 | ordinal), str(len(active)),
             *map(str, active), str(len(records))]
    for ident, address, lib, version, stop, words in records:
        parts += [str(ident), str(address), lib, str(version), stop, str(len(words)), *map(str, words)]
    return " ".join(parts)


with tempfile.TemporaryDirectory() as directory:
    path = Path(directory) / "request.txt"

    def run(raw, success=True):
        path.write_text(raw, encoding="ascii")
        result = subprocess.run([str(tool), "--erx-provider-policy-json", str(path)],
                                capture_output=True, timeout=30, check=False)
        assert (result.returncode == 0) == success, result.stderr
        if not success:
            assert not result.stdout
            return None
        return json.loads(result.stdout)

    report = run(request("exact_low16"))
    assert report["kind"] == "erx_provider_policy_observations"
    assert report["interchange_version"] == 1
    assert report["policy_source"] == "caller_supplied_unverified"
    assert report["name_hex"] == name and report["stub_header_words"] == header
    assert report["active_providers"] == [str(big_id)]
    assert report["status"] == "unique_nonzero_word" and report["unique_candidate"] == 0
    assert report["provider_count"] == 3 and len(report["candidates"]) == 2
    first, second = report["candidates"]
    assert first["provider"] == str(big_id) and first["raw_word"] == 0x2000
    assert second["provider"] == str(other_id) and not second["active"]
    assert second["status"] == "incomplete_record"
    assert run(request("exact_raw"))["status"] == "no_matching_record"
    assert run(request("exact_raw", active=(other_id,)))["status"] == "incomplete_record"
    assert run(request("exact_low16", active=(big_id, other_id)))["status"] == "ambiguous_records"
    assert run(request(ordinal=2))["status"] == "zero_word"
    assert run(request(ordinal=65535))["status"] == "missing_ordinal"
    assert run(request(active=()))["status"] == "no_matching_record"
    assert run(request(records=[providers[0], providers[0]]))["status"] == "ambiguous_records"
    assert run(request().replace(str(big_id), "0xffffffffffffffff"))["active_providers"] == [str(big_id)]
    for invalid in (request("newest"), request(active=(big_id, big_id)),
                    request(active=(1 << 64,)), request(import_name="00"),
                    request(import_name="ffz1"), request(slot=0x1004), request(first=0),
                    request(raw_header=[0] * 8), request() + " extra", request().rsplit(" ", 1)[0],
                    request(records=[(1, 0, name, 2, "unknown", [])]),
                    request(records=[(1, 0, "00", 2, "sentinel", [])])):
        run(invalid, success=False)
    run("ERX_POLICY_V1 ignore " + " ".join(map(str, header)) +
        " 6cff 4104 77 603979777 4097", success=False)
    run(request(records=[]).rsplit(" ", 1)[0] + " 4097", success=False)
    run(request(records=[]).rsplit(" ", 1)[0] + " 1 1 0 6cff 2 sentinel 1000001", success=False)
print("ERX provider policy interchange: OK")
