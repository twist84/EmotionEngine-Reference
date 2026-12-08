"""Hash-pinned, temporary isolation of PCSX2 device handlers/predicates."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys

PIN = "ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880"
FILES = {
    "Dmac.cpp": "1da71e6ec972a6f586e6d585b7ac0b18e438516a",
    "R5900.cpp": "b0681014488ba275b383e35e8ca68e5c0ad21b33",
    "Gif_Unit.h": "6b6fde5d5ac4b42c066e5968b97aa6a3f365ee11",
    "R5900.h": "b3aa90d2da04254d8760fba96e85d94354eef38c",
    "Vif_Codes.cpp": "6f71cb33f477197ebb5869465910178b621adf64",
}


def main():
    root, temp, report = map(Path, sys.argv[1:])
    if subprocess.check_output(["git", "-C", str(root), "rev-parse", "HEAD"],
                               text=True).strip() != PIN:
        raise ValueError("wrong peer pin")
    sources = {}
    identities = {}
    for name, expected in FILES.items():
        raw = (root / "pcsx2" / name).read_bytes()
        blob = hashlib.sha1(b"blob " + str(len(raw)).encode() + b"\0" + raw).hexdigest()
        if blob != expected:
            raise ValueError("wrong peer blob: " + name)
        sources[name] = raw.decode("utf-8").splitlines()
        identities[name] = {"blob": blob, "sha256": hashlib.sha256(raw).hexdigest()}
    coordinates = []

    def extract(name, first, last, marker):
        part = "\n".join(sources[name][first-1:last]) + "\n"
        if marker not in part:
            raise ValueError("unexpected coordinate: " + marker)
        coordinates.append({"file": name, "first": first, "last": last,
                            "sha256": hashlib.sha256(part.encode()).hexdigest()})
        return part

    write = extract("Dmac.cpp", 539, 540, "psHu16(0xe010)")
    gate = extract("R5900.cpp", 351, 357, "static bool cpuIntsEnabled")
    pending = extract("R5900.cpp", 478, 495, "__fi void cpuTestDMACInts")
    gif = extract("Gif_Unit.h", 858, 881, "bool Path3Masked() const")
    macros = extract("Vif_Codes.cpp", 13, 21, "#define vif1Only()")
    direct = extract("Vif_Codes.cpp", 141, 185, "_vifCode_Direct")
    temp.mkdir(parents=True, exist_ok=True)
    (temp / "dmac.inc").write_text(
        gate + pending + "\nstatic void write_status(std::uint32_t value)\n{\n" + write + "}\n")
    (temp / "gif.inc").write_text(gif)
    (temp / "vif.inc").write_text(macros + direct)
    report.write_text(json.dumps({"schema_version": 1, "revision": PIN,
                                  "files": identities, "coordinates": coordinates},
                                 indent=2)+"\n")


if __name__ == "__main__":
    main()
