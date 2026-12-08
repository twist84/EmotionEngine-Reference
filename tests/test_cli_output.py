"""Check CLI exit status when a completed output cannot be delivered."""
import pathlib
import subprocess
import sys
import tempfile

from test_ee_data_flow_interchange import fixture as linked_fixture
from test_mwo3_interchange import fixture as overlay_fixture


def main():
    elf, disasm, hw, mwo3, toolchain, fingerprint, data_flow = sys.argv[1:]
    with tempfile.TemporaryDirectory() as directory:
        linked = pathlib.Path(directory) / "linked.elf"
        linked.write_bytes(linked_fixture([0x03e00008, 0]))
        overlay = pathlib.Path(directory) / "overlay.bin"
        overlay.write_bytes(overlay_fixture())
        commands = (
            ([elf, str(linked)], 1),
            ([elf, "--jsonl", str(linked)], 1),
            ([disasm, "ee", "0"], 1),
            ([disasm, "--json", "ee", "0"], 1),
            ([hw, "vif", "0"], 1),
            ([hw, "--json", "vif", "0"], 1),
            ([mwo3, str(overlay)], 1),
            ([toolchain, str(linked)], 1),
            ([fingerprint, "--symbols", str(linked)], 5),
            ([data_flow, str(linked), "0x1000"], 5),
        )
        for command, output_error in commands:
            good = subprocess.run(command, capture_output=True, timeout=30)
            assert good.returncode == 0 and good.stdout and not good.stderr, (command, good)
            with open("/dev/full", "wb") as sink:
                failed = subprocess.run(command, stdout=sink, stderr=subprocess.PIPE, timeout=30)
            assert failed.returncode == output_error, (command, failed)
        print(f"{len(commands)} successful output and failed-stream pairs passed")


if __name__ == "__main__":
    main()
