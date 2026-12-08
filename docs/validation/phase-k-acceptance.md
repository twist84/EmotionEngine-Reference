# Phase K — Scoped guest architectural evidence acceptance

Accepted 2026-12-08 within the delivered scope. Baseline [Phase J acceptance](phase-j-acceptance.md) at [2c7984b](https://github.com/twist84/EmotionEngine-Reference/commit/2c7984b8a7cbeda9ba8a53d29e03242ba06ea77e); final native implementation [c0d0755](https://github.com/twist84/EmotionEngine-Reference/commit/c0d075574bfe88de40f169c289aa4de94d80ceac). The [domain audit](../analysis/phase-k-guest-evidence.md) retains exact revisions, controls, artifacts, unsuccessful attempts and evidence limits.

| Stage | Accepted evidence | Explicit limitation |
| --- | --- | --- |
| K1 | hpsx64 v0500 archive verified; 320 source identities, 63 PS2 identities permanently retained; six files and 3809 identifier coordinates screened; qualified INTC operator observations | Lexical/source-coordinate evidence only, not a complete semantic audit or executable hpsx64 comparison |
| K2 | Bounded graph and exact linked guard observations, 3072 graph oracle cases, 96 lexical guard combinations, 65536 alias controls and explicit image lifecycle/capture binding | Caller graph, address translation and lifecycle assumptions; no complete runtime CFG, physical residency or memory ordering proof |
| K3 | 2160 isolated PCSX2 VI conditional comparisons (168 current-only discriminators), JR/JALR checks, 105000 Q/P common-T model checks, 136 dynamic compiler branches and 20 in-contract loop evaluations | Actual isolated handlers and emitted listings, not hardware timing; 12 strict read-window matches and eight extra reads; 14 below-minimum matches and one bounded refusal outside contract |
| K4 | Ordered IRQ latch/eligibility, 2048 policy/gate controls, 45 VIF/GIF split points and explicit DMA chain completion witness | Explicit ordered observations, not physical arbitration, scheduling or interrupt delivery |
| K5 | 4096 Sony group site controls and directed placement/extent fixtures for four module types | Immutable source projection and supplied additive base; no actual loader execution, low relocation application or symbol resolution |
| K6 | Integrated Linux/sanitizer/consumer gates, final evidence archive checks and compatibility review | Windows deferred; no fresh local native or physical build/run |

## Final integrated evidence

- [Linux 48053429359](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48053429359), job 147432705815, passed 151/151 CTest, 816/816 historical scalar/MMI, installed and embedded consumers.
- [ASan/UBSan 48053429464](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48053429464), job 147432706537, passed 151/151 and both instrumented consumers.
- K5.1 intermediate gates passed 150/150. Earlier K1–K4 optional and native gates retain their recorded revisions; not rerun as a new physical experiment. The source-screen-only integrated gate 48052362772 passed at 431f14f.

Both final artifacts downloaded; ZIP CRC and published SHA-256 independently verified.

| Artifact | ID | SHA-256 |
| --- | --- | --- |
| Historical comparison | 16162899178 | f4d7cd08c84c9e12d36d105273739a6dc17d72d9103a9506ebb0b100e770fbb8 |
| Sanitizer evidence | 16164910879 | ef24659fdda4807efc991e6aa9764ec18b4756a7c516f13a1aaac2e7b0e0ba9e |

Historical JSON SHA-256 81a9e41b8ec7b09e7af39bca208d5f66898387694b8e9e00f9051da73c2d8e41; embedded reference revision matches final implementation and historical pin 97469ffbed8631277b94e28d01dabd702aa97ef3. Partition counts 70, 714, 10, 22, all zero recorded differences; three known streams and one missing matched physical stream. No new hardware run. Sanitizer archive exact revision, Clang 21.1.8, 113/113 compile commands carry address/undefined sanitizers, fatal findings, frame pointers and warnings-as-errors; manifest 151 tests; main and both consumer logs pass, no ASan/UBSan diagnostic patterns observed. These are independent archive/metadata checks, not local re-execution.

## Compatibility and scope

Complete non-truncated tree comparison with Phase J: all original 148 include blobs and seven CLI source blobs unchanged; nine additive headers and ten additional native test registrations. No existing native implementation modified. CMake package 0.1.0 and interface/interchange/source schema 1 retained. Windows matrix remains commented; platform-specific steps retained. No shared inspection changes require new private retail parity; last measured legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 remains historical. No new binary measurement claimed.

## Residual disposition

Preserve [Phase I residuals](../analysis/phase-i-residual-ledger.md), [Phase J acceptance](phase-j-acceptance.md) and [discrepancy ledger](../discrepancies.md), including EE-019 withdrawal. Future priorities, separately scoped by owner: deeper hpsx64 semantic/executable discriminators; further independent COP0/VU/device evidence at exact matched coordinates; bounded format/loader validation against actual public implementations; optional private retail analysis only when useful. No further host-specific optimization, licence selection, external submissions or production dependency implied. No universal correctness, exhaustive safety or physical timing claim.

K1–K6 accepted within their delivered boundaries.
