# R4 primary hardware interface — scoped acceptance (2026-12-07)

Implementation baseline [77cf29b](https://github.com/twist84/EmotionEngine-Reference/commit/77cf29b07499c73c935956bcb03558efd5a6e026). [Integrated library CI 47814338148](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47814338148) completed successfully on Linux (146612533745) and Windows (146612534088), including full CTest, generated inventories, historical comparisons, CLI interchange, synthetic discovery regression and installed/relocated and embedded package consumers.

| Stage | Scoped delivery | Status |
| --- | --- | --- |
| R4.1 | INTC/timer documented fields and explicit events | Accepted |
| R4.2 | DMAC registers, chain and transfer constraints | Accepted |
| R4.3 | VIF register, command, alignment and launch boundaries | Accepted |
| R4.4 | GIF register, packet and packed data; GS transfer and privileged event observations | Accepted |
| R4.5 | IPU registers, commands, restart, FIFO and conversion; SIF EE DMA and SBUS interface | Accepted |
| R4.6 | Native inventory, opt-in JSON, package and exact-source validation | Accepted |

See [primary hardware audit](../hardware/r4-primary-audit.md) for source pages, individual test counts and intermediate CI results. Final R4.5 library CI 47813550313 and integrated R4.6 library CI 47814338148 both passed on both platforms.

## Exact-source local validation

Tracked-source artifact [16057581617](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47814338148/artifacts/16057581617) downloaded and inner ZIP comment verified against the full implementation SHA. Direct Git access was rechecked and failed DNS resolution, so the exact archive was used. GCC 14.2.0/Ninja Release built ee-hw and the five primary hardware constraint test targets. All six focused CTest cases passed (1.04 seconds): reference_primary_device_constraints, reference_primary_sif_constraints, reference_primary_ipu_constraints, reference_primary_gif_constraints, reference_primary_gs_constraints, hw_cli_device_interchange. Full local CTest was not rerun; the full CI suite passed both platforms.

Actual native CLI output contains 137 register rows (2 INTC, 14 timer, 9 global DMAC, 44 channel DMAC, 42 VIF, 10 GIF, 5 GS transfer, 4 GS privileged, 6 IPU, 1 SIF). Distinct EE MMIO, GS A+D and GS privileged-index spaces; no duplicate coordinate pairs in the CLI fixture. Inventory JSON SHA-256 a7d4c64fec3a589d6e01d4552f46fc04c761d152b36eff6a54ca344c321f3f32. Unknown masks and context are null, not zero. Existing version-1 modes preserved.

## Private SDBZ regression disposition

Rebuilt ee-elf from the same exact archive using GCC 14.2.0/Ninja Release. Binary SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 exactly matches the locally validated R1 and R3 binaries. No fresh retail ELF invocation was made; identical executable and unchanged inspection paths justify deferring repeat private parity. See [R1 acceptance](r1-scalar-acceptance.md) for the previously executed four-ELF regression and metadata exclusions. No proprietary bytes or private reports uploaded.

## Evidence boundary

R4 accepts the scoped primary constraints and their independent reference projections, not full hardware register coverage, execution legality or physical state machines. R4.1–R4.4 EE-HW and GS-HW findings retain their documented transcription provenance; R4.5 used explicitly rendered EE-HW pages. Retrospective full diagram verification is not claimed. Preserve the timer OVFF acknowledgement ambiguity, VIF selector/width conflicts, GIF zero-loop PRE discrepancy, GS FINISH and second-SIGNAL uncertainty, IPU reserved/reset/codec questions, and incomplete primary SIF mailbox/SDMA evidence. Existing source-observed execution candidates and outstanding physical probes remain separate. No physical console execution or new hardware measurements.

Next: R2 residual VU/COP2 review, followed by R5. Original F2.01–F2.17 and all other accepted scopes remain accepted. No production repository change.
