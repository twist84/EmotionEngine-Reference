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


# Recognize only specific operator shapes in the pinned INTC source.
# No control-flow, build configuration or operand equivalence inference.
# Accept explicit object/member qualifiers and parentheses, without
# treating arbitrary references as matching register operands.
STAT = r"\bI_STAT_Reg\b(?:\s*(?:\.|->)\s*\w+)*"
MASK = r"\bI_MASK_Reg\b(?:\s*(?:\.|->)\s*\w+)*"
INTC_PATTERNS = {
    "status_clear_compound": STAT + r"\s*&=\s*\(*\s*~",
    "status_clear_assignment": STAT + r"\s*=\s*\(*\s*" + STAT + r"\s*\)*\s*&\s*\(*\s*~",
    "mask_toggle_compound": MASK + r"\s*\^=",
    "mask_toggle_assignment": MASK + r"\s*=\s*\(*\s*" + MASK + r"\s*\)*\s*\^",
    "pending_status_mask": STAT + r"\s*\)*\s*&\s*\(*\s*" + MASK + "|" + MASK + r"\s*\)*\s*&\s*\(*\s*" + STAT,
    "raise_status_compound": STAT + r"\s*\|=",
}

# Only operator categories and line coordinates; do not emit source text.
# This makes unrecognized syntactic forms visible for a follow-up review.
def intc_register_shapes(source):
    rows = []
    for number, line in enumerate(source.splitlines(), 1):
        if not (210 <= number <= 365):
            continue
        registers = []
        for label, pattern in (("status", STAT), ("mask", MASK)):
            registers.extend({"register": label,
                              "member_qualified": bool(re.search(r"\.|->", m.group()))}
                             for m in re.finditer(pattern, line, re.IGNORECASE))
        if registers:
            operators = re.findall(r"&=|\^=|\|=|==|!=|&&|\|\||<<|>>|->|[&^|~=]", line)
            rows.append({"line": number, "registers": registers, "operators": operators})
    return rows


def intc_operator_screen(raw):
    # Preserve line coordinates when removing comments. Only report
    # exact lexical matches; absence is not a negative semantic result.
    source = raw.decode("latin-1")
    source = re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: "\n" * m.group().count("\n"),
                    source, flags=re.DOTALL)
    return {"matches": {key: [source.count("\n", 0, match.start()) + 1
                             for match in re.finditer(pattern, source, re.IGNORECASE)]
                        for key, pattern in INTC_PATTERNS.items()},
            "register_shapes": intc_register_shapes(source)}


def screen(archive, inventory):
    with archive.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != PIN:
            raise ValueError("archive digest mismatch")
    expected = {row["path"]: row for row in inventory["source_files"]}
    records = []
    intc_operators = {}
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
            if relative == "intc/src/PS2_Intc.cpp":
                intc_operators = intc_operator_screen(raw)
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
            "records": sorted(records, key=lambda row: row["path"]),
            "intc_operator_observations": intc_operators}


if __name__ == "__main__":
    archive, inventory, output = map(pathlib.Path, sys.argv[1:])
    result = screen(archive, json.loads(inventory.read_text(encoding="utf-8")))
    output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"Screened {len(result['records'])} verified source files")
