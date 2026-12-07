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

The library also supports local installation and `find_package(EmotionEngineReference 0.1 CONFIG REQUIRED)`. The [consumer documentation](docs/library.md#downstream-package-use) describes the version contract and CMake targets. Standalone inspection tools: `ee-disasm`, `ee-elf`, `ee-hw`, `ee-mwo3`, `ee-toolchain`.

[Optional read-only IDAPython bridge](integrations/ida/README.md) · [Versioned disassembly interchange](docs/interchange.md).

## Current implementation status

Original Phases A–F are accepted within their documented scope, including Phase F's 16/16 deliverables. Discovery stages 0–7 and the DOT export are accepted. All five residual milestones R1–R5 are accepted within their documented scopes. Final integrated validation passed on Linux and Windows (77/77 CTest on each, installed/relocated and embedded consumers). The earlier scoped roadmap is complete. Owner-authorised [Phase G extended comparison research](docs/analysis/phase-g-source-audit.md) is [accepted within scope, 8/8 stages](docs/validation/phase-g-acceptance.md). Latest [Linux library CI](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47853876465) passed 102/102 CTest, interchange and both extended package consumer modes. Exact-source ee-elf is byte-identical to the accepted private baseline; the Phase G scope is complete. Owner-authorised [Phase H research](docs/analysis/phase-h-source-audit.md) is active. Windows CI is temporarily deferred by owner direction; historical passes do not certify new revisions. Physical accuracy and unresolved architectural questions remain evidence-dependent.

[Current roadmap](docs/roadmap.md) · [R1 scalar acceptance](docs/validation/r1-scalar-acceptance.md) · [R3 format acceptance](docs/validation/r3-formats-acceptance.md) · [R2 VU/COP2 acceptance](docs/validation/r2-vu-acceptance.md) · [R4 hardware acceptance](docs/validation/r4-hardware-acceptance.md) · [R5 numerical acceptance](docs/validation/r5-numerical-audit.md) · [Discovery acceptance](docs/validation/discovery-acceptance.md) · [Documentation history](docs/history/README.md).

The scalar audit now has independent primary pattern evidence for all 267 current scalar decoder leaves (including common-field aggregates), not a full architectural legality or execution proof.

## Phase F reference audit

[Consolidated implementation and evidence audit](docs/validation/phase-f-acceptance.md) describes accepted scope, exact historical comparisons and remaining hardware evidence. Passing reference CI does not establish complete silicon accuracy or an emulator implementation.
