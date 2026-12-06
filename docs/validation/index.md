# Validation ledger

Historical reported results, not newly run by this repository.

| Evidence | Result | Limitation |
| --- | --- | --- |
| PR #156 final pre-merge | 54/55 exact original transcripts, 174/174 CTest | Seven EFU word differences; termination separate |
| PR #170 head e2870d8 | 55/55 exact original transcripts, 174/174 CTest | Candidate revision only |
| PR #170 direct EFU | 208/208 words, 13 operations × 16 vectors | Model latency not measured hardware time |
| Early COP2 model tests | 256 and 384 pairs compared | Test-side model, not live PCSX2/hardware |
| Timing benchmark | 27 straight-line bodies; planned 297 counter samples | No new physical-console results |

[Original suite report](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/PS2AUTOTESTS.md), [EFU research](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/VU_EFU_ACCURACY.md), [COP2 history](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/COP2_RESEARCH.md), [timing procedure](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/R5900_HARDWARE_TIMING.md), [PR #170 transcript CI](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/actions/runs/45676297801), [CTest](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/actions/runs/45676297753), [upstream corpus](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3).

Keep original expected words and actual outputs separate; do not rewrite reference transcripts to match an implementation. Exact output, clean guest exit and calibrated timing are independent. Preserve revision and scope; no game binaries or BIOS included.

## Consolidation arithmetic cross-check

2026-12-06: a separate BigInt arithmetic evaluation of the pinned [recorded MMI vector tuples](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/tests/smoke/mmi_hardware_vectors.py) matched 320/320 tuples (32 each for PMADDW, PMSUBW, PMADDUW, PMULTW, PMULTUW, PMADDH, PMSUBH, PMULTH, PHMADH, PHMSBH). Each comparison included rd and LO0/HI0/LO1/HI1. Evidence class: differential against existing hardware-recorded expected values; not new console execution. No raw vector files copied. Arithmetic model was independently expressed from the source-inspected bank descriptions; shared specification assumptions remain possible.

## Pinned ps2autotests corpus inventory

The complete non-truncated Git tree for [97469ffb](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3) was inspected on 2026-12-06. [Machine-readable index](../../data/validation/ps2autotests-index.json) covers all 78 .expected files, with corresponding source and executable Git blob SHA-1 identities. The upstream README describes running test programs on PS2 via ps2link and capturing stdout; individual hardware revisions and run setup are not established by tree inspection. No transcript, source or executable content is vendored. All cases are indexed, not newly executed; the historical 55-case replay scope is not the whole corpus.

| Group | Entries |
| --- | ---: |
| cpu/ee | 6 |
| cpu/ee_cop0 | 1 |
| cpu/ee_fpu | 9 |
| cpu/ee_simd | 6 |
| cpu/iop | 7 |
| cpu/vu0_macro | 2 |
| dma/dmac | 2 |
| dma/spr | 3 |
| dma/vif | 6 |
| gs | 2 |
| kernel/ee/interrupt | 2 |
| kernel/ee/thread | 8 |
| kernel/iop/eventflag | 2 |
| kernel/iop/interrupt | 2 |
| kernel/iop/libc | 2 |
| kernel/iop/messagebox | 3 |
| kernel/iop/thread | 5 |
| kernel/iop/vpool | 2 |
| memory/ee | 1 |
| vu/games | 1 |
| vu/lower | 5 |
| vu/upper | 1 |

### COP1 historical differential spot check

Independently evaluated all 21 explicit hexadecimal CVT.W.S input/result pairs in [convert.expected](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/convert.expected) with a separate BigInt sign/exponent/significand model (21/21 match). Symbolic input labels were excluded; CVT.S.W was not evaluated. This is a differential comparison with historical expected outputs, not execution of the C++ library or new console validation. No original output text stored. The pinned [fcr.expected](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/fcr.expected) also records index aliasing and the revision value 0x30 for the observed setup; these are not specification legality or universal revision claims.

### COP1 comparison cross-check

All 92 explicit hexadecimal input pairs in pinned [compare.expected](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/compare.expected) matched an independent exact scaled BigInt value comparison (23 each for EQ/F/LE/LT). Exponent-zero inputs map to zero; normal values, including exponent 255, are signed integer significands scaled to a shared exponent. Symbolic inputs excluded. This is an independent evaluation of historical output, not execution of the C++ implementation or new console measurements.
