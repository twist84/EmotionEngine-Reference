"""Directed, synthetic encoding examples; no guest program or SDK required."""
from validate_reference import read


def select(records, word, domain=None):
    matches = [
        entry for entry in records
        if entry.get("word") == domain
        and word & int(entry["mask"], 16) == int(entry["value"], 16)
    ]
    assert len(matches) == 1, (hex(word), domain, matches)
    return matches[0]["name"]


def check():
    cpu = read("isa/r5900-leaves.json")["records"]
    macro = read("isa/cop2-macro.json")["records"]
    micro = read("isa/vu-micro-leaves.json")["records"]
    for word, name in (
        (0x00000000, "sll"),
        (0x2402ffff, "addiu"),
        (0x1000ffff, "beq"),
        (0x70000008, "paddw"),
        (0x70000048, "psubw"),
        (0x45010000, "bc1t"),
        (0x46000004, "sqrt_s"),
        (0x42000018, "eret"),
        (0x48000000 | (1 << 21), "qmfc2"),
    ):
        assert select(cpu, word) == name
    for word, name in (
        (0x4a000028, "vadd"),
        (0x4a000038, "vcallms"),
        (0x4a000032, "viaddi"),
        (0x4a0001ff, "vclipw"),
    ):
        assert select(macro, word) == name
    for word, domain, name in (
        (0x00000028, "upper", "add"),
        (0x000001ff, "upper", "clip"),
        (0x000002ff, "upper", "nop"),
        (0x400007ff, "lower", "b"),
        (0x80000032, "lower", "iaddi"),
        (0x8000037c, "lower", "lqi"),
        (0x800006fc, "lower", "xgkick"),
    ):
        assert select(micro, word, domain) == name
    print("Synthetic selector examples: OK")


if __name__ == "__main__":
    check()
