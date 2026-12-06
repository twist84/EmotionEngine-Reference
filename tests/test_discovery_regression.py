"""Exercise Stage 7 with the real native CLI and a synthetic archived inventory."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    tool, image = (Path(value).resolve() for value in sys.argv[1:])
    script = Path(__file__).resolve().parents[1] / "integrations/discovery_regression.py"
    with tempfile.TemporaryDirectory() as directory:
        archive = Path(directory) / "archive.json"
        archive.write_text(json.dumps({"discovered_entries": ["0x1000", "0x1008", "0x2000", "0x1008"]}),
                           encoding="utf-8")
        args = [sys.executable, str(script), "--elf-tool", str(tool), "--elf", str(image),
                "--archive", str(archive), "--elf-sha256", hashlib.sha256(image.read_bytes()).hexdigest(),
                "--archive-sha256", hashlib.sha256(archive.read_bytes()).hexdigest(),
                "--reference-revision", "1" * 40]
        report = json.loads(subprocess.check_output(args, timeout=120))
        assert report["kind"] == "ee_private_discovery_regression"
        assert report["archived_entries"] == 3 and report["revision_association"] == "caller_attested"
        assert report["stages"]["direct"]["matches"] == 2
        assert report["stages"]["retained"]["matches"] == 2
        assert report["stages"]["retained"]["missing"] == 1
        assert "private_residuals" not in report
        assert len(report["wall_ms_including_process_io"]) == 7
        private = json.loads(subprocess.check_output(args + ["--include-addresses"], timeout=120))
        assert private["private_residuals"]["missing_archived"] == [0x2000]
        archive.write_text("{}", encoding="utf-8")
        failed = subprocess.run(args, capture_output=True, timeout=30)
        assert failed.returncode != 0 and not failed.stdout and b"SHA-256 mismatch" in failed.stderr
    print("Private discovery regression: OK")


if __name__ == "__main__":
    main()
