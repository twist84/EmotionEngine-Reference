# Integrated COP2/VU reference acceptance (F2.17)

Scoped implementation acceptance at c2d5a059527b9fbb52e20bb547503602f7c6ec57, [combined CI 47689768941](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47689768941). Linux job 146209329639 and Windows job 146209329917 both passed 64/64 CTest, generated inventories, pinned comparisons, installed/relocated and embedded consumers. No new hardware or local build measurements.

## Coverage and evidence classes

| Layer | Verified scope | Not implied |
|---|---|---|
| Primary fixed patterns | 95 upper, 69 lower, 120 macro, 4 transfers; 288 total | Every reserved encoding traps, or all contexts legal |
| Representative micro execution | 328 cases across both units, 311 accepted, 17 expected VU0 refusals; all 164 leaves represented | Every input, pair combination or physical timing correct |
| Numeric candidates | Integer-only mathematical and separately source-observed algorithms, exact word comparisons | A chosen hidden ACC representation or general silicon precision |
| Historical FDIV | 1284 lane words in 27 reconstructed sequences, 321 vectors | Measured hardware cycle counts or flag precedence |
| Historical EFU | Same 208 words compared by standalone and integrated source-observed candidates, math 141/208 | Full EFU nanocode equivalence |
| Historical FMAC | 8 arithmetic words, source-observed 8/8, math 7/8; four unchanged inputs separately | Integrated source-observed full FMAC semantics |
| Historical CLIP | 28/28 already-counted words, encoded pair replay | All flag conflicts |
| Synthetic differentials | 60928 word comparisons, 15147 unequal, 1138 unequal selected flags | Hardware error rates |
| COP2 macro | Fixed/operand constraints, explicit register transfer context and bounded successor hazards | Autonomous macro arithmetic execution or EE/VU scheduler |
| Package | Existing version-1 interfaces, external consumer and relocation/embedding tested | Mandatory integration into production projects |

Historical corpus pin: unknownbrackets/ps2autotests 97469ffbed8631277b94e28d01dabd702aa97ef3. Exact blob identities remain in the verification scripts. The independent offline corpus 1272/1273 already contains 445 VU integer/R/CLIP observations (including the 28 CLIP words); do not add repeated replays or platform runs as new evidence. Source pins and manual review details remain in [sources](../sources.md), [primary audit](primary-manual-audit.md) and the [discrepancy ledger](../discrepancies.md).

## Remaining evidence dispositions

| Residual | Disposition |
|---|---|
| Arbitrary FMAC/FDIV/EFU rounding, signed zero, hidden ACC and overflow latch | Separate candidates and minimal probes in [numerical audit](vu-numerical-audit.md) |
| Current/sticky/product flag collisions and physical visibility | Transactional same-pair FMAC/FSSET rejection, explicit provisional FDIV/FSSET order and probes in [flag audit](vu-flag-audit.md) |
| Reserved encodings, VI high-bit aliases and unit/context restrictions | [Encoding audit](vu-encoding-audit.md); distinguish decoding, specified constraints and execution |
| VI load/younger-write, physical CCR/ACC, asynchronous aperture, LSU forwarding | Explicit bounded state or conservative rejection; probe coincident writes and masked stores, stopped/running aperture, VI0 decrement and exact retirement |
| M release, D/T priority, restart/reset, wrapping branches/E, stop/drain | [Control audit](vu-control-audit.md) with unit-specific contexts and hardware probes |
| Global GIF/VIF/DMAC arbitration, live PATH1 streaming and FLUSH | F3 device-boundary reference; no autonomous full scheduler |
| Complete macro arithmetic pipeline and launch execution | Out of standalone bounded execution scope; arithmetic primitives, constraints and transfer APIs available separately |

Reference defect fixed during integration: base MAX formerly selected the broadcast-x path; the encoded MAX/MAXx distinct-lane regression now passes. No external implementation modified.

F2.01–F2.17 are accepted within their documented scope. This is not a physical accuracy percentage, full emulator, mandatory production dependency or closure of any unresolved hardware discrepancy. F1, F3 and F4 remaining original deliverables are separate.
