# Phase F consolidated completeness and evidence audit

Implementation baseline [c1e33b3](https://github.com/twist84/EmotionEngine-Reference/commit/c1e33b3a6f70d79ebffcc281d484920147829cf2); historical evidence automation [d851bcb](https://github.com/twist84/EmotionEngine-Reference/commit/d851bcbad9b1a6728c9e06070de8ba73ec2ccff4). This is a bounded architectural reference acceptance, not an emulator, complete primary-spec review or hardware correctness claim. No new physical or local execution.

**Scoped Phase F acceptance: 16/16 original deliverables complete.** Final evidence and ledger validation [47701222517](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47701222517) passed Linux at 802e6a0fc39356e15a6bf005db9f9c413c12a26c (job 146245497992). Both platforms passed 64/64 CTest and both consumer modes at the integrated implementation baseline.

## Original deliverables

| Phase | Scope and acceptance evidence | Status |
| --- | --- | --- |
| F1 (6 items) | [EE/COP0/COP1 audit](../isa/f1-reference-acceptance.md); 267 scalar selector leaves, 60 primary patterns, specialized transfer context; selected control/state and numerical projections; integrated CI 47700582800 Linux/Windows | 6/6 |
| F2 (2 items; 17 substeps) | [COP2/VU audit](../isa/vu-reference-acceptance.md); 288 fixed-pattern rows, all 164 micro leaves represented; bounded pair execution, register/control/flag/pipeline state; CI 47689768941/47691357168 both platforms | 2/2 |
| F3 (4 items) | [Formats/device audit](../hardware/f3-reference-acceptance.md); ERX, relocation, GS, VIF, DMA, GIF, IPU, SIF candidates and explicit boundaries; integrated CI 47696336762 both platforms | 4/4 |
| F4 (4 items) | Corpus index and source scope review, exact offline checker, native historical subsets, final residual audit and restored discrepancy ledger | 4/4; structural CI 47701222517 passed |

The 551 selector inventory, version 0.1.0/interface 1/interchange 1, generated metadata and standalone package remain independently usable. F1 scalar bit coverage mixes primary diagrams, operand metadata and peer support; never equate structural bit accounting with primary proof. The 288 VU patterns include four specialized transfers already present in the broad scalar inventory; do not add pattern counts to selector totals.

## Verified comparisons

| Evidence | Scope | Result and limit |
| --- | --- | --- |
| Integrated library CI [47700582800](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47700582800) | Linux 146243480587, Windows 146243480701 | Both successful; both 64/64 CTest, installed/relocated and embedded consumers; no console execution |
| Reference CI [47700978736](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47700978736) | Linux 146244748929 | 78 transcript identities, 234 indexed Git object references, 34 source-only + 13 historical-subset + 31 deferred |
| Independent offline checker | 1273 selected historical result values, 10 distinct transcript IDs | 1272 matches; exact EE-029 RSQRT difference 3e4ccccc vs 3e4ccccd retained |
| Native EFU | Same 208 words in direct and integrated replay | Mathematical 141/208, observed 208/208; no double count |
| Native FDIV | 27 reconstructed sequences / 321 vectors | 1284/1284 lane words; not measured cycle timing |
| Native TriAce FMAC | Eight arithmetic words, four unchanged inputs | Mathematical 7/8, source-observed 8/8; input words 4/4 for both |
| Native CLIP | 28 words | 28/28, already included in the offline total |
| Historical MMI | 320 tuples in separate production corpus | 320/320 independent arithmetic comparison, not an execution replay |
| Synthetic VU differential | 60928 word comparisons | 15147 unequal words and 1138 selected flag differences; these are candidate differences, not hardware errors |

Counts are deliberately not aggregated into an accuracy percentage. Git object verification validates identity, not upstream hardware setup. Current audit corrects the previous stale per-transcript disposition counts and restores EE-001–029 from the last intact ledger at 02dcb68, preserving all later notes; truncation occurred at 304fc65. Structural CI now checks stable issue definitions.

## Residual dispositions

| Area | Disposition / next evidence |
| --- | --- |
| EE/COP0 | Remaining independent primary diagrams, reserved encodings, full register side effects, physical TLB/cache and exception timing, breakpoint BED dispute, simultaneous counter/clock/write recognition: retain raw observations, explicit refusal or separate candidates; see F1 audit |
| COP1 | Raw mantissa rounding, zero and root discrepancy, hidden ACC state and current/sticky flags: retain exact known mismatches and independent candidates; probe raw operations and state sequences |
| COP2/VU | Arbitrary FMAC/FDIV/EFU, flag collisions, LSU/physical register forwarding, interlocks, macro arithmetic, launch/reset and D/T/M controls: use F2 numerical, flag, encoding and control audits; no automatic scheduler |
| Formats | Loader version/provider selection, general relocation and LO16 association, real malformed module fixtures: bounded observations only |
| GS/VIF/DMA/GIF | Physical address wrap/overlap, TTE/V3 and cycle candidates, FIFO/backpressure, interrupt resume and path arbitration: explicit candidates and external acceptance, not a device implementation |
| IPU/SIF | Complete MPEG decoding/accuracy/dither, physical FIFO, RPC lifetime and service/DMA execution: partial bounded primitives; no inferred service completion |
| External tools | IDA/Ghidra live verification, production integration and proposed upstream changes remain separate; no submissions or dependency changes |
| Deferred discovery | [Private SDBZ baseline](../analysis/sdbz-discovery-regression.md) is the next post-F task. Reproduce empty symbol/string table failure with synthetic ELF, then improve bounded discovery without redistributing retail inputs or treating archived entries as truth |

Evidence classes follow [policy](../evidence.md); pins and licensing limits follow [sources](../sources.md). Open issues and withdrawn interpretations stay in [discrepancy ledger](../discrepancies.md). No proprietary manual/game/BIOS or upstream transcript or executable bytes added. No repository-wide licence selected.

## Reproduction

Run the reference validation and standalone library workflows. The former authenticates the entire pinned corpus tree, re-evaluates selected exact historical words and validates stable discrepancy IDs. The latter compiles with warnings-as-errors, tests generated data, runs native CTest and historical probes, and verifies relocated and embedded package consumers. Linux is the immediate development gate; Windows failures are repaired when observed. Source pins and actual observed CI outcomes, not merely workflow existence, establish acceptance.
