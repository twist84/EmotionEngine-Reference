# Phase M2 — ELF declaration and section observations

2026-12-08. Initial native implementation, validation pending.

## Evidence

- [Pinned PS2Dev binutils MIPS header](https://github.com/ps2dev/binutils-gdb/blob/530530b9df4ca59bb66fa01f31a6fc5600f67c97/include/elf/mips.h#L179-L296), blob 4bd86307120aea5fcbe71d65d62701a4fe50a944: link flags, ABI2, ISA and ABI masks, EABI64, R5900 machine value. These are toolchain declarations rather than verified calling conventions.
- [Pinned Zword mips.rs lines 8–28](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/mips.rs#L8-L28), blob f5e9bf0cf403e99fc415fca14041a217b334ef30: narrow linked R5900 profile requires ISA III plus R5900 machine plus either EABI64 or ABI2, ignoring the three link flags; not equivalent to the existing machine-field test.
- [Pinned image.rs lines 9051–9066, 9198–9237](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/image.rs#L9198-L9237), blob 3608ddf706bedccedaddfac6f7008473081fdd01: ABI2 text section naming policy, not an architectural requirement. [Published disc report](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/benchmarks/playstation2-disc-boot.md), blob 31439a4d4f9135ac0b71aaa0fae4e7778e14d2c5: adjacent executable-flagged .text and .vutext observed in HOEPS2, not independently reproduced here.
- Existing native ELF parser, DVP mapping, mixed WAX observations and discovery mapping retained. Existing mapper rejects all overlapping PT_LOAD memory ranges including non-executable and BSS mappings; retain this stricter policy rather than adopting peer overlap rules.

## Scope

Independent C++23 header observes raw profile components and distinct name/type hints, with no change to parser admission, legacy discovery or CLI. Section flags, file-backed status, name and mapping are separate. Map only eligible uncompressed allocated executable nonempty file-backed non-DVP sections using the existing word mapper. Record mismatch when ELF section offset and mapped file offset differ. A mapped .vutext is not evidence of EE code. Typed DVP observations are not linked CPU mappings. No full-file scan is introduced; caller controls number of calls and name budget. No ABI, ownership, CPU legality or VU unit identity inferred.

Directed synthetic test includes eight link-bit combinations for each supported declaration, conflicting and missing ABI, wrong ISA/machine and extensions, non-executable ELF, mixed EE/VU/WAX sections, invalid index and name budget, offset mismatch, non-executable BSS overlap, typed DVP, compressed and NOBITS sections, unaligned section. Package consumer includes the additive header. No upstream code or benchmark input copied.

Linux integrated CI pending; Windows temporarily deferred by owner. No local build or private game replay claimed. Remaining M2 work: review results and any actual corpus classification separately; preserve current discovery defaults.

## M2 scoped validation and private four-build inspection

Implementation [56ddb1e](https://github.com/twist84/EmotionEngine-Reference/commit/56ddb1ebe4fff83c8b0be95d8f2b2e009fb1625b). [Linux integrated 48102322345](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48102322345) job 147604669618: 157/157 CTest including reference_r5900_elf_profile, historical scalar/MMI 816/816, installed and embedded consumers passed. [ASan/UBSan 48102322253](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48102322253) job 147604669377: 157/157 and both consumers passed. Job logs checked; no new Windows run (owner deferral).

Independent local read-only ELF header and section-table inspection of four original private variants from the owner Library archive (SHA-256 cac25790dfc8f25314b2b391f93213643e9dbc57ba88712f7fef340e3d5219e3, ZIP CRC passed). Each ELF was hashed locally; USA matches the existing accepted SHA-256. Other variant identities retained privately in the inspection, not published here. All four are ELF32 little-endian ET_EXEC/EM_MIPS with flags 0x20924000 (ISA III, R5900 machine, EABI64 declaration). Each has eight section records, five nonempty names, exactly one executable section, also WAX. No .init/.text/.text.* / .fini or .vutext name; no named .eh_frame, .eh_frame_hdr or .debug_frame. The inspection was a local independent raw table probe, not execution of the new native API or a replay of discovery. No raw bytes, addresses or private strings published.

Consequences: Zword's ABI2-specific unwind path is not directly applicable to these EABI64 builds; no named unwind sections to feed M3. Do not infer that embedded unwind data cannot exist. Preserve the existing executable mapping and mixed WAX discovery policy; do not require named text ranges for SDBZ. Native M2 scope validated on Linux; Windows and native private replay deferred. M3 remains independently useful for newer toolchain ELF inputs.
