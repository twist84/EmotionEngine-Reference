# R2 primary VU/COP2 — scoped acceptance (2026-12-07)

Implementation baseline [2ca8282](https://github.com/twist84/EmotionEngine-Reference/commit/2ca82824743b979df6a2eb3aefb7edd016150238), fixture correction [d61a1b9](https://github.com/twist84/EmotionEngine-Reference/commit/d61a1b963d8fbe5dbe51c741393c4d6fe86a5869). [Integrated CI 47819118779](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47819118779) completed successfully on Linux (146628754625) and Windows (146628754129), both 75/75 CTest, generated inventories, historical comparisons and installed/relocated and embedded package consumers. The initial integration CI 47818803894 also passed both platforms.

| Batch | Scope | Status |
| --- | --- | --- |
| R2.1 | CCR fields and observed-event lifecycle | Accepted (47815842920) |
| R2.2 | EE apertures, placement and launch/address contexts | Accepted (47816594199, both passed) |
| R2.3 | Dependency/publication and flag observations | Accepted (47817324766, both passed) |
| R2.4 | Finite inventory, actual CLI and package validation | Accepted (47819118779, both passed) |

See [primary audit](../isa/r2-primary-audit.md) for rendered EE-VU v6.0 page evidence and exhaustive finite synthetic query counts. New inventory: 32 CCR slots (27 documented, five reserved), four windows, 60 lifecycle contexts, six publications, nine flag effects, 81 collision pairs, eight whole-register write combinations. Native inventory and separate version-1 JSON use the same primary queries; no changes to the original F2 execution or 288 fixed patterns. Arbitrary launch values, pair placement and operand dependencies remain native contextual queries, not inferred by the inventory.

## Exact-source local validation

Tracked-source CI artifact 16060110358, inner git archive comment verified as the full correction commit d61a1b963d8fbe5dbe51c741393c4d6fe86a5869. GCC 14.2.0/Ninja Release, warnings-as-errors. Initial Release build at 2ca8282 exposed two maybe-uninitialized diagnostics in R2.1 fixture optional comparisons; corrected by separate presence/value checks without altering expected results or warning flags.

Corrected focused CTest 8/8: primary VU control, placement, dependencies, primary VU inventory interchange, EE encoding audit interchange, disasm CLI EE, VU and overflow refusal. Actual primary inventory JSON (including terminating newline) SHA-256 ea23b574de982b98374656a39e79c695a9903b69ce6d308ecae79a43fed17b2a. Package consumer checks verified in CI, not separately run locally.

## Private SDBZ regression disposition

Rebuilt ee-elf from the exact corrected archive. SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 exactly matches accepted R1, R3 and R4 binaries. No fresh private retail ELF invocation; previous [R1 regression](r1-scalar-acceptance.md) remains applicable. No proprietary bytes or private reports uploaded.

## Evidence boundary

R2 accepts scoped primary context observations, not physical bus access, complete legal pair/scheduler policies or arbitrary numerical correctness. Raw VPU-STAT does not identify a unique state; observed stop/completion inputs are explicit. Active EE apertures, concurrent launch ordering, out-of-range physical TPC and indirect link representation remain unresolved. Ordinary dependencies and nominal publication do not resolve special registers, micro WAW, asynchronous retirement, FDIV/FSSET priority or FMAC/FSSET collision. See [control](../isa/vu-control-audit.md), [flags](../isa/vu-flag-audit.md) and [numerical audit](../isa/vu-numerical-audit.md). No new physical console execution. R5 historical evidence remains the final residual research milestone.
