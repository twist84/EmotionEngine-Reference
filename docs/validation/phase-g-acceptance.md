# Phase G — Integrated acceptance

Accepted within the scoped reference research programme on 2026-12-07. No claim of complete architecture, emulator, hardware timing, retail game coverage or exhaustive review of every external repository.

## Validated revisions and scope

- Implementation baseline [2c2d9ff](https://github.com/twist84/EmotionEngine-Reference/commit/2c2d9ffd9476ff6d8affaec2b7be526ef1286df1); final consumer coverage [75c73f2](https://github.com/twist84/EmotionEngine-Reference/commit/75c73f2a4d9776bcd1499adb3450615ad666a908).
- Original Phases A–F, discovery stages 0–7 and R1–R5 retain their previously accepted scopes.
- All 17 G1 repository/revision pairs reconcile between the Markdown source index and version-1 JSON inventory. Each has a scoped domain review; additional supporting pins are recorded in the relevant audit. This is not an exhaustive per-file or rights audit. Reference-only source treatment, no third-party implementation or proprietary game bytes imported.
- Package 0.1.0, interface/interchange/source schema 1 unchanged. No mandatory external runtime dependency, licence selection, upstream submission or production repository change.

## Stage disposition

| Stage | Accepted scope | Controlling evidence |
| --- | --- | --- |
| G1 | Source identities and scoped review map | [Source index](../analysis/phase-g-source-audit.md) |
| G2 | COP1, GIF and DMA source comparisons, additive primary PRE and pending-cause queries | [Emulator audit](../analysis/phase-g-emulators.md) |
| G3 | Toolchain/debug metadata, generic compiler controls, short-loop, PS2 GDB and DVP shadow observations | [MWCC](../analysis/phase-g-mwcc.md), [PS2 GDB](../analysis/phase-g-ps2gdb.md), [binutils](../analysis/phase-g-binutils.md), [additional toolchains](../analysis/phase-g-toolchains.md) |
| G4 | VU storage overlap, scoped actual VCL object and simulator comparisons | [VCL audit](../analysis/phase-g-vcl.md) |
| G5 | GS repeated-capture comparison, exact storage footprints, actual swizzle comparison and ordered dependencies | [GS audit](../analysis/phase-g-gs.md) |
| G6 | MWo3/MDEBUG and entry observations, recompiler review and optional wider pointer families | [ps2kit](../analysis/phase-g-ps2kit.md), [recompiler audit](../analysis/phase-g-recompilers.md) |
| G7 | Explicit three-way checkpoint comparison and reported HardwareTests projection fixtures | [Differential audit](../analysis/phase-g-differential.md) |
| G8 | Source/contract reconciliation, integrated CI, local consumer/CLI validation, private binary parity and evidence disposition | This report |

## Final validation

| Check | Result |
| --- | --- |
| [Final Linux library CI 47853876465](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47853876465), job 146749468499, 75c73f2 | 102/102 CTest passed; all subsequent historical numerical, interchange, discovery, synthetic discrepancy and optional bridge checks passed; installed/relocated and embedded consumers both passed |
| Prior full implementation [CI 47851132254](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47851132254), 2c2d9ff | 102/102 and both consumer modes passed |
| Structural [CI 47850902705](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47850902705) | Passed; subsequent consumer and documentation changes do not alter reference data |
| Local exact-source consumer validation, GCC 14.2, Ninja 1.12.1, Release | Both modes 1/1 from archive 16075506851, embedded SHA 75c73f2a4d9776bcd1499adb3450615ad666a908 |
| New installed headers, independent translation units | 24/24 compile with C++23 -Wall -Wextra -Wpedantic -Werror against relocated header-only installation |
| Local exact-source new CLI tests | 5/5 (DWARF1 association/raw, toolchain comments, MWo3 entry/default/header interchange); three CLI targets built |
| Windows | Deferred by owner direction; earlier Windows results remain valid only for their recorded revisions |

The committed consumer fixture covers all 24 additive headers together, checks version constants and selected new queries while retaining earlier execution/inventory checks. Independent per-header compilation was an additional local check, not a new CI test count. Exact archive 16072792644 (2c2d9ff) and final archive 16075506851 (75c73f2) verified using the inner Git archive comments. Direct Git network access in the local environment failed DNS resolution; GitHub CI exact tracked-source archives used. The committed consumer source SHA-256 matches the locally exercised extension (5e5419c45d175dbb33deca3538993ff23d0b48268f1f4d03572ee7689c95a95f).

The final tree compared to R5 accepted implementation 8e7fe107b8af96f51f41219047c21e1ba28819cb has 24 added public headers, zero existing public header modifications/removals and no existing CLI source changes. The only added sources under src are mwo3.cpp and toolchain.cpp, each an independent optional executable. CMake retains the existing interface target and version, adds tools and tests. The tested interface and executable source directories are identical between 2c2d9ff and 75c73f2. Final Linux CI establishes current integrated compatibility; not a blanket ABI guarantee for arbitrary third-party use.

## Actual peer evidence versus reported/synthetic evidence

- [VCL actual object comparison 47826509695](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47826509695): 7/7 raw pairs, 3/3 named symbols and exact payload/symbol round-trip. Caller-supplied placement, no physical program execution.
- [paraLLEl-GS actual isolated swizzle comparison 47836471050](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47836471050): 1,223,680/1,223,680 normalized coordinate/payload-width rows exact across 13 formats. Not renderer or physical accuracy evidence.
- [VCL actual simulator comparison 47843772596](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47843772596): 19/19 scoped completed cases, 60/60 vector words exact; retained 30 expected raw MAC/STATUS/Q differences. No hardware timing or complete native microprogram parity claim.
- Six generic MIPS32 Clang control objects, four private metadata-only retail inspections, historical libgpu2 capture reports and five HardwareTests experiments retain distinct provenance and scope. These are not newly reproduced physical tests or actual MWCC ABI comparisons.
- The directed native tests (including 163,840 D_STAT combinations, GIF PRE, storage dependency and shadow-fill fixtures) test explicit model projections, not physical event delivery or timing. No combined hardware accuracy percentage.

## Private regression disposition

The exact-source Release ee-elf binary was built locally twice, from 2c2d9ff and final 75c73f2. Both SHA-256 results are:

`cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`

This is byte-identical to the accepted R1/R3/R2/R4 private inspection baseline. Existing shared ELF/entry inspection sources and public headers are unchanged; new overlay/toolchain observations use separate executables and opt-in native APIs. The final CI synthetic discovery regression and interchange checks passed. Consequently no fresh private SDBZ input replay was warranted. The prior [four-ELF regression](../analysis/sdbz-discovery-regression.md) remains controlling for existing inspection behavior; it is not a claim about the new standalone CLIs on every retail file. No private binaries or address inventories uploaded.

## Residual evidence disposition

The [discrepancy ledger](../discrepancies.md) and earlier acceptance reports remain controlling; the following are explicit research boundaries, not unfinished G8 implementation requirements.

| Domain | Residual / reopening condition |
| --- | --- |
| EE/COP0/COP1 | Conflicting breakpoint polarity, cache/exception timing, exact floating-point saturation, RSQRT sign/rounding and flags: require new primary or independently captured raw evidence |
| VU | Hidden ACC/precision, FDIV/EFU/STATUS, same-pair and retirement precedence, forwarding and physical timing: require directed raw console measurements; retain distinct candidates and VCL differences |
| DMA/VIF/GIF | Pending cause predicates, zero-count/mode behavior, undefined VIF command retirement, second SIGNAL consumption and PATH3 admission/arbitration: require actual matched boundary captures; retain legacy/default and opt-in projections separately |
| GS | Physical transfer/cache visibility, overlapping copy order, blend/rasterization and display/scanout (TEXA and FIELD/VFP): require reproducible physical captures; swizzle agreement is scoped storage evidence only |
| Formats/toolchains | Exact MWCC compiler/options, disputed MWo/BSS fields, DWARF1 short record and MDEBUG interpretations, general loader/relocation negotiation, DVP fill origin and GAS erratum applicability, actual PS2 Fortran ABI: require lawful toolchain objects, primary specifications or matched observations |
| Discovery | Wider pointer family and overlay entry evidence remains provisional; receiver identity, exclusive ownership, indirect reachability and actual runtime corroboration require new evidence |
| Differential | Actual matched emulator/console checkpoint traces, full peer execution and live debugger/IDA/Ghidra verification remain optional evidence-dependent investigations |
| Windows | Resume routine CI only on owner authorisation; then validate current revision, repair any actual failures, record separate results |

No existing reference question is closed solely because another project agrees. No mandatory additional source sweep, implementation or user-side test identified within the accepted scope.

**Phase G scoped acceptance: 8/8 stages.** Active Linux gate, compatibility checks and private binary parity complete. Windows deferred; no new physical hardware run. Further work should be owner-directed or tied to a concrete new evidence gap.
