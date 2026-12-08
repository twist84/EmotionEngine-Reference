"""Bounded content screen of the exact archive; emit coordinates, not source."""
import hashlib
import json
import pathlib
import re
import sys
import tarfile

from hpsx64_inventory import PIN

ROOT = "hpsx64/hps2x64/src/"
TARGETS = {
    "r5900/src/execute/R5900_Execute.cpp": (
        r"\b(?:TLBP|TLBR|TLBWI|TLBWR|ERET|MTC0|MFC0)\b",),
    "r5900/src/R5900.cpp": (
        r"\b(?:Count|Compare|EntryHi|EntryLo0|EntryLo1|PageMask|Wired|Random|Cause|Status)\b",),
    "dma/src/PS2_Dma.cpp": (
        r"\b(?:D_STAT|D_CTRL|D_PCR|SIS|MEIS|BEIS|CIS|CIM|SIM|MEIM)\b",
        r"\b\w*(?:Interrupt|IRQ|Transfer|Chain)\w*\b",),
    "intc/src/PS2_Intc.cpp": (r"\b\w*(?:Interrupt|IRQ|STAT|MASK)\w*\b",),
    "vu/src/VU.cpp": (r"\b\w*(?:VIF|GIF|PATH|DIRECT|UNPACK)\w*\b",),
    "gpu/src/PS2_Gpu.cpp": (r"\b\w*(?:GIF|PATH|SIGNAL|FINISH)\w*\b",),
}


def screen(archive, inventory):
    with archive.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != PIN:
            raise ValueError("archive digest mismatch")
    expected = {row["path"]: row for row in inventory["source_files"]}
    records = []
    with tarfile.open(archive, "r|xz") as stream:
        for member in stream:
            if not member.name.startswith(ROOT):
                continue
            relative = member.name[len(ROOT):]
            if relative not in TARGETS:
                continue
            if not member.isfile() or member.size > 2_000_000:
                raise ValueError("unexpected selected member")
            with stream.extractfile(member) as source:
                raw = source.read()
            digest = hashlib.sha256(raw).hexdigest()
            if digest != expected[member.name]["sha256"]:
                raise ValueError("source identity mismatch")
            lines = raw.decode("latin-1").splitlines()
            hits = {}
            for pattern in TARGETS[relative]:
                for number, line in enumerate(lines, 1):
                    for match in re.finditer(pattern, line, re.IGNORECASE):
                        token = match.group().lower()
                        hits.setdefault(token, set()).add(number)
            records.append({"path": member.name, "sha256": digest,
                            "line_count": len(lines),
                            "identifier_hits": {key: sorted(value)
                                                for key, value in sorted(hits.items())}})
    if len(records) != len(TARGETS):
        raise ValueError("missing selected sources")
    return {"schema_version": 1, "archive_sha256": PIN,
            "evidence": "lexical source screen, not semantic or executable evidence",
            "records": sorted(records, key=lambda row: row["path"])}


if __name__ == "__main__":
    archive, inventory, output = map(pathlib.Path, sys.argv[1:])
    result = screen(archive, json.loads(inventory.read_text(encoding="utf-8")))
    output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"Screened {len(result['records'])} verified source files")
