# Source catalogue

## Source hierarchy

Primary manuals and published ABI specifications are the starting point for architectural claims. Hardware tests establish observed behaviour under recorded conditions. Emulator, recompiler and disassembler source is implementation evidence, not hardware proof. Resolve conflicts explicitly rather than picking the most convenient implementation.

| Source | Purpose | Reuse status |
| --- | --- | --- |
| [Sony EE, VU and GS manuals index (PS2Tek)](https://psi-rockin.github.io/ps2tek/) | Community documentation and links to technical material | Link/reference; verify rights before redistribution |
| [PS2SDK](https://github.com/ps2dev/ps2sdk) | ELF module formats, homebrew tools and hardware interfaces | Review per-file licence before importing; revision pending |
| [ps2autotests](https://github.com/PCSX2/ps2autotests) | Hardware-oriented test corpus | Verify revision and licence before importing |
| [PCSX2](https://github.com/PCSX2/pcsx2) | Comparison implementation | Reference; review licence before importing; revision pending |
| [LLVM ELF definitions](https://github.com/llvm/llvm-project/blob/main/llvm/include/llvm/BinaryFormat/ELF.h) | Standard ELF constants and relocations | Review applicable licence; revision pending |
| [IDA SDK](https://github.com/HexRaysSA/ida-sdk/tree/04c0a982c80fd08388e7a3c26ff711fc1c38344d) | MIPS ELF definitions, reader, processor interfaces | MIT root licence; preserve notices and check file provenance |
| [oct0xor/ida-emotionengine](https://github.com/oct0xor/ida-emotionengine/tree/baadfaa6908b2b7981240af9e6f0ba19ce023427) | Original VU0 macro-mode disassembler | No explicit licence found; reference only |
| [Goatman13/ida-emotionengine](https://github.com/Goatman13/ida-emotionengine/tree/659b0d8ce0d44244ace9bf6debf57c0069f089a2) | Expanded VU0 disassembly, COP0 and CACHE formatting | No explicit licence found; reference only |
| [Goatman13/ps2_ida_vu_micro](https://github.com/Goatman13/ps2_ida_vu_micro/tree/c5f184bfdd3a762f59c65044f3cdcc7494aed9bc) | VU microcode and static VIF MPG discovery | No explicit licence found; reference only |
| [R5900-LLVM-IR](https://github.com/twist84/R5900-LLVM-IR/tree/5493a60a04d8483de0f90c64d47806e4b40bc755) | EE implementation and tests | Own project; review third-party-derived components separately |
| [MIPS-To-LLVM-IR-To-C](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/tree/62b273f900c841460d09d9957284ef0d2cf19728) | Runtime experiments, discovery evidence and integration | Own project; retain provenance |

This initial index is not an exhaustive literature review. Primary Sony manual titles, revisions, section/page references and rights must be recorded individually when used. The PS2Tek entry is community documentation, not an official Sony publication. No manual or third-party source is vendored.

## Contribution boundary

IDA SDK's [contribution policy](https://github.com/HexRaysSA/ida-sdk/blob/04c0a982c80fd08388e7a3c26ff711fc1c38344d/CONTRIBUTING.md) states that external pull requests are not currently accepted. Prepare minimal reproducible findings for issue reports when appropriate. Do not submit anything externally without project-owner approval.
