# COP1 numerical behaviour

Use raw bit patterns. EE floating point is not interchangeable with host IEEE-754; explicitly model exponent range, denormals, signed zero, overflow/underflow, rounding, ACC and FCR31. Exponent-255 words are not automatically host NaNs. Prior work records DIV.S zero-exponent divisor results as signed 0x7fffffff/0xffffffff and SQRT.S finite exponent-255 handling. Separate accumulator and register destinations; test condition, cause and sticky bits independently. These are scoped findings, not complete arithmetic proof.

References: [alignment/COP1 audit](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M1_B_EE_MEMORY_ALIGNMENT_COP1.md), [original sqrt.expected](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/sqrt.expected), [PCSX2 FPU](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/FPU.cpp), [test history](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/PS2AUTOTESTS.md).


## Scoped control-register access reference

[PCSX2 FPU.cpp lines 234–246](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/FPU.cpp#L234-L246)
implements CFC1 reads of indices 0–15 as a revision alias and indices
16–31 as FCR31 masked by 0x0083c078 with forced bits 0x01000001.
Destination GPR zero suppresses the write. CTC1 assigns raw FCR31
only at index 31; other indices are ignored by this handler.
The pure queries in `coprocessor_access.hpp` expose these observations
and accept the revision value as caller input, rather than selecting
one. The masked read is not a writable-mask claim. Test all encoded
indices, zero/all-one FCR31, index bounds and suppressed writes.
These are interpreter access policies, not primary-spec legality,
control-state reset, floating-point arithmetic or a complete GPR
writeback model. Keep the separate recompiler decoder support rules
(including the observed CTC1 index-0/31 restriction) independent.

## Independent specification subset

The [primary audit](primary-manual-audit.md#cop1-raw-numeric-format-and-control-flags) confirms the FCR31 field and readback layout, FCR0 implementation byte, raw exponent classification, CVT.W.S truncation/clamping and DIV.S zero-divisor result cases. The primary queries accept revision and prior flags explicitly; they are not a host-float implementation or a complete FPU. The original peer alias and raw CTC1 storage policies remain source-inspected.

All four comparison operations now have a specified raw-bit condition update, including signed-zero equality and finite exponent-255 ordering. See [comparison audit](primary-manual-audit.md#cop1-comparison-instructions); no arithmetic flags or branch timing are inferred.

## Integer-only numerical candidate

`fpu_candidate.hpp` exposes a portable, host-float-free mathematical baseline for ABS/MOV/NEG, MIN/MAX, both conversions, ADD/SUB/MUL/DIV and the three direct ACC destinations, plus SQRT. It returns raw bits, candidate FCR31 and explicit FPR/ACC destination. Truncation, signed-zero flushing and saturation are modeled separately from the exact hardware rounding problem. MADD/MSUB and RSQRT have separate staged candidates; the raw ACC maximum is only a saturation proxy and RSQRT has a retained one-ULP mismatch; MIN/MAX raw ordering is a candidate for noncanonical zero words. The negative-zero SQRT result follows the pinned historical transcript rather than the conflicting manual (EE-028). See the [audit](primary-manual-audit.md#integer-only-cop1-arithmetic-candidate).

## Encoded bounded COP1 candidate retirement

`cop1_execution.hpp` composes the existing numerical candidate with canonical raw arithmetic/compare, register/control transfer and branch fields. FPR0 is writable; GPR0 is suppressed or read as zero. SQRT uses FT, not FS. CFC1 permits indices 0/31, CTC1 only 31; the normalized specified FCR31 projection is distinct from peer raw storage. All ACC-only destinations refuse nonzero FD. Branches report taken/delay-slot/successor without running the delay slot; branch-in-delay refuses, and LWC1/SWC1 are external memory boundaries. Usability is caller-supplied. The previous numerical candidate (including raw-maximum ACC proxy and historical root discrepancy) is not changed. No pipeline or physical accuracy claim.

## Explicit ACC overflow-latch candidate

Pinned [PCSX2 iFPUd.cpp lines 164–210](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/x86/iFPUd.cpp#L164-L210) and [lines 641–695](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/x86/iFPUd.cpp#L641-L695) distinguish a finite maximum from a saturated maximum via an independent ACCflag; multiplication overflow wins. Preserve the prior raw-max candidate for historical checks, add optional explicit overflow state in the local retirement model, and update it only on ACC destinations. Clearing FCR31 cannot clear that state. This composes the existing mathematical arithmetic with a source-observed state policy, not the peer's complete rounding algorithm or hardware proof. Directed encoded ADDA/MADD pairs reproduce the two source-described outcomes with identical raw ACC words. Explicit inconsistent overflow and nonmaximum bits refuse accumulation.
