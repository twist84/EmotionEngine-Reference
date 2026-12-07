# Phase I7 — Scoped robustness acceptance

## Validated scope

- I7.1: complete registered reference CTest/tool builds under Clang ASan/UBSan, leak detection, fatal findings, and installed/relocated and embedded consumers. No sanitizer suppression. GCC ASan constexpr compilation limitations documented; original decoder restored and GCC normal Release remains the active gate.
- I7.2: 4096 deterministic mixed cases (fixed seed), EE selector/flow, VU0/VU1 sparse graphs, malformed VIF/GIF and ELF inputs.
- I7.3: 2000 VIF cycle/format combinations, 50 fragmentation schedules, 16 ordered GIF pairs across every prefix, DMA nested stack/address controls.
- I7.4–5: two optional coverage-guided Clang ASan/UBSan harnesses with original synthetic seeds; eight parser families, interval coverage and multi-oracle grouping. Exact archive identities, seeds, raw execution logs and failure artifacts retained in the recorded CI evidence; no peer or retail data.

See the [detailed robustness audit](../analysis/phase-i-robustness.md) for scopes, command flags, digests and limitations.

| Validation | Result |
| --- | --- |
| Restored decoder baseline Linux and sanitizer | 133/133 each, both consumers |
| Transport revision 68837d8 Linux 47935431909 | 134/134 and both consumers |
| Transport revision Clang sanitizer 47935432069 | 134/134 and both consumers |
| Parser fuzzing | 50000 local + 50000 initial CI + 50000 regression CI |
| Structured interval/oracle fuzzing | 100000 local + 100000 CI |
| CI generated corpus replay on local instrumented binaries | 274 parser and 513 analysis files, no findings |
| Final test-only revision 76c0bc7 integrated Linux 47936573664 | passed |

All 350000 bounded fuzz campaign executions completed without observed crashes, ASan/UBSan diagnostics or failed invariants. Counts are executions, not unique inputs; replay excluded from campaign total. Compiler-specific coverage counters are not coverage percentages. No exhaustive memory-safety, all-input termination, architecture correctness or physical hardware proof. Original synthetic seeds only, no mandatory fuzzer dependency, no changes to production repositories, no licence choice or external issue/PR. Windows was deferred during this validation campaign; routine Windows CI reinstated by owner direction on 2026-12-07. This report does not claim a historical Windows pass.

The 141 public/include files and seven CLI source files in the verified final source archive are byte-identical to accepted I6.12 baseline 56f066f. The previous restored-revision local build produced exact legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. No new private replay needed for this test-only scope. I7 accepted within this scope.

Next I8: distinguish actual physical capture, historical recorded evidence, specification, implementation evidence and synthetic/model observations. Reconcile only evidence with matching coordinates and provenance; retain explicit unresolved items, including rendered GS primary material and historical toolchain residuals. Do not infer physical behavior from emulator agreement.
