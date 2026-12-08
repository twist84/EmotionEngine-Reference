"""Execute only structurally recognized, hash-pinned source statements.

Generated source is temporary and never uploaded. All adapter inputs and
register widths are supplied by this experiment, not inferred from hardware.
"""
import hashlib
import json
import pathlib
import re
import sys
import tarfile

PIN = "580553c0d28cf27c49f5bfbbce43a365d536009455fea244e3e0d2bedb56c8cd"
FILE = "hpsx64/hps2x64/src/intc/src/PS2_Intc.cpp"
FILE_SHA = "d3a2263f411e488d9adf8df9fd6ed26796ebbe216dc8f895646519973069bbcc"
TARGETS = ((228, "clear"), (245, "toggle"), (268, "set"),
           (274, "clear"), (299, "set"))
IDENT = r"[A-Za-z_][A-Za-z_0-9]*"
LHS = (r"(?:(?P<owner>" + IDENT + r")\s*->\s*)?"
       r"(?P<reg>I_(?:STAT|MASK)_Reg)"
       r"(?:\s*\.\s*(?P<field>" + IDENT + r"))?")
STMT = re.compile(r"^\s*" + LHS + r"\s*(?P<op>&=|\^=|\|=)\s*(?P<rhs>[^;]+);\s*$")


def parse(line, number, operation):
    statement = STMT.fullmatch(line)
    if statement is None:
        raise ValueError(f"unsupported statement shape at {number}")
    parts = statement.groupdict()
    expected_reg = "I_MASK_Reg" if operation == "toggle" else "I_STAT_Reg"
    expected_op = {"clear": "&=", "toggle": "^=", "set": "|="}[operation]
    if parts["reg"] != expected_reg or parts["op"] != expected_op:
        raise ValueError(f"unexpected register or operator at {number}")
    rhs = re.sub(r"[\s()]", "", parts["rhs"])
    if operation == "clear":
        if not rhs.startswith("~"):
            raise ValueError(f"missing clear complement at {number}")
        rhs = rhs[1:]
    direct = re.fullmatch(IDENT, rhs)
    shift = re.fullmatch(r"1(?:[uU](?:[lL]{1,2})?|[lL]{1,2})?<<(" + IDENT + r")", rhs)
    if not direct and not shift:
        raise ValueError(f"unsupported operand grammar at {number}")
    operand = direct.group() if direct else shift.group(1)
    if operand in {parts["owner"], parts["reg"], "s_adapter", "s_register", "storage", "initial", "input"}:
        raise ValueError(f"operand collision at {number}")
    # The actual expression, including parentheses, is retained verbatim.
    # Only one 32-bit adapter field is exposed; no device callback executes.
    register = parts["reg"]
    field = parts["field"]
    owner = parts["owner"]
    if field:
        declaration = f"struct s_register {{ std::uint32_t {field}; }};"
        member = f"s_register {register};"
        initial = "{initial}"
    else:
        declaration = ""
        member = f"std::uint32_t {register};"
        initial = "initial"
    if owner:
        setup = (f"{declaration} struct s_adapter {{ {member} }}; "
                 f"s_adapter storage{{{initial}}}; auto* {owner} = &storage;")
        target = f"{owner}->{register}"
    else:
        setup = f"{declaration} {member[:-1]} = {initial};"
        target = register
    if field:
        target += "." + field
    code = (f"static std::uint32_t expression_{number}(std::uint32_t initial, std::uint32_t input)\n"
            "{\n" + setup + f"\nconst auto {operand} = input;\n"
            + line.strip() + "\nreturn " + target + ";\n}\n")
    return code, {"line": number, "operation": operation,
                  "operand": "bit_index" if shift else "raw_mask",
                  "register": register, "member": field, "owner": owner,
                  "operand_identifier": operand,
                  "statement_sha256": hashlib.sha256(line.encode("latin-1")).hexdigest()}


def extract(path):
    if path.stat().st_size > 20_000_000:
        raise ValueError("compressed size limit")
    with path.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != PIN:
            raise ValueError("archive digest mismatch")
    with tarfile.open(path, "r|xz") as archive:
        for member in archive:
            if member.name == FILE:
                if not member.isfile() or member.size > 100_000:
                    raise ValueError("unexpected source size")
                with archive.extractfile(member) as stream:
                    raw = stream.read()
                if hashlib.sha256(raw).hexdigest() != FILE_SHA:
                    raise ValueError("source digest mismatch")
                return raw
    raise ValueError("missing source")


def main():
    archive, output, report = map(pathlib.Path, sys.argv[1:])
    raw = extract(archive)
    lines = raw.decode("latin-1").splitlines()
    generated = []
    records = []
    for number, operation in TARGETS:
        # No source comment text is emitted or evaluated.
        line = lines[number - 1].split("//", 1)[0]
        code, coordinate = parse(line, number, operation)
        generated.append(code)
        records.append(coordinate)
    entries = []
    for row in records:
        line = row["line"]
        kind = {"clear": 0, "toggle": 1, "set": 2}[row["operation"]]
        shifted = "true" if row["operand"] == "bit_index" else "false"
        entries.append(f"{{{line}u,{kind}u,{shifted},expression_{line}}}")
    generated.append("static constexpr s_expression expressions[] = {" + ",".join(entries) + "};\n")
    output.write_text("\n".join(generated), encoding="utf-8")
    report.write_text(json.dumps({"schema_version": 1, "archive_sha256": PIN,
        "source_path": FILE, "source_sha256": FILE_SHA,
        "adapter_register_bits": 32, "adapter_input_bits": 32,
        "records": records}, indent=2) + "\n", encoding="utf-8")
    print(f"Prepared {len(records)} exact isolated statements")


if __name__ == "__main__":
    main()
