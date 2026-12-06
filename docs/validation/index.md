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
