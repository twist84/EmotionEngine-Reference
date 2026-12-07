# R4 — Primary hardware interface audit

Separate primary documented fields from existing source-observed policies and physical timing. The accepted F3 bounded models remain intact.

| Batch | Scope | State |
| --- | --- | --- |
| R4.1 | INTC, timer registers and caller event boundaries | Initial implementation |
| R4.2 | DMAC global and channel registers, chain/tag restrictions | Pending |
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

Native tests enumerate all 32 source indices, all 32768 documented INTC write patterns for each of two registers, four timer register selections across valid and invalid indices, all 4096 mode patterns and 16384 mode/flag combinations. CI pending. Existing source-observed helpers unchanged.
