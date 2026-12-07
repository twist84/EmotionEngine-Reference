"""Collector contract test; fake compiler is deliberately not CodeWarrior."""
import hashlib
import json
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
FAKE = r"""import pathlib, struct, sys
if '--fail' in sys.argv:
    sys.exit(2)
p = pathlib.Path(sys.argv[sys.argv.index('-o')+1])
data = bytearray(224)
data[:7] = b'\x7fELF\x01\x01\x01'
struct.pack_into('<HHIIIIIHHHHHH', data, 16, 1,8,1,0,0,64,0,52,0,0,40,3,1)
names = b'\0.shstrtab\0.text\0'
data[184:184+len(names)] = names
struct.pack_into('<10I', data, 104, 1,3,0,0,184,len(names),0,0,1,0)
struct.pack_into('<10I', data, 144, 11,1,6,0,208,8,0,0,4,0)
struct.pack_into('<II', data,208,0x03e00008,0)
p.write_bytes(data)
"""


def main():
    with tempfile.TemporaryDirectory() as temp:
        directory = pathlib.Path(temp)
        fake = directory / "fake_compiler.py"
        fake.write_text(FAKE, encoding="ascii")
        base = [sys.executable, str(ROOT / "tools" / "collect_mwcc_codegen.py"),
                "--compiler", str(fake), "--runner", sys.executable,
                "--elf-tool", sys.argv[1], "--label", "synthetic-only",
                "--common-flag=--test-common", "--c-flag=--test-c",
                "--cxx-flag=--test-cxx"]
        out = directory / "out"
        command = base + ["--output", str(out)]
        p = subprocess.run(command, capture_output=True, check=True)
        assert b"Collected 3" in p.stdout
        manifest = json.loads((out / "manifest.json").read_text(encoding="utf-8"))
        assert manifest["label"] == "synthetic-only"
        assert manifest["compiler"]["sha256"] == hashlib.sha256(fake.read_bytes()).hexdigest()
        assert len(manifest["objects"]) == 3
        for row in manifest["objects"]:
            assert "--test-common" in row["argv"]
            assert ("--test-cxx" in row["argv"]) == row["source"].endswith(".cpp")
            assert ("--test-c" in row["argv"]) == row["source"].endswith(".c")
            assert row["object_sha256"] == hashlib.sha256((out / row["object"]).read_bytes()).hexdigest()
            assert row["inspection_sha256"] == hashlib.sha256((out / row["inspection"]).read_bytes()).hexdigest()
            assert not row["r5900_flag"]
        assert subprocess.run(command, capture_output=True).returncode != 0
        failed = directory / "failed"
        p = subprocess.run(base + ["--common-flag=--fail", "--output", str(failed)],
                           capture_output=True)
        assert p.returncode != 0 and not (failed / "manifest.json").exists()
    print("Codegen collector contract: source/tool identities, flags, fresh outputs, failure handling OK")


if __name__ == "__main__":
    main()
