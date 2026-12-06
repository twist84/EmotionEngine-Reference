# VU0 and VU1 micro-mode

Instruction pairs contain two 32-bit words (lower then upper in memory). Decode upper vector arithmetic and lower integer, branch, memory and scalar operations separately, then model shared-state interactions. VU0 has 4 KiB each of code/data storage; VU1 has 16 KiB each. Physical storage and EE apertures differ. Track VF lanes, VI, ACC, I/Q/P/R, MAC/STATUS/CLIP, I/E/M/D/T controls, literal lower words, VI backup, pair-level hazards, delayed branches and scalar readiness. Shared tables do not prove equal instruction availability between units.

[Provisional VU selector inventory](../../data/isa/vu-selectors.json). The microprogram disassembly plugin is a useful source of concepts but documents inaccurate branch reconstruction. Branches must use micro-memory addresses, not ELF file offsets.

References: [PCSX2 VU ops](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/VUops.cpp), [VU0 trace](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/VU0_DIFFERENTIAL_TRACE.md), [COP2 historical research](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/COP2_RESEARCH.md), [EFU arithmetic](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/VU_EFU_ACCURACY.md), [VU1 dependency model](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vu1_dependency.h), [Goatman13 microcode plugin](https://github.com/Goatman13/ps2_ida_vu_micro/tree/c5f184bfdd3a762f59c65044f3cdcc7494aed9bc). 208/208 direct EFU results cover 13 operations on 16 pinned vectors; not arbitrary inputs or measured timing.

## Leaf selectors and operands

[Micro-mode leaf inventory](../../data/isa/vu-micro-leaves.json) records 164 patterns, including separate upper and lower selector masks. Relative branches use a signed 11-bit displacement in eight-byte instruction-pair units from the next pair, with VU-specific address wrap. Data-memory displacement uses signed 11-bit quadword units for LQ/SQ/ILW/ISW; IADDIU/ISUBIU use split unsigned 15-bit immediates. Flag operations include split 12-bit and contiguous 24-bit immediates. The integer register field is four bits within its corresponding five-bit register field. These are source-inspected observations, not complete legality or dependency rules; upper I control changes the lower word to literal data, not a lower instruction. Pair-level scheduling and hardware-specific availability still need separate verification.

## Bounded numerical/register state reference

`vu_state.hpp` provides VI arithmetic, masked VF writeback, MAC/STATUS assembly from lane outcomes, FDIV flag updates, sticky flag writes, CLIP history, R register transitions and four fixed-point conversion candidates. See [primary audit](../isa/primary-manual-audit.md#vu-integer-flag-clip-random-and-conversion-state). It is not a full pair executor, physical scheduling model or bit-accurate FMAC/EFU implementation.

The vector candidate composes explicit VF/ACC snapshots, vector/broadcast/scalar operand selection, masked destination writeback and per-lane flag projections. ADD/SUB/MUL and staged MADD/MSUB, ABS/MAX/MINI are covered; ACC destinations preserve inactive accumulator lanes. The candidate deliberately does not equate COP1 saturation-proxy behavior with VU hidden accumulator semantics. Product flags contribute to sticky flags, but exact FMAC rounding, signed-zero sign flags, overflow precedence, outer-product instructions, FDIV/EFU arithmetic and actual pair timing remain open. No new hardware evidence for arbitrary vector arithmetic is claimed.

## Bounded control execution

See [control audit](../isa/vu-control-audit.md). `execute_vu_micro_pair` accepts explicit FBRST debug-enable context and opt-in primary VU0 M-release semantics. It returns a clock result and retains a caller-visible stop event in micro state. It does not deliver interrupts, perform launches or establish external completion timing. `advance_vu_micro_memory` retires outstanding modeled operations without issuing a pair, including after E or debug stop. Context-sensitive and unresolved combinations are rejected transactionally.

F2 scoped acceptance is complete; see [integrated reference acceptance](../isa/vu-reference-acceptance.md). All 164 tracked micro leaves have a canonical representative issue on a supported unit. The 120 macro selectors are encoding/operand coverage, not an autonomous macro pipeline executor.
