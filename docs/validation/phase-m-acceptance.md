# Phase M — Final scoped Zword consolidation acceptance

Accepted 2026-12-08. This is acceptance of the independently justified reference facilities and recorded comparisons, not complete Zword equivalence, firmware emulation, physical hardware validation or production integration. The controlling native implementation is [7b5bf71d](https://github.com/twist84/EmotionEngine-Reference/commit/7b5bf71d6878aafe6b97d7ad7d6fe8cd4347a12b); final expanded test/evidence revision [b1d8df8c](https://github.com/twist84/EmotionEngine-Reference/commit/b1d8df8c9b5df5cff9042f69f5c95a41f95c1a55).

## Accepted scope by stage

| Stage | Accepted evidence and boundary |
| --- | --- |
| M1 | [Exact source inventory](../analysis/phase-m-zword-source-audit.md): pinned Zword archive and 18 scoped blobs, source lineage and declared root/package Apache-2.0 terms. Not a complete dependency/corpus rights audit. |
| M2 | [ELF declaration and section observations](../analysis/phase-m2-elf-classification.md): additive R5900 profiles and separate EE/VU/mapping hints, 157/157 Linux and sanitizer; private independent raw metadata inspection, not inferred ABI or ownership. |
| M3 | [Declared unwind ranges](phase-m3-acceptance.md): bounded CIE/FDE parser, linked adapter and optional version-1 CLI; 160/160 Linux/sanitizer, 28/28 legacy private byte parity, four missing_section observations. No relocation application or automatic discovery seeding. |
| M4 | [Decoder and operands](phase-m4-acceptance.md): 20,866 original unique words, 387/387 native identities reached, typed projections with explicit normalization and context boundaries; three primary-confirmed packed variable-shift operand-order corrections. |
| M5 | [Flow and traversal](phase-m5-acceptance.md): 23 actual peer graphs, original 46 projections retained, opt-in 23/23 entry-target agreement; narrow startup and tail provenance controls, default policies preserved. |
| M6 | [Architectural effects](phase-m6-acceptance.md): 8,697 common reviewed GPR hazard projections (8,541 explicit, 156 potential-write projections); additive SA/QFSRV, scalar HI/LO and integer/coprocessor memory-byte queries. Not full effects equivalence. |
| M7 | [Executed discovery](phase-m7-acceptance.md): 24 original synthetic ELF observations, original 16 report reproduced exactly, 16/16 raw hint and 10/16 retained audit sets, eight additional section/frame observations. No whole-program ownership or completeness claim. |
| M8 | [Private native parity](phase-m8-acceptance.md): four original authenticated builds, all 28 legacy output digests reproduced, four EABI64 missing_section observations, retained counts unchanged and zero conflicts. No new private peer/production execution. |
| M9 | [Boot provenance audit](../analysis/phase-m9-boot-provenance.md): standalone cooked primary ISO9660 metadata and unique BOOT2 target resolution, explicit refusal/limit states, exact declaration and selected interval coordinates, directed original controls. No raw-sector mapping, extraction, ELF identity or firmware selection claim. |

## M9 final validation

| Revision | Gate | Observed result |
| --- | --- | --- |
| 7b5bf71d | [Linux 48149080730](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48149080730), job 147770968905 | 162/162 CTest, 816/816 historical scalar/MMI, both consumers and existing interchange checks |
| 7b5bf71d | [ASan/UBSan 48149080708](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48149080708), job 147770967750 | 162/162 CTest and both consumers |
| b1d8df8c | [Linux 48150543118](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48150543118), job 147776208255 | 162/162 CTest including expanded boot fixture, 816/816 historical, both consumers |
| b1d8df8c | Earlier focused local strict GCC 14.2 and Clang 17 ASan/UBSan evidence | Expanded fixture passed, 16 deterministic repeats and all five resource limits; source blob 3ed717cdc16746ebd48c29b4b2d11c4943d06059 |
| All M9 | Windows | Owner deferred; no current Windows pass claimed |

M9 integrated job logs independently rechecked at final audit. No fresh full sanitizer run for the test-only final revision; native header 0fed965c95ede44faaa98a87afc621986e94d8c7 unchanged. No CLI or peer ISO execution required for the accepted library-only scope. No new private input needed.

## Final evidence reconciliation

- Checked actual Actions run metadata for all 46 distinct run IDs cited by M2–M8 scoped acceptance records and the M9 source/validation audit plus final expanded Linux run, and six intermediate M3 runs: 52/52 completed successfully, with expected implementation heads and workflow roles. The earlier domain records retain exact per-job logs, comparisons and observed counts; this is a run-metadata recheck, not a repeat execution or fresh inspection of all earlier logs.
- Live pinned Zword tree 13399e63690f8a15fdede1657a841b2aa420dcf6, 3372 entries, not truncated: 18/18 M1 blob pins match, and both M9 ISO/BOOT2 identities match (BOOT2 overlaps the M1 list). The five distinct pinned PS2Dev binutils M2/M3 blobs and two pinned PS2SDK M5 startup blobs also match. No source pin advanced. Primary/manual interpretations retain their earlier recorded edition/page evidence; no new primary manual review in this final batch.
- Four actual peer artifact metadata records rechecked: decoder 16190294978 (d112897bf0e9292639cfff7b639f4869e91fe5556080bad50e24ddfa472eb68f), flow 16196740876 (3971bb92b4a7832af60897fa4b5b42f3d398ee42fcb181e2f7a1c9a95fa8ca33), discovery 16205430366 (fc84aad6cc32526cc721f8efb8840387cd99ee422bd0ea8675fd95997e3ba7ad) and 16207886262 (735fc3dc26d1d2543f8e034a3c6fc24bf5309bee6c1f07fbe4b7f13b5cbc3e12). IDs and reported SHA-256 values match prior independently authenticated records; none expired at inspection. M3 final source artifact 16190588019 and M4 sanitizer artifact 16193961281 also match their recorded digests. No fresh archive download, SHA-256 or CRC recomputation claimed for these historical records.
- M9 source artifact 16210855306 (5f6535d03fbde0765ba6fed1551f44a6b325dde84cd1f92b3eecbaa1c6f36774), sanitizer 16211130298 (8655a508e3c31e351878b4f2b3cec66b6640c688a6413af9f72ce8cc634718b3), final test source 16211096291 (ee3ab46a8351763f027f79500f68d7d54b26a50bab1dc95edab29d51719d1dbf) and final historical integer 16210109230 (51de33553be3098ad1c08f87fb58ba7da70df30552489687df447b4fb48dd26d): Actions-reported SHA-256 identities only, not independent archive authentication in this final audit.
- M8 private input/archive/output digests and CRC retain their earlier verified scope. No fresh private reads, uploads or redistributions. Optional actual Zword retail discovery remains unexecuted; local Rust unavailable at M8.

## Compatibility and native tree audit

Complete untruncated tracked-tree comparisons from pre-M native cross-build revision [172df6d](https://github.com/twist84/EmotionEngine-Reference/commit/172df6df03dedc0975a0790047931b09b3bdff1f) to b1d8df8c: all 157 original include blobs retained, 155 byte-identical, two intentionally modified (generated instructions.inc and ee_flow.hpp). Nine additive headers: r5900_elf_profile, eh_frame, linked_eh_frame, linked_eh_frame_json, ee_sa, ee_hilo, ee_memory_effect, cop_memory_effect and ps2_boot. Of 14 original src blobs, 13 byte-identical; src/elf.cpp adds the unwind CLI. Existing package cmake blobs unchanged. Data ISA leaves changed only for the documented M4 correction in this comparison; CMake adds tests. No removed header or CLI source. From final M6 9db6e0b, all 165 existing include blobs and 14 src blobs unchanged; sole added header ps2_boot.hpp and CMake test registration. From 7b5bf71d to b1d8df8c, all 166 include and 14 src blobs, CMake and package cmake blobs unchanged.

Package 0.1.0, interface/interchange/source schema 1 retained. M3 adds an optional version-1 report; M4 intentionally corrects ordered arrays and text for PSLLVW/PSRLVW/PSRAVW without changing semantic field roles or schema. M5's new flow policy is opt-in, startup observation nontraversed. M6 and M9 are additive library queries, no new CLI report. M8 28/28 legacy output hashes reproduced on pre-M9 native implementation; native-tree identity establishes no subsequent edits to those dependencies, not a new private rerun. Existing CLI and package consumer gates passed at M9. No general claim of every possible output's byte equality or binary ABI equivalence.

## Remaining boundaries

- Keep primary fixed-field recognition, contextual legality, model support and physical observations separate. VISWR mask legality, BLTZALL conflicting prose, COP likely policy, non-GPR effects, raw SA representation, packed arithmetic/flags, floating-point precision, exceptions, device arbitration and scheduling remain scoped residuals; no hardware equivalence inferred.
- Unwind: broader native widths, actual relocations, ET_REL/dynamic handling and CFI execution remain outside scope. No named frame section is not proof of no embedded metadata. No mandatory homebrew/retail peer corpus or new rights assumption.
- Discovery: unresolved candidates, shared/alternate entry and context joins, missing hidden leaves, provisional correspondence and neighbourhood subset non-reproductions remain explicit. No claim of unique function ownership or complete reachability.
- Boot: caller establishes cooked geometry. This is path-local primary-tree inspection, not validation of all directory records or allocation overlaps throughout the disc. Case-folded plain ASCII names, one-block config, exact explicit version spelling and unique unversioned selection are conservative model policies. Unsupported selected system-use fields, zero-length extents, raw/XA/interleaved/multi-extent/multi-volume and alternate-tree mapping are excluded. Duplicate matches can stop with ambiguity before later malformed records are examined. No BIOS interpretation guarantee, cryptographic identity, ELF validation or extraction. Use a separately qualified ELF span and digest when needed.
- Windows is owner-deferred; no reinstatement, production repository change, mandatory Rust dependency, external submission, licence selection or publication of proprietary contents.

## Handover

Stop at this final Phase M scoped acceptance checkpoint. Next justified independent work, only upon owner instruction: revisit the existing cross-build neighbourhood residual analysis using bounded structural context, retain provisional groups and two subset non-reproductions, and preserve comparison/report compatibility. Other documented architectural and format residuals remain optional separately justified investigations. Windows qualification only upon owner reinstatement. No implementation of the next workstream is part of Phase M acceptance.
