# R4 — Primary hardware interface audit

Separate primary documented fields from existing source-observed policies and physical timing. The accepted F3 bounded models remain intact.

| Batch | Scope | State |
| --- | --- | --- |
| R4.1 | INTC, timer registers and caller event boundaries | Accepted (47804964540) |
| R4.2 | DMAC global and channel registers, chain/tag restrictions | Register batch implemented |
| R4.3 | VIF register, command and transfer boundaries | Pending |
| R4.4 | GIF/GS path, packet and transfer constraints | Pending |
| R4.5 | IPU/SIF documented fields and explicit residuals | Pending |
| R4.6 | Inventory, native/CLI interchange, CI and private regression | Pending |

## R4.1 — INTC and timer fields

EE-HW v6.0 printed pp.28–31 and 34–39 (HTML transcription, source catalogue). No rendered diagram review claimed.

- INTC: 15 documented source bits; independent status W1C and mask toggle; an already latched event does not create a second latch. Caller supplies edges. Pending projection uses the documented fields only. Non-documented write bits are returned separately, not declared ignored by hardware.
- Timers: four 16-bit counters, 14 register instances (COUNT/MODE/COMP for each, HOLD only for timers 0/1), timer interrupt source 9–12. Mode field inventory, clock divisors, HBLANK selection exclusion, caller-supplied SBUS hold event and counter sample.
- Timer write: controls and flag observations separate. OVFF clearing prose is ambiguous; primary-only result withheld if its write bit is set; explicit same-flag candidate matches the existing peer write-mask observation.
- No reset-state, bus-width legality, prescaler phase, clock or gate event scheduling, interrupt delivery or physical timing claims.

Native tests enumerate all 32 source indices, all 32768 documented INTC write patterns for each of two registers, four timer register selections across valid and invalid indices, all 4096 mode patterns and 16384 mode/flag combinations. [Library CI 47804964540](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47804964540) passed Linux and Windows; [reference CI 47804964557](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47804964557) passed. Existing source-observed helpers unchanged.

## R4.2 — DMAC register fields

Initial DMAC register batch: EE-HW v6.0 HTML transcription pp.63–80 reviewed, not rendered diagrams. Nine global and 44 channel register instances, documented masks/access directions, D_CTRL selectors/release cycles, D_STAT documented status clear/mask toggle with stall/MFIFO/bus-error causes, D_PCR CPCOND0 and channel-enable predicate, MFIFO power-of-two size and alignment, CHCR mode/stack and normal/interleave nonzero-QWC observations. Primary projection separate from source-observed helpers; no DMA execution/arbitration/exception delivery. Tests cover 1,048,576 CPCOND0 pairs, 2048 control words, 176 channel predicate cases, 77 channel register queries, 640 start-field combinations, 28 ring sizes and directed status/invalid cases. R4.1 reference CI 47804964557 and library 47804964540 passed both platforms. [Library CI 47805890938](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47805890938): Linux: Passed; Windows: Passed at the 2026-12-07 review. Next source/destination chain restrictions, suspend/restart, and event boundary audit. No local or hardware execution claimed.
