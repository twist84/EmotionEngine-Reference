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
