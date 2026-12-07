"""Cache inventory controls: changed, deleted and added files must reject."""
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools" / "ci_toolchain_cache.py"


def run(mode, root, key="test", expected=True):
    result = subprocess.run([sys.executable, "-W", "error", str(SCRIPT), mode,
                             "--root", str(root), "--key", key],
                            capture_output=True, text=True)
    if (result.returncode == 0) != expected:
        raise RuntimeError(result.stdout + result.stderr)


def main():
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        item = root / "compiler"
        item.write_bytes(b"original")
        (root / "lib").mkdir()
        (root / "lib" / "header").write_bytes(b"header")
        run("seal", root)
        run("verify", root)
        run("verify", root, "different", expected=False)
        item.write_bytes(b"modified")
        run("verify", root, expected=False)
        item.write_bytes(b"original")
        extra = root / "extra"
        extra.write_bytes(b"unexpected")
        run("verify", root, expected=False)
        extra.unlink()
        item.unlink()
        run("verify", root, expected=False)
        item.write_bytes(b"original")
        run("verify", root)
        if sys.platform != "win32":
            item.chmod(0o755)
            run("verify", root, expected=False)
    print("Exact cache inventory controls passed")


if __name__ == "__main__":
    main()
