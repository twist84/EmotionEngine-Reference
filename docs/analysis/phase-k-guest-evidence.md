# Phase K — Guest architectural evidence

Owner authorised continuation 2026-12-08 after [Phase J acceptance](../validation/phase-j-acceptance.md). No host-specific optimization or required physical console.

## K1 — hpsx64 source identity

The official [v0500 directory](https://sourceforge.net/projects/hpsx64/files/Source/v0500/) is dated 2026-09-19. The [archive download page](https://sourceforge.net/projects/hpsx64/files/Source/v0500/hpsx64v0500.tar.xz/download) publishes SHA-256 `580553c0d28cf27c49f5bfbbce43a365d536009455fea244e3e0d2bedb56c8cd` for hpsx64v0500.tar.xz. The [project metadata](https://sourceforge.net/projects/hpsx64/) lists GPLv3. This is a published digest, not independently verified bytes or a reuse grant. Local DNS cannot resolve GitHub or SourceForge. Optional CI retrieves the exact archive, checks digest, inventories source file paths and hashes without extraction or execution, and uploads only metadata. Remote archive identity verified below; no architectural observations from this release yet. Historical mirror is not an independent vote.

## K2.1 — Bounded guard-path observation

Original C++23 helper `guard_paths.hpp` distinguishes a supplied guard-success edge from other edges, including parallel edges to the same target, and tracks whether its predicate remains established for the caller-specified index. Edge preservation must include all effects, including executed delay slots. Unknown writes clear preservation; open successors inhibit positive acceptance. Every reachable visit to the consumer is considered, including loop revisits. Directed controls include branch bypass, delay-slot clobber, later clobber, parallel edges, revisit, reachable/unreachable open boundaries, invalid coordinates and limits. Separate six-state transitive closure oracle compares 3072 graph/consumer combinations. Linux and sanitizer pending.

This is an abstract supplied-graph check, not inference of decoded SLTIU, BEQ/BNE, branch-likely annulment, index bounds or complete guest CFG. No automatic transfer enumeration or ownership promotion. Next connect exact decoded guard/branch coordinates and delay-slot effects to a conservative original fixture; retain explicit unknowns rather than infer a guard from nearby comparisons.

## K2.2 — Lexical R5900 guard projection

Primary selector audit EE-ISA v6.0 printed p.108 (SLTIU), pp.31/45 (BEQL/BNEL); see [primary audit](../isa/primary-manual-audit.md) and [R5900 notes](../isa/r5900.md). Preserve SLTIU RT/RD manual discrepancy; encoded destination is RT. Original three-word helper identifies a positive signed-immediate SLTIU followed by a zero-test of its result, with distinct nonzero source and destination registers. BEQ/BEQL success is not taken; BNE/BNEL success is taken. Delay classification preserves annulment separately, known NOP or ADDIU/ORI write destination, and unknown effects. Nonwrapping 32-bit PC coordinates only, distinct outcomes retained even if both target the same PC. The bound applies to the unsigned low-64 comparison when the flag actually reaches the branch; no full 128-bit predicate or architectural legality inference. 96 positive operand/branch/delay combinations and directed malformed/boundary controls. No automatic graph adapter or inferred discovery count. Integrated/sanitizer gates pending.

## K1 — Verified archive inventory

[48044052072](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48044052072), job 147400489492 at 45f2c8c, passed actual download, SHA-256 check and nonextracting inventory. Archive 9072324 bytes, 571 members, 83256922 declared member bytes, 320 distinct source-file identities (63 hps2x64, 52 hps1x64, 205 common). Downloaded inventory artifact 16160845865, ZIP SHA-256 `99a7504e4b9409b1ef313457d699d79936a84de6e3871092ae8fcef7ec166fc1`; CRC and published digest independently verified; inventory JSON SHA-256 `eb04a85702bf2748288afb3942d513aadaea92cf060638d4b78f35b418332d1f`; all 320 names unique and SHA-256/size fields structurally validated. Archive bytes were verified in CI, not downloaded locally; no independent rehash of individual source bytes outside CI. Identity resolved; no technical claims from source contents yet.

| Path relative to hpsx64/hps2x64/src | SHA-256 from verified archive inventory |
| --- | --- |
| r5900/src/R5900.cpp | e2b37e767762726402f8de495c3e57172bb56c5b1e697b09fd8b7ebe4ae75fb8 |
| r5900/src/execute/R5900_Execute.cpp | 39a2f5e3d356de5393387514283d8fb94f5752da901fd2341cc2865de8492861 |
| r5900/src/lookup/R5900_Lookup.cpp | 64e9012f00e792414640913a9a63bc5d995228e04a771f8404d0ad6d96f8d9e8 |
| r5900/src/cache/R5900_DCache.h | 4a19486c670845c70b62a744a0cabf301b6affebeab1cfcbcfb85454f54ddd9d |
| r5900/src/cache/R5900_ICache.h | 8ffd8ec132c9aabbe7010488925990fa6397c9701042618c2ee0c826e3862337 |
| vu/src/execute/VU_Execute.cpp | af06f023ffbebf91a28ace64034cdc21c590cc58ee5a1c77394d9ec94edb6305 |
| dma/src/PS2_Dma.cpp | 2479679af3f74b92fc79412242c174a9304b10e52bb876e6aaeddac29312558d |
| timer/src/PS2_Timer.cpp | 99378578096a791ac6bcbd290d91b4f6f18f965b3f5cc91756a3fa1a6af5a1e7 |

## K2.1/K2.2 executable acceptance

[45f2c8c](https://github.com/twist84/EmotionEngine-Reference/commit/45f2c8c9c2bd88f7d062aed981f4710be220fd81) integrated [48044052015](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48044052015) and sanitizer [48044052098](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48044052098) passed 142/142; integrated 816/816 historical. [6b493a6](https://github.com/twist84/EmotionEngine-Reference/commit/6b493a608be1561accd09dcf7d6c639527e6cbcb) integrated [48044375845](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48044375845) and sanitizer [48044375805](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48044375805) passed 143/143 and both consumers; integrated 816/816. Actual job logs inspected; both new tests passed, no local source build claimed. Windows remains deferred.

## K2.3 — Linked first-arrival guard evidence

Add original linked query reusing unique executable mapping and the direct candidate graph. Compare/branch/delay and consumer words are exact; consumer is a first-arrival cut, not assumed transfer execution. The lexical compare must be the unique incoming modeled flag definition. NOP/ADDIU/ORI/SLTIU effects and direct J, BEQ/BNE (ordinary/likely) form a narrow supported subset. Unknown effects, unresolved exits, calls and out-of-range coordinates remain open; known index writes invalidate the predicate, and likely annulment differs by edge. No proof of arbitrary memory effects, complete runtime graph, exception semantics, function ownership or automatic bound application. Synthetic ELF controls cover successful guard, direct branch/consumer entries, alternate and parallel edges, clobber and annulment, later write, unknown effect, indirect boundary, non-X overlapping mapping, node and work limits. Integrated/sanitizer pending.

## K2.3 executable acceptance and retained source inventory

[d9caeb9](https://github.com/twist84/EmotionEngine-Reference/commit/d9caeb93e91421224c8f7ef15fa2f1afe132e3b3) integrated [48045075676](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48045075676) and sanitizer [48045075866](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48045075866) passed 144/144 CTest, both consumers; integrated 816/816 historical. Linked guard test passed in both job logs. Existing narrow first-arrival and effect assumptions remain; no automatic bound applied or universal CFG proof.

[PS2 source inventory](hpsx64-v0500-ps2-inventory.tsv) permanently retains all 63 hps2x64 source identities relative to the archive directory hpsx64/hps2x64, totaling 7509995 source bytes. Canonical TSV SHA-256 `da2b2c6f73c2a2732ba92a128033c6e9477eba19c645f443d79281188cb98332`, Git blob `ce91eda419541d9fbc4184857e0c59287bc7b91f`; independently generated from downloaded artifact and exact blob identity matched on upload. Only metadata, no upstream source code. Technical source review remains separate.

## K2.4 — Byte-level EE memory alias observation

Reuse the previously audited [COP0 translation projection](../isa/cop0.md#independent-specification-checks); no new primary semantics or changes to its implementation. Original helper compares explicit 1–16 byte ranges in a single caller-supplied translation snapshot, projects every byte independently, and retains raw translation/cache/fault observations. RAM is restricted to a caller-confirmed extent at physical zero (at most 32 MiB), scratchpad is a separate storage identity, and MMIO/unconfirmed physical addresses are unresolved. No wrap, unknown address inference, alignment legality, cache coherence or reordering/fusion proof. A mapped lookup requires a caller-complete table. Partial faults keep known coordinates but cannot produce a definitive alias mask. Original tests: direct cached/uncached synonyms, distinct mapped VAs, noncontiguous cross-page physical mapping, separate scratchpad, partial dirty fault, incomplete table, MMIO, unknown address and malformed width/wrap. Independent byte-set oracle compares 65536 direct-segment access combinations. Integrated and sanitizer CI pending.

## K2.5 — Explicit image lifecycle and capture binding

Compose the existing exact-window feedback helper with an independently supplied, complete lifecycle starting empty. An explicit unload is required before a newer generation of the same image key loads; unknown or invalid transitions refuse the report. Active ranges are caller observations, not inferred from linked metadata. Capture evidence must fit the declared active range, and any other active range intersecting any captured byte blocks positive attribution even if its overlap does not include the PC. Exact mapped bytes still must match independently; BSS-only, ambiguous mapping and byte mismatches retain the existing feedback status. Directed original fixtures cover capture before/after residency, identical PC with changed surrounding bytes, stale generation, overlapping and touching ranges, unload recovery, unknown identity, malformed windows, BSS and malformed lifecycle/limit controls. No loader or runtime trace authentication claim; no production changes. Integrated and sanitizer pending.
