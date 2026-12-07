# R5 — Residual historical numerical evidence

R5 extends the original [F4 acceptance](phase-f-acceptance.md) without double-counting previous transcripts or turning candidate agreement into hardware proof. R1–R4 and original F2/F4 accepted scopes remain intact.

| Batch | Scope | State |
| --- | --- | --- |
| R5.1 | Independent reported VU multiplier results and operand-order discriminator | Implemented; local standalone fixture passed; CI pending |
| R5.2 | Additional source-pinned numerical candidates and historical evidence assessment | Implemented; exact CI verification pending |
| R5.3 | Residual ACC, conversion, flags, FDIV and EFU dispositions; integrated acceptance | Pending |

## R5.1 — Independent reported VU multiply evidence

[PS2Recomp issue 165, comment 7071094624](https://github.com/ran-j/PS2Recomp/issues/165#issuecomment-7071094624), created 2026-11-21 23:46:21 UTC, last edited 23:47:26 UTC, inspected 2026-12-07. The reporter identifies a retail SCPH-90K-series console, a frozen standalone test ELF (reported SHA-256 e705d41805f64fa78a459d2dd345fca0d44c87963e81080fd31511b1d1ba53e1), emulator harness-only sanity check, seven cases for each VMUL and VMULx, zero harness errors, and result FNV32 74a99055. Attached [console-output image](https://github.com/user-attachments/assets/989d5cbf-d1e5-402f-b2d3-8170d4369708) directly inspected: downloaded PNG SHA-256 36c2623a04e884b48ef1aa966456d211393e3325393ff19aa82cbd1a46da4ac1. The image corroborates both instruction result columns, primary operands, reported checksum and 7/7 versus 4/7 model counts. The [earlier 2024 Fobes article](https://fobes.dev/ps2/detecting-emu-vu-floats) supplies explicit VU0 macro operand order for the published 1.0 × 129.5 control.

Two distinct operand/result pairs are sufficiently specified for direct comparison. All values below are raw 32-bit words, not host float approximations.

| Case | Fs | Ft | Reported VMUL/VMULx | Mathematical | Existing source-observed |
| --- | --- | --- | --- | --- | --- |
| Primary discriminator | 3f800001 | 3f808000 | 3f808001 | 3f808001 | 3f808001 |
| Published asymmetric control | 3f800000 | 43018000 | 43017fff | 43018000 | 43017fff |

Mathematical candidate 1/2, source-observed primitive 2/2 distinct pairs. Both mathematical operand forms (vector and x broadcast) checked; shared primitive matches are not multiplied by instruction form. A separate synthetic reversed-operand check returns 43018000 for 43018000 × 3f800000. No expected word changed. The reporter's Model 15 and Model 16 are not identified with this project's implementations; the primary discriminator alone does not distinguish this project's mathematical and source-observed candidates.

The image includes seven output rows and labels two as swaps, but exact inputs and harness source for the remaining five rows are not independently available here. Preserve reported 7/7 and 4/7 per form as reporter results, not locally reproduced counts. The ELF hash and FNV32 are reported, not independently recomputed; no test ELF, source, full result table or console hardware execution acquired. The screenshot corroborates the published report, not independent authentication of every hardware-run condition. No image, executable or third-party implementation copied into the repository.

Fixture `tests/vu_reported_multiply.cpp` compares the two explicit raw pairs with existing candidates and separately checks synthetic operand order. GCC 14.2 Release standalone compile and run against the verified R2 correction source headers: 1/2 mathematical, 2/2 source-observed; no changed reference numerical API. Integrated CTest added; CI pending at implementation.

## R5.2 — Candidate source review

Pinned [tellowkrinkle/PS2Float a5b2c0c8](https://github.com/tellowkrinkle/PS2Float/tree/a5b2c0c80312e2582143fa801a25f4c4984fbe08): main.cpp blob 1c54b42c2c8b1c38874c26c2aed7afe414d6f0c6, lines 47–134 contain 21 ADD, 21 MUL, 22 DIV and 13 SQRT test rows; lines 314–346 describe externally provided packed rounding-bit/raw-result data. The complete tree contains no separately identified hardware transcript files. These static test vectors are peer-source expectations until individual hardware provenance is established; the README identifies an emulation reference. No claim of 77 new hardware observations. Compare through a pinned source parser and native independent probe rather than vendoring implementation or treating peer agreement as ground truth.

[PCSX2/HardwareTests 18db3791](https://github.com/PCSX2/HardwareTests/tree/18db379128d8643285afc774ecf29a2f5eb58fdb) complete tree inspected: no paths named FPU, VU or float. This does not rule out numerical tests under other names, but no additional numerical transcript established. [gregorygaines/ps2-floating-point-rs 9182dfdc](https://github.com/gregorygaines/ps2-floating-point-rs/tree/9182dfdc42971a4e3734d60e2a5aa0bff3d0bf6f) README describes using PS2 as experiment baseline; tests/lib.rs blob d9244f85525f9a7fc677b6514b5f4dba35e735ab requires per-case provenance review. [hch12907/eefloat a0e7110b](https://github.com/hch12907/eefloat/tree/a0e7110b631f49d5b935628a1bc06e9621448a13) contains a small source model; no separate recorded corpus identified from tree inspection.

Continue with distinct evidence from pinned source and recorded transcripts, residual FDIV/EFU/ACC/conversion/flag analysis and scoped acceptance. New physical experiments are not required for this repository's bounded research objective; unresolved questions remain explicit.

### Pinned peer numerical comparison

Native probe compiled and ran locally against verified R2 headers under GCC 14.2 Release. A local normalized transfer of the 77 rows parsed from the connector's pinned main.cpp produced SHA-256 88f29a4e989b6c84b217abe0e910c51bfe1b6dd2cee73900b4aed841935a7b1b. This is not a locally checked-out exact external source file; the new CI script authenticates exact Git revision/blob and normalized rows independently. Probe output is two raw result words per row; strict malformed-input and synthetic smoke cases separate. Expected words unchanged.

| Operation | Rows | Mathematical matches | Existing source-observed matches |
| --- | ---: | ---: | ---: |
| ADD | 21 | 17 | 20 |
| MUL | 21 | 17 | 21 |
| DIV | 22 | 21 | 22 |
| SQRT | 13 | 11 | 13 |
| Total | 77 | 66 | 76 |

All twelve differing rows preserved by `tools/verify_peer_numerical.py`, including 11 mathematical mismatches and one distinct source-observed mismatch. ADD 0a7ffff8 + 8a800001: peer 80000000, mathematical 80000000, source-observed 80200000. The pinned existing source-observed model deliberately retains a nonzero raw exponent-zero fraction after cancellation underflow, whereas the peer expectation is signed zero. This is a peer-model disagreement, not a confirmed physical regression or reason to alter either candidate. Need an ordered physical raw result and flags probe with cancellation underflow and subsequent read/transfer; distinguish visible raw result from input flush. No candidate modifications. Actual pinned-source CI run pending.
