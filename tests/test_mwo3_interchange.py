import json
import pathlib
import struct
import subprocess
import sys
import tempfile


def fixture(load=0x1000, bss=0x1080, repeat=0x1080, name=b"\x80a\0\xff"):
    return (b"MWo3" + struct.pack("<7I", 2, load, 8, 4, 64, bss, repeat)
            + name.ljust(32, b"\0") + bytes(range(12)))


def run(tool, path, data):
    path.write_bytes(data)
    return subprocess.run([tool, str(path)], capture_output=True, check=False)


def main():
    tool = sys.argv[1]
    with tempfile.TemporaryDirectory() as temp:
        path = pathlib.Path(temp) / "synthetic.bin"
        good = fixture()
        result = run(tool, path, good)
        assert result.returncode == 0, result.stderr
        assert result.stderr == b""
        report = json.loads(result.stdout)
        assert report == {
            "kind": "mwo3_overlay", "interchange_version": 1,
            "profile": "ps2kit_mwo3_header_inclusive_observation",
            "number": 2, "load": 4096, "text_size": 8, "data_size": 4,
            "bss_size": 64, "bss_start": 4224, "bss_start_repeat": 4224,
            "raw_name_hex": good[32:64].hex(), "name_hex": "8061",
            "file_ranges": {"header": [0, 64], "text": [64, 72], "data": [72, 76]},
            "candidate_placement": {
                "header": {"begin": 4096, "end": 4160},
                "text": {"begin": 4160, "end": 4168},
                "data": {"begin": 4168, "end": 4172},
                "bss": {"begin": 4224, "end": 4288},
                "bss_starts_agree": True, "bss_aligned_128": True,
                "bss_after_image": True, "address_space_fits": True,
                "text_word_aligned": True,
            },
        }
        assert run(tool, path, good).stdout == result.stdout
        high = run(tool, path, fixture(0xffffffc0, 0xfffffff0, 0, bytes([255])*32))
        assert high.returncode == 0, high.stderr
        report = json.loads(high.stdout)
        p = report["candidate_placement"]
        assert p["text"] == {"begin": 4294967296, "end": 4294967304}
        assert p["bss"] == {"begin": 4294967280, "end": 4294967344}
        assert not p["address_space_fits"] and not p["bss_starts_agree"]
        assert not p["bss_after_image"] and not p["bss_aligned_128"]
        assert report["name_hex"] == report["raw_name_hex"] == "ff"*32
        for data in (b"", good[:63], good[:-1], good+b"\0", b"BAD!"+good[4:]):
            failure = run(tool, path, data)
            assert failure.returncode != 0 and not failure.stdout and failure.stderr
        # Opt-in neutral record, leaving the default record exactly unchanged.
        def observe(data):
            path.write_bytes(data)
            result = subprocess.run([tool, "--observe-header", str(path)], capture_output=True)
            assert result.returncode == 0, result.stderr
            return json.loads(result.stdout)

        neutral = observe(good)
        assert neutral["kind"] == "mwo_header_observation"
        assert neutral["interchange_version"] == 1
        assert neutral["version_raw"] == ord("3")
        assert neutral["raw_header_hex"] == good[:64].hex()
        assert neutral["selected_interpretation"] is None
        assert neutral["candidate_payload_extent"] == "equal"
        assert neutral["hypotheses"]["decompedia_report"]["numeric_extent"] == 0
        alternate = bytearray(good[:64])
        alternate[3] = 0
        struct.pack_into("<II", alternate, 24, 0x2000, 0x2010)
        neutral = observe(alternate)
        assert neutral["version_raw"] == 0
        assert neutral["candidate_payload_extent"] == "shorter"
        assert not neutral["hypotheses"]["ps2kit_mwo3"]["version_matches"]
        assert not neutral["hypotheses"]["ps2kit_mwo3"]["equal_words"]
        assert neutral["hypotheses"]["decompedia_report"]["numeric_extent"] == 16
        assert run(tool, path, alternate).returncode != 0
        struct.pack_into("<II", alternate, 24, 0x2010, 0x2000)
        assert observe(alternate)["hypotheses"]["decompedia_report"]["numeric_extent"] is None
        path.write_bytes(b"MWo")
        failure = subprocess.run([tool, "--observe-header", str(path)], capture_output=True)
        assert failure.returncode != 0 and not failure.stdout
        path.unlink()
        failure = subprocess.run([tool, str(path)], capture_output=True, check=False)
        assert failure.returncode != 0 and not failure.stdout
        assert subprocess.run([tool], capture_output=True, check=False).returncode != 0


if __name__ == "__main__":
    main()
