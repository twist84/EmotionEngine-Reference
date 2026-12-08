# Phase M3 — Initial unwind format scope

2026-12-08. Primary format research, not implementation or acceptance.

## Format evidence

[ISO/IEC 23360-1-2:2017, LSB Core Generic 5.0](https://www.open-std.org/JTC1/SC22/LSB/docs/ISO-IECJTC1-SC22-OWGLSB_N0002-23360-1-2-LSB-5-0-Core-Generic-2017.pdf), printed pp.25–31, sections 10.5.2 and 10.6.2: ordinary record framing, CIE/FDE relationship, encoding components, augmentation and declared PC ranges. Text reviewed and pp.26,28,29 rendered; rendering p.30 failed, relevant text accessible. The LSB is general format evidence, not an R5900-specific ABI guarantee.

[Pinned Zword r5900_unwind.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/image/r5900_unwind.rs), blob 63dcad4e7c8cb0f72e18b873f9879b6067820c2b, lines 9–10,25–151: bounded section/record count, prior CIE association and narrowly screened GNU augmentation patterns. Its ABI2 gating and section mapping are in image.rs (M1 pin). These are source observations, not independent runtime results. No code imported.

## Proposed first native slice

- Parse an explicit bounded little-endian ELF32 .eh_frame byte span with caller-established linked section address/file offset; ordinary 32-bit record lengths only. Keep section-relative record and field offsets and raw encoded values.
- Accept a limited CIE version and augmentation vocabulary with directed evidence; bounded LEB128 consumption, prior CIE identity and negative/overflow checks. Extended lengths, unknown augmentations, unhandled encodings, malformed and truncated records explicitly distinguished.
- Separate pointer application from range magnitude. PC-relative start uses the encoded field coordinate; range is a length, not a second relocated address. Validate arithmetic in wider types and require aligned nonempty ranges within the 32-bit address space.
- Preserve duplicate/conflicting ranges as separate observations; no automatic promotion to function identities. CFI execution, unwind-state validation, personality calls and relocation application are not part of first slice.
- Linked ELF adapter later: unique named allocated uncompressed file-backed section, validated original offset, all-PT_LOAD overlap policy, bounded work, independent code-range corroboration. Do not impose the ABI2 text naming policy on EABI64 mixed sections; retain section names as evidence rather than proof. Relocatable ELF and unsupported relocation forms separate future scope.
- Native synthetic fixtures first, then additive machine-readable mode with version 1 compatibility and package consumers. Distinguish missing sections from parse rejection. No speculative raw scanning of private executables.

Four private SDBZ builds lack named unwind sections, as recorded in M2. M3 is general reference work, not a claim of improved SDBZ discovery. No source code, fixture bytes or external corpus redistribution.

## Initial native slice

Rechecked Linux Foundation LSB Core Generic 5.0 reproduced in the 2017 ISO working-draft document (printed pp.28–31, sections 10.6.2.1–10.6.2.2); p.28 screenshot reviewed, p.30 rendering failed but text available. The cover explicitly identifies this as a draft, not a published International Standard. Record length, backward CIE pointer coordinate, PC range magnitude and augmentation layout follow the format description. The pinned peer handles zR/zPLR, 0x00/03/0b/1b (lines 116–195); independent native reader bounds 32-bit LEB fields, preserves raw metadata, rejects null/unaligned/out-of-range starts and lengths, and does not evaluate CFI. The narrow zPLR personality encoding 0x80 and LSDA encoding 0x00 are recorded only as raw words; no dereference. 0x0b absolute ELF32 location bits retained, signed ranges interpreted as positive magnitudes, PC-relative 0x1b base is the location field. These are scoped interpretations, not a complete unwind implementation. Terminator ends parsing and remaining byte count is explicit. Exact prior CIE association uses sorted record coordinates; duplicate and conflicting ranges remain separate. Hard 16 MiB/100000 limits; smaller caller limits allowed. Original fixture covers both GNU patterns, empty augmentation, PC-relative negative displacement, high-address boundary, duplicate/overlap, truncation, invalid length/version/augmentation/encoding/LEB/CIE pointer/range and work/coordinate limits. Native CI and consumer validation pending. Linked ELF adapter and CLI remain next; no discovery changes or private input replay.
