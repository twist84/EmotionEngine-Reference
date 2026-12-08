"""Original synthetic R5900 ELF scope and declared frame observations."""
import argparse
import json
import struct
from pathlib import Path

from probe_bozo_discovery import BASE, DATA, JR_RA, addr, digest, make_elf, run

PIN = "13399e63690f8a15fdede1657a841b2aa420dcf6"
LIMITS = {"max_candidates": 256, "max_instructions": 4096, "max_scan_bytes": 4096}


def fixture(layout, flags):
    words = [0x24820001, JR_RA, 0, 0, 0x24820002, JR_RA, 0, 0]
    frames = []
    data = []
    if layout == "declared_frame":
        # Original zR CIE with explicit unsigned four-byte pointer encoding.
        frame = struct.pack("<II", 16, 0) + bytes([1, 122, 82, 0, 1, 124, 31, 1, 3, 0, 0, 0])
        for start, size in ((addr(4), 12), (addr(16), 4)):
            frame += struct.pack("<IIIII", 16, len(frame) + 4, start, size, 0)
            frames.append([start, start + size])
        frame += bytes(4)
        data = list(struct.unpack("<" + "I" * (len(frame) // 4), frame))
    raw = make_elf(words, data, [])
    struct.pack_into("<I", raw, 36, flags)
    section_at = struct.unpack_from("<I", raw, 32)[0]
    if layout == "mixed_wax":
        struct.pack_into("<I", raw, 76, 7)  # PT_LOAD flags RWX.
        struct.pack_into("<I", raw, section_at + 40 + 8, 7)
        # The final word is an embedded pointer, not declared code.
        struct.pack_into("<I", raw, 0x1000 + 28, addr(4))
    elif layout == "vu_section":
        # Same executable LOAD, two named executable sections.
        struct.pack_into("<I", raw, section_at + 40 + 20, 16)
        struct.pack_into("<10I", raw, section_at + 80, 0, 1, 6, addr(4), 0x1010, 16, 0, 0, 4, 0)
    elif layout == "sectionless":
        struct.pack_into("<I", raw, 32, 0)
        struct.pack_into("<HH", raw, 48, 0, 0)
    if layout in {"declared_frame", "vu_section"}:
        names = b"\0.text\0.data\0.strtab\0.symtab\0.shstrtab\0"
        extra = b".eh_frame\0" if layout == "declared_frame" else b".vutext\0"
        struct.pack_into("<I", raw, section_at + 80, len(names))
        if layout == "declared_frame":
            struct.pack_into("<I", raw, section_at + 80 + 8, 2)
        struct.pack_into("<II", raw, section_at + 200 + 16, len(raw), len(names + extra))
        raw += names + extra
    return raw, frames


def generate(root, native):
    root.mkdir(parents=True, exist_ok=False)
    manifest = []
    for layout in ("mixed_wax", "vu_section", "sectionless", "declared_frame"):
        for profile, flags in (("abi2", 0x20920021), ("eabi64", 0x20924001)):
            key = layout + "-" + profile
            folder = root / key
            folder.mkdir()
            image = folder / "image.elf"
            raw, frames = fixture(layout, flags)
            image.write_bytes(raw)
            for label, mode in (("calls", "--calls-json"), ("audit", "--entry-audit-json"),
                                ("mixed", "--mixed-entry-audit-json"), ("frames", "--eh-frame-json")):
                report = run([native, mode, image], folder / label)
                if report["interchange_version"] != 1:
                    raise ValueError("unexpected native interchange")
                (folder / (label + ".json")).write_text(json.dumps(report, sort_keys=True) + "\n")
            manifest.append({"case": key, "layout": layout, "profile": profile, "flags": flags,
                             "elf_sha256": digest(image), "frame_ranges": frames})
    (root / "manifest.json").write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n")
    print(f"{len(manifest)} scope fixtures generated")


def compare(root):
    manifest = json.loads((root / "manifest.json").read_text())
    if len(manifest) != 8:
        raise ValueError("unexpected fixture count")
    results = []
    for case in manifest:
        folder = root / case["case"]
        if digest(folder / "image.elf") != case["elf_sha256"]:
            raise ValueError("fixture digest mismatch")
        def load(label):
            return json.loads((folder / (label + ".json")).read_text())
        peer, frames = load("peer"), load("frames")
        layout, profile = case["layout"], case["profile"]
        refused = layout == "sectionless" and profile == "abi2"
        if refused:
            if not peer.get("open_error") or "candidates" in peer:
                raise ValueError("ABI2 missing-section control changed")
        else:
            if peer["limits"] != LIMITS or peer.get("limits_reached"):
                raise ValueError("unexpected peer budget")
            expected_scope = None if layout == "sectionless" else "r5900_instruction_sections"
            if peer.get("scope") != expected_scope:
                raise ValueError("unexpected peer scope")
            starts = [row["address"] for row in peer["candidates"]]
            if BASE not in starts or len(starts) != len(set(starts)):
                raise ValueError("invalid peer candidate set")
            high = addr(4 if layout == "vu_section" and profile == "abi2" else 8)
            if any(type(x) is not int or not BASE <= x < high or x % 4 for x in starts):
                raise ValueError("peer candidate outside scoped bytes")
        frame_starts = sorted({row["address"] for row in peer.get("candidates", [])
                               if any(e["kind"] == "r5900_frame" for e in row["evidence"])})
        if frame_starts != ([addr(4)] if layout == "declared_frame" and profile == "abi2" else []):
            raise ValueError("peer declared frame control changed")
        native_frames = [] if frames["frame"] is None else frames["frame"]["fdes"]
        if [[row["start"], row["end"]] for row in native_frames] != case["frame_ranges"]:
            raise ValueError("native frame observation changed")
        results.append({**case, "peer": peer, "native_frames": frames,
                        "native_calls": load("calls"), "native_audit": load("audit"),
                        "native_mixed": load("mixed")})
    report = {"schema": "zword-discovery-scope-observations-v1", "peer_revision": PIN, "cases": results}
    (root / "report.json").write_text(json.dumps(report, indent=2, sort_keys=True) + "\n")
    print(f"{len(results)} scope comparisons completed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--native", type=Path)
    args = parser.parse_args()
    if args.native:
        generate(args.root, args.native.resolve())
    else:
        compare(args.root)


if __name__ == "__main__":
    main()
