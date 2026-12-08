# Phase J — Integrated scoped acceptance (J8/J9)

Accepted 2026-12-08 within the delivered reference scope. Native baseline [28b856f](https://github.com/twist84/EmotionEngine-Reference/commit/28b856f77251b4a6935f7f55d64701cc99bb8d13); final integrated and compiler baseline [946382a](https://github.com/twist84/EmotionEngine-Reference/commit/946382a0b24b4dc2f81b328d5c2f71311a96d212); reviewed documentation checkpoint [5514e76](https://github.com/twist84/EmotionEngine-Reference/commit/5514e7631fda77f3a66e1b2987300c2e12b27933). Earlier [Phase I acceptance](phase-i-acceptance.md) and [residual ledger](../analysis/phase-i-residual-ledger.md) remain controlling within their respective scopes.

## Stage boundaries

| Stage | Accepted deliverable | Explicit limitation |
| --- | --- | --- |
| J1 | [Source inventory](../analysis/phase-j-source-audit.md): 11/11 Markdown/JSON repository-revision pairs agree; source schema 1. Ten projects have bounded executable observations; ARMSX2 is source-inspected only. | hpsx64 exact identity unresolved; lineage and rights not assumed from repository metadata. |
| J2 | [Discovery](../analysis/phase-j-discovery.md): eight Bozo fixtures, seven signature pairs/four name controls, five web analyzer controls; native start scoring, fixed-stride shape and captured-window/generation checks. | Candidate truth is supplied; no full CFG guard proof, complete reachability, identity from signatures alone or actual overlay residency. |
| J3 | [Scheduling](../analysis/phase-j-vu-scheduling.md): straight-line/modulo/finite checks, 8772 occupancy cases; 12 actual compiled fragments evaluated for 132 components; 20 bounded loop listing evaluations. | Listing evaluator is an independent value-flow model, not VU hardware. Same-pair WAITQ/MULQ timing unresolved; prior WAITP observed. 12 strict read-window matches, eight extra reads, no extra stores. |
| J4 | [Peer models](../analysis/phase-j-emulator-arm64.md): MAME 2377 isolated observations, Chonky 52/52 timer controls, orbum 324/324 source-policy controls with 180 differences from separate comparison policy. | Actual isolated code, not whole emulator or physical validation; orbum adapter is not upstream accessor/dispatch. Further COP0/VU/device domains remain open. |
| J5 | [Existing host evidence](../analysis/phase-j-emulator-arm64.md): 9765 arithmetic pairs and 14350 bounded memory controls under QEMU user mode. | Original AArch64 experiments, not ARMSX2 execution or an independent architectural vote; further host research deferred. |
| J6 | [Replay](../analysis/phase-j-replay.md): native trace consistency contract, 16 capture-parser controls (five observation-only), seven initial actual replay verdicts, 16 extended actual sample executions across 14 grouped controls. | Explicit logged effects, return normalization, memory policy and caller completeness are separate; no real external implementation or complete runtime replay claim. |
| J7 | [Assembly and format](../analysis/phase-j-assembler.md): 24 matched tool/pair outputs, ten malformed observations (seven rejected, three accepted), 18 SRX conversions, four malformed SRX controls, 21 unit-policy observations and 14 native primary checks. | Encoded bytes are not execution legality; no generalized linker or runtime loader proof. Preserve malformed acceptance and panics. |
| J8 | Final integrated Linux, sanitizer and compiler gate verified; current artifacts independently checked below. | Windows intentionally deferred; no new physical or private-input execution. |
| J9 | Evidence categories, discrepancies, compatibility, source identities and handover reviewed. | Scoped acceptance, not universal correctness. |

Earlier raw artifact verification is recorded in the individual domain audits, including source/blob and fixture identities, reported executable digests (not independently rehashed when binaries were absent), failed attempts and corrected retries. This final review rechecks the latest integrated, sanitizer and VCL archives rather than claiming to rerun every historical experiment. Keep primary specification, historical recorded results, source inspection, actual isolated execution, independent model and synthetic expected-result evidence distinct.

## Integrated evidence

| Gate | Exact revision | Result |
| --- | --- | --- |
| [Linux 48040847285](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040847285), job 147389452978 | 946382a | 141/141 CTest; 816/816 historical rows; generated/reference checks, CLI interchange, synthetic discovery/discrepancy checks; installed/relocated and embedded consumers passed |
| [ASan/UBSan 48040567435](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040567435), job 147388479473 | 28b856f | 141/141 CTest; both instrumented consumers passed |
| [VCL 48040847070](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040847070), job 147389451852 | 946382a | exact-source builds and bounded listing checks passed |
| [Native Linux 48040567515](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040567515), job 147388479717 | 28b856f | passed |
| [Reference data 48027877383](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48027877383) | aecd0a2 | historical Phase J structural gate passed |

Latest four job statuses and detailed steps checked directly; integrated and sanitizer logs confirm test counts. Downloaded all three latest archives, independently verified ZIP CRC and published SHA-256:

| Artifact ID | ZIP SHA-256 |
| --- | --- |
| 16159155588 (historical integer) | 6114661cf22c8a300b422284ffb95fbf1b731b1bd46093b63a1193ecefc2b282 |
| 16157513147 (sanitizers) | 6f73d835fe23a973311e431f2418c9dcf698eb7065e91b0c4d58499d3d73302d |
| 16158553487 (VCL) | be942529e4c54f06bd2f03b81c4c9871cd74055e431944ec4f734820be035280 |

Historical JSON SHA-256 9e94271ca18ac5eacc3a6190dc9ef6662c2b69a57bbe05e6b9ffd34bf6f4454b; exact reference revision and ps2autotests pin 97469ffbed8631277b94e28d01dabd702aa97ef3 verified. Four partitions have 70, 714, 10 and 22 coordinates respectively, zero recorded differences, three known streams and a missing physical stream (not another match). Sanitizer archive identifies 28b856f, Clang 21.1.8, 103/103 compile commands with address/undefined instrumentation, fatal findings and frame pointers; manifest 141 tests; no sanitizer diagnostics observed in archived logs. VCL archive: rehashed five listings and loop source, recalculated all 5120 memory lane values and exact 140 store addresses, checked every read sequence and 12/8 strict-window split. These are checks of downloaded evidence, not newly executed native CTest or physical VU.

## Compatibility and legacy parity

Package 0.1.0 (CMake and version.hpp), C++ interface 1, JSON interchange 1 and source schema 1. Complete non-truncated recursive tree comparison with Phase I de31088 shows all original 141 include blobs and seven CLI source blobs unchanged, seven added standalone headers, CMake test registrations and additive source inventory; no old include/src deletion or modification. New APIs are documented in [library](../library.md#phase-j-bounded-analysis-helpers), no new CLI/schema contracts. Current native tree and final integrated revision share all native/build/data/CLI paths; only documentation differs from 946382a. Since sanitizer baseline 28b856f only docs and the external VCL loop adapter changed. Existing shared inspection implementation has not changed; previous legacy ee-elf binary SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 remains the last measured local parity result, not a new binary measurement. Fresh retail parity not justified for these additive changes. Windows matrix entry remains commented, cache/build/test steps retained; last Windows pass belongs to Phase I. Local Git DNS unavailable; no local source build claimed.

## Residual disposition and follow-up

Retain the [discrepancy ledger](../discrepancies.md) and Phase I residuals, including the EE-019 withdrawal. Next MIPS/PS2 priorities: exact hpsx64 archive identity if accessible; synthetic control-flow guard and alias witnesses; VU guest-side Q/P and integer/branch dependency evidence, bounded compiler loop extensions; additional EE COP0/DMA/VIF/GIF device observations and Sony relocation/loader boundary fixtures. Prefer discriminating public evidence and original fixtures over broad peer votes. Do not require physical hardware, proprietary tools or private executables to preserve this acceptance. Host-specific optimization and ARM64 backend work are deferred; no production dependency, licence decision, third-party code import or external submission.

J1–J9 accepted within the stated delivered scopes. No claim of full architectural legality, hardware timing, complete guest runtime coverage or exhaustive safety.
