# Emotion Engine Reference

A standalone technical reference for the Sony PlayStation 2 Emotion Engine (EE), including the R5900 CPU, its coprocessors, vector units, executable formats and associated hardware interfaces.

The objective is to consolidate architectural facts, independently verified behaviour, reusable machine-readable descriptions and reproducible test evidence in one place. This is not an emulator, a recompiler, an IDA fork or a collection of game binaries.

## Reference areas

| Area | Scope |
| --- | --- |
| R5900 | Scalar ISA, MMI, 128-bit GPR behaviour, HI/LO/SA, exceptions, delay slots |
| COP0 | Registers, TLB, interrupts, timers, cache operations, synchronization |
| COP1 | PS2 floating-point behaviour, accumulator, rounding, flags and edge cases |
| COP2 / VU0 | Macro-mode encoding, vector and control registers, transfers, interlocks |
| VU0 / VU1 | Micro-mode instruction pairs, pipelines, flags, EFU, branching, memory and launch semantics |
| EE hardware | Memory map, DMA, VIF, GIF, IPU, timers, interrupt controller and SIF |
| Executable formats | MIPS ELF, Sony IRX/ERX metadata, relocations, GP, DVP overlays |
| Analysis | Disassembly, function discovery, indirect transfers and static VU extraction |
| Validation | Synthetic fixtures, hardware observations, differential comparisons and unresolved questions |

IOP and GS behaviour belongs here when it affects the EE interface. PS1-specific CPU/GTE details remain a related but separate architecture.

## Organisation

- [Repository instructions](AGENTS.md): enduring engineering, evidence and workflow rules.
- [Current continuation](CONTINUATION.md): rolling implementation handover and immediate next action.
- [Source catalogue](docs/sources.md): primary and secondary references, provenance and reuse constraints.
- [Research roadmap](docs/roadmap.md): work areas, priorities and acceptance criteria.
- [Evidence policy](docs/evidence.md): how to distinguish specifications, observations, implementation claims and unresolved issues.
- [Initial COP2 findings](docs/isa/cop2.md): macro encoding and disassembly comparison.
- [Initial executable-format findings](docs/formats/elf.md): Sony ELF and relocation research.

## Related projects

- [MIPS-To-LLVM-IR-To-C](https://github.com/twist84/MIPS-To-LLVM-IR-To-C)
- [R5900-LLVM-IR](https://github.com/twist84/R5900-LLVM-IR)
- [R3000A-LLVM-IR](https://github.com/twist84/R3000A-LLVM-IR)

The reference should remain independent of LLVM, IDA and any particular emulator. Consumers may eventually use a versioned machine-readable description; no dependency changes are implied.

## Provenance and redistribution

Record sources and revision identities for technical claims. Prefer primary documentation and reproducible hardware tests; distinguish verified facts from hypotheses. Do not redistribute proprietary SDK materials, BIOS images, retail game data or third-party code without appropriate permission. Linking to a source does not grant permission to copy it. A repository-wide licence has not yet been selected.

## Consolidated reference inventories

[Machine-readable data](data/README.md) · [R5900/ABI](docs/isa/r5900.md) · [COP0](docs/isa/cop0.md) · [COP1](docs/isa/cop1.md) · [VU micro-mode](docs/vu/micro-mode.md) · [Hardware map](docs/hardware/overview.md) · [DMA/VIF/GIF](docs/hardware/dma-vif-gif.md) · [Discovery](docs/analysis/discovery.md) · [Validation ledger](docs/validation/index.md).

First-pass observations and research summaries, not normative specifications or production code generators.

[Source discrepancy ledger](docs/discrepancies.md) · [Reference data validation](data/README.md#validation).

The next layer includes provisional [COP2 operand data](data/isa/cop2-operands.json), [VU registers](data/isa/vu-registers.json), [hardware bitfields](data/hardware/bitfields.json) and [ELF32 layouts](data/formats/elf-layouts.json). These are independently structured reference observations, not code to be linked into an emulator.

[Scalar/MMI/COP leaf selectors](data/isa/r5900-leaves.json) and [VU micro-mode leaf selectors](data/isa/vu-micro-leaves.json) now provide provisional operand descriptions and non-overlapping selector masks. The first reference-validation CI run [passed](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47639820502).

[Coprocessor state](data/isa/coprocessor-registers.json), [performance selectors](data/isa/cop0-performance-events.json), [exception metadata](data/isa/cop0-exceptions.json) and [decoder support restrictions](data/isa/r5900-support-constraints.json) preserve the distinction between architectural evidence and implementation support policy.

[MMI lane and writeback reference](docs/isa/mmi.md) · [Timing and dependency evidence](docs/isa/timing.md).

[Packed HI/LO semantics](data/isa/mmi-hilo.json) · [MIPS/Sony relocation types](data/formats/mips-relocations.json).

[DMA tag traversal](data/hardware/dma-chain.json) · [VIF UNPACK](data/hardware/vif-unpack.json) · [GIF packet lengths](data/hardware/gif-packets.json) · [MMIO access observations](data/hardware/mmio-access-observations.json).

[IPU, SIF, timers and GS device metadata](docs/hardware/devices.md).

[Standalone C++23 reference library](docs/library.md): versioned generated selector and operand metadata, with no runtime dependencies.

The library also supports local installation and `find_package(EmotionEngineReference 0.1 CONFIG REQUIRED)`. The [consumer documentation](docs/library.md#downstream-package-use) describes the version contract and CMake targets. Standalone inspection tools: `ee-disasm`, `ee-elf`, `ee-hw`, `ee-mwo3`, `ee-toolchain`, `ee-fingerprint`, `ee-data-flow`.

[Optional read-only IDAPython bridge](integrations/ida/README.md) · [Versioned disassembly interchange](docs/interchange.md).

## Current implementation status

Original Phases A–F, discovery stages 0–7 (including DOT), R1–R5, [Phase G](docs/validation/phase-g-acceptance.md) and [Phase H8](docs/validation/phase-h-acceptance.md) are accepted within their documented scopes.

[Phase I (I1–I9) is accepted within its delivered scope](docs/validation/phase-i-acceptance.md). Remaining questions are recorded in the [residual research ledger](docs/analysis/phase-i-residual-ledger.md).

| Phase I milestone | Result |
| --- | --- |
| I1–I3: primary/toolchain/source research | [I1 scoped acceptance](docs/validation/phase-i1-acceptance.md); [I2 scoped acceptance](docs/validation/phase-i2-acceptance.md); [I3 audit](docs/analysis/phase-i-residual-research.md); residuals retained |
| I4: advanced static analysis | [Accepted](docs/validation/phase-i4-acceptance.md) |
| I5: independent mathematical/native execution | [Accepted](docs/validation/phase-i5-acceptance.md); 249,472 cases |
| I6: multi-emulator comparison | [Accepted](docs/validation/phase-i6-acceptance.md); five pinned projects actually executed, differences retained |
| I7: robustness | [Accepted](docs/validation/phase-i7-acceptance.md); 134-test sanitizer baseline, 350,000 original plus 150,000 regression fuzz executions without observed findings |
| I8: historical evidence reconciliation | [Accepted](docs/validation/phase-i8-acceptance.md); 816/816 additional historical integer comparisons on each platform |
| I9: integrated acceptance | [Accepted](docs/validation/phase-i-acceptance.md) |

[Linux and Windows CI](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271) passed 134/134 CTest each and both package consumer modes. Package 0.1.0, C++ interface, interchange and source schema version 1 remain unchanged; last verified local legacy ee-elf binary matches the accepted private baseline. New physical measurements are not required for Phase I acceptance; unavailable matched observations remain explicit residuals. These counts represent scoped comparisons and executions, not a hardware-accuracy percentage.

[Current roadmap](docs/roadmap.md) · [Validation ledger](docs/validation/index.md) · [Discrepancies](docs/discrepancies.md) · [Documentation history](docs/history/README.md).

The scalar audit now has independent primary pattern evidence for all 267 current scalar decoder leaves (including common-field aggregates), not a full architectural legality or execution proof.

## Phase F reference audit

[Consolidated implementation and evidence audit](docs/validation/phase-f-acceptance.md) describes accepted scope, exact historical comparisons and remaining hardware evidence. Passing reference CI does not establish complete silicon accuracy or an emulator implementation.

[Phase J — Extended consolidation](docs/validation/phase-j-acceptance.md) is accepted within its delivered scope: eleven source pins, seven additive native helpers, bounded discovery, VU scheduling, emulator-model, replay and assembler/format comparisons. Final Linux and sanitizer gates passed 141/141; Windows intentionally deferred by owner. Existing AArch64 experiments are retained, further host research deferred. See the acceptance report for evidence boundaries and residual MIPS/PS2 priorities.

[Phase K — Guest architectural evidence](docs/validation/phase-k-acceptance.md) is accepted within scope: verified hpsx64 archive and source coordinates, bounded guard/alias/lifecycle observations, VI and Q/P evidence, device-boundary composition and Sony relocation/placement controls. Final Linux and sanitizer 151/151, 816/816 historical; nine additive headers, existing headers and CLI unchanged. See acceptance for residuals and evidence limitations.

[Phase L — Executable peer discriminators](docs/validation/phase-l-acceptance.md) is accepted within scope: isolated hpsx64 INTC, targeted QEMU/Play!/PCSX2 witnesses, SRXGEN/ERX relocation policies and PCSX2 DMAC/GIF/VIF boundaries. Final Linux 151/151, historical 816/816 and both consumers; production headers, CLI and contracts unchanged since Phase K. Differences and physical/runtime residuals remain explicit.

[Post-Phase L correctness and maintainability review](docs/validation/code-review-acceptance.md): all nine review findings addressed; final native Linux and ASan/UBSan suites passed 155/155, both consumer modes and 816/816 historical comparisons. Expanded bounded fuzzing passed. Accepted: 152/152 standalone headers, 9/9 strict CLI optimisation builds and 10/10 synthetic CLI byte-parity comparisons; architectural evidence boundaries remain unchanged.

Current ordinary CI runs on Linux; Windows was reinstated and then deferred again by owner direction on 2026-12-08. Retain Windows compatibility and platform-specific validation; historical results apply only to their tested revisions.

[Phase M — Zword consolidation](docs/roadmap.md#phase-m--zword-ps2-specific-consolidation): M1–M4 scoped accepted, including [M4 decoder and operand acceptance](docs/validation/phase-m4-acceptance.md), actual pinned peer comparison and primary-confirmed packed variable-shift operand-order correction. M5 flow source screen underway. No mandatory Rust dependency or execution-equivalence claim.

[Phase M5 scoped flow acceptance](docs/validation/phase-m5-acceptance.md) is complete: actual pinned peer graphs, opt-in reviewed scalar annulled continuations, graph-local nontraversed startup syscall evidence and tail provenance controls. Default discovery and CLI contracts unchanged. [M6 effects screen](docs/analysis/phase-m6-zword-effects.md) underway.

[Phase M6 scoped effects acceptance](docs/validation/phase-m6-acceptance.md) is complete. [M7 scoped discovery acceptance](docs/validation/phase-m7-acceptance.md) covers 24 original synthetic images. [M8 private native parity acceptance](docs/validation/phase-m8-acceptance.md) covers four authenticated builds and 28/28 reproduced legacy output digests. M9 boot provenance and final consolidation acceptance remain.
