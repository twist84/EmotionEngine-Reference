# Phase M3 — scoped acceptance

2026-12-08. Implementation [2fbae70](https://github.com/twist84/EmotionEngine-Reference/commit/2fbae70e7bec70d7c169a4b9ada4a1654bae8e0e).

## Integrated validation

| Gate | Run/job | Result |
|---|---|---|
| Linux | [48110825340](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48110825340), 147635050882 | 160/160 CTest; historical scalar/MMI 816/816; installed and embedded consumers passed |
| ASan/UBSan | [48110825163](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48110825163), 147635051436 | 160/160 CTest; installed and embedded consumers passed |
| Windows | Owner deferred | No fresh run |

Both logs checked for reference_linked_eh_frame and linked_eh_frame_cli_interchange passes, final CTest summary and consumer results. Earlier raw reader and adapter gates recorded in the [domain audit](../analysis/phase-m3-unwind-format.md).

## Exact-source private local regression

Recovered two exact tracked-source archives via Actions connector. Verified outer archive SHA-256 against Actions metadata, outer and inner ZIP CRC checks, and inner Git archive comment equals full expected commit. GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1, Release, normal repository warnings-as-errors, EE_REFERENCE_BUILD_TESTS=OFF, built ee-elf in both source trees. This was a target build, not a full local suite.

| Revision | Actions artifact | Outer SHA-256 | ee-elf SHA-256 |
|---|---|---|---|
| 6241d6fa482df698241c35ecf0a39b568d2428f1 | 16187812723 | e04d5126e162ac1c41ab1c8976fe896a6485d109f263ad4b852b2214fc6dfdb7 | 03f494a851b87ea9c1a4c191d0e8f2bc400b92e1d28c6fe76a05bbb5667b4c09 |
| 2fbae70e7bec70d7c169a4b9ada4a1654bae8e0e | 16190588019 | 6ec43a9a27b8624f4da7a0b4501fa7869e40e235d68d99d7cee8e233ef2a689a | 3ff71dc74c9f1a38725d5ec712cdd730f7a4849ffe5b775bf205061b26aa73d7 |

Owner private four-ELF ZIP CRC passed. All four inputs hashed; USA matches recorded pin, other identities retained locally. Each native mode invoked with the identical input on each baseline/current tool: --calls-json, --entry-patterns-json, --mixed-pointer-entries-json, --mixed-entry-audit-json, --entry-relationships-json, --indirect-evidence-json, --indirect-target-audit-json. All 28 stdout byte comparisons matched. The baseline precedes CLI introduction; the previously accepted discovery implementation is retained. No input bytes, output records, addresses or strings published.

| Input | Legacy byte comparisons | Current --eh-frame-json state |
|---|---|---|
| USA | 7/7 | missing_section, eabi64_executable |
| Europe | 7/7 | missing_section, eabi64_executable |
| EU beta | 7/7 | missing_section, eabi64_executable |
| Japan | 7/7 | missing_section, eabi64_executable |

All four new reports had null frame and empty mappings. Exact current Python synthetic CLI test executed locally with -W error against the current executable and passed. No complete local suite or real Zword execution claimed.

## Scope and residuals

Accept the bounded native 32-bit CIE/FDE range reader, linked mapping adapter, separate section hints, EABI64 width qualification, explicit absence and failure states and optional version-1 CLI. No changes to discovery defaults or legacy report kinds; verified seven-mode parity for these inputs only. Relocation source review completed for scoped decisions; no actual relocation application, dynamic relocation evaluation, ET_REL unwind resolution, 64-bit native pointer parser, general CFI interpreter or function identity/ownership assertion. Real compiler-generated relocation fixtures and executable Zword differential remain pending M7 research, not completed acceptance evidence. Windows remains deferred by owner. No additional SDBZ unwind-derived function discoveries; no speculative raw scanning. The next phase is M4 decoder and operand comparison.
