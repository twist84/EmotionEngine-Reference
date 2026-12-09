# Source catalogue

## Source hierarchy

Primary manuals and published ABI specifications are the starting point for architectural claims. Hardware tests establish observed behaviour under recorded conditions. Emulator, recompiler and disassembler source is implementation evidence, not hardware proof. Resolve conflicts explicitly rather than picking the most convenient implementation.

| Source | Purpose | Reuse status |
| --- | --- | --- |
| [PS2Tek community technical reference](https://psi-rockin.github.io/ps2tek/) | Community documentation | Link/reference; verify rights before redistribution |
| [PS2SDK](https://github.com/ps2dev/ps2sdk/tree/50896537637a35f7df44585803bbbc5026e65b23) | ELF module formats, homebrew tools and hardware interfaces | Review per-file licence before importing |
| [ps2autotests](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3) | Hardware-oriented test corpus | Verify revision and licence before importing |
| [PCSX2](https://github.com/PCSX2/pcsx2/tree/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880) | Comparison implementation | Reference; review licence before importing |
| [LLVM ELF definitions](https://github.com/llvm/llvm-project/blob/main/llvm/include/llvm/BinaryFormat/ELF.h) | Standard ELF constants and relocations | Review applicable licence |
| [IDA SDK](https://github.com/HexRaysSA/ida-sdk/tree/04c0a982c80fd08388e7a3c26ff711fc1c38344d) | MIPS ELF definitions, reader, processor interfaces | MIT root licence; preserve notices and check file provenance |
| [IDA SDK 9.4.0 SDK.1](https://github.com/HexRaysSA/ida-sdk/tree/2a9143f2f4abd7f54fe20d1e40fb68391d19c4cb) | Optional native plugin build contract, separate from historical reference pin | Build dependency only; no SDK sources or stub binaries bundled |
| [Chaos Compiler Collection](https://github.com/chaoticgd/ccc/tree/359f25a77819099db4ee37ceccf584aeeccd93a5) | ECOFF/STABS/DWARF, historical compiler quirks and symbol exchange | MIT library/tools; GNU demangler GPL/LGPL, other dependencies separately licensed; reference only |
| [vutrace](https://github.com/chaoticgd/vutrace/tree/2a4125abd64bbbe7d6a84c85637c9c2f78fe435b) | VU1 trace packet format and interpreter capture observations | GPL-3.0 root; format reference only, no source imported |
| [Ghidra Emotion Engine: Reloaded](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/tree/4c787f8adcfa426031bd892c76ffc68368d3894e) | SLEIGH, decompiler ABI, DVP, STABS, address and function analysis | Apache-2.0 root licence; reference only pending inherited-file audit |
| [Historical EE GCC/binutils mirror](https://github.com/GirianSeed/ee-gcc/tree/3d6b34a8b812a350cf0837df78060253b67dd748) | Historical DVP assembler emitter and ELF identifiers | Reference only; provenance and rights require independent review |
| [oct0xor/ida-emotionengine](https://github.com/oct0xor/ida-emotionengine/tree/baadfaa6908b2b7981240af9e6f0ba19ce023427) | Original VU0 macro-mode disassembler | No explicit licence found; reference only |
| [Goatman13/ida-emotionengine](https://github.com/Goatman13/ida-emotionengine/tree/659b0d8ce0d44244ace9bf6debf57c0069f089a2) | Expanded VU0 disassembly, COP0 and CACHE formatting | No explicit licence found; reference only |
| [Goatman13/ps2_ida_vu_micro](https://github.com/Goatman13/ps2_ida_vu_micro/tree/c5f184bfdd3a762f59c65044f3cdcc7494aed9bc) | VU microcode and static VIF MPG discovery | No explicit licence found; reference only |
| [R5900-LLVM-IR](https://github.com/twist84/R5900-LLVM-IR/tree/5493a60a04d8483de0f90c64d47806e4b40bc755) | EE implementation and tests | Own project; review third-party-derived components separately |
| [MIPS-To-LLVM-IR-To-C](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/tree/62b273f900c841460d09d9957284ef0d2cf19728) | Runtime experiments, discovery evidence and integration | Own project; retain provenance |

| [UFE3 recompilation project](https://github.com/idiazraz/ufe3-recomp/tree/88d0e29cf0272bffe5d0e849a9c6937e44d40c68) | Scoped ERX prelinker record observations and reported single-title results | GPL-3.0; reference only, no implementation, binary or manifest imported |

| [Zword](https://github.com/sai2fast/zword/tree/13399e63690f8a15fdede1657a841b2aa420dcf6) | Phase M: R5900 decoder, ELF/EE/VU classification, unwind ranges, static flow/discovery, IR effects and PS2 boot resolution | Apache-2.0 root and package declaration verified; reference only; [M1 scoped inventory](analysis/phase-m-zword-source-audit.md) verifies archive and 18 blobs, with lineage/dependency/corpus rights residuals; no implementation imported; later scoped peer runs recorded in Phase M acceptance |

This initial index is not an exhaustive literature review. Primary Sony manual titles, revisions, section/page references and rights must be recorded individually when used. The PS2Tek entry is community documentation, not an official Sony publication. No manual or third-party source is vendored.

## Contribution boundary

IDA SDK's [contribution policy](https://github.com/HexRaysSA/ida-sdk/blob/04c0a982c80fd08388e7a3c26ff711fc1c38344d/CONTRIBUTING.md) states that external pull requests are not currently accepted. Prepare minimal reproducible findings for issue reports when appropriate. Do not submit anything externally without project-owner approval.

## Primary manual catalogue — direct inspection

All three supplied Sony manuals were directly accessed on 2026-12-06. Each is Version 6.0, April 2002. The copyright and distribution notice on printed p.2 limits redistribution; reference only. No PDF, page image or manual text is vendored.

| ID | Manual | Pages | Scope |
| --- | --- | ---: | --- |
| EE-CORE | [EE Core User's Manual](https://docs.alexrp.com/mips/ee.pdf) | 180 | CPU architecture and registers |
| EE-ISA | [EE Core Instruction Set Manual](https://docs.alexrp.com/mips/ee_insns.pdf) | 408 | EE instruction reference |
| EE-VU | [VU User's Manual](https://docs.alexrp.com/mips/ee_vu.pdf) | 368 | VU execution and instruction reference |

Use printed page numbers (PDF page index = printed page minus one for these copies). See [direct audit](isa/primary-manual-audit.md). Earlier project citations not independently checked remain historical evidence. These mirrors do not grant redistribution rights.

- [System V Application Binary Interface — MIPS RISC Processor Supplement](https://refspecs.linuxfoundation.org/elf/mipsabi.pdf), printed pp. 4-17–4-19 (Figure 4-11), rendered pages reviewed for R3 ordinary REL AHL and field projection, 2026-12-07. Specification reference only; no document bytes redistributed. Distinguish ordinary HI16/LO16, orphan convention and special _gp_disp from Sony module relocation.

R3.2 historical EE binutils evidence: [bfd/elf32-mips.c](https://github.com/GirianSeed/ee-gcc/blob/3d6b34a8b812a350cf0837df78060253b67dd748/bfd/elf32-mips.c#L5341-L5363), blob 03f8f60576e3b3b95075585dd4e2e8b98c2e93f2, lines 853–860,984–1031,5112–5130,5341–5363. Independent narrower association, no imported code. [Binutils 2023-02-10 discussion](https://sourceware.org/pipermail/binutils/2023-February/125983.html) corroborates initial orphan low implied-zero high; commentary not primary ABI. Direct ABI PDF unavailable during follow-up.

R3.3: [MIPS ABI third edition mirror](https://www.uclibc.org/docs/psABI-mips.pdf), printed pp. 4-18–4-20 directly rendered 2026-12-07; original Linux Foundation URL blocked. Pinned historical EE BFD blob 03f8f60576e3b3b95075585dd4e2e8b98c2e93f2 lines 1241–1298 and 5181–5208; [MCLinker pinned 13735032231ff57c72e0b25ac806dfc91bbd25b1](https://android.googlesource.com/toolchain/mclinker/+/13735032231ff57c72e0b25ac806dfc91bbd25b1/lib/Target/Mips/MipsRelocator.cpp), gprel16/hi16/lo16 functions. Arithmetic facts independently implemented; no source imported.

R3.4 [MIPS ABI third edition mirror](https://www.uclibc.org/docs/psABI-mips.pdf) printed pp.4-16–4-20 directly rendered. Historical EE BFD blob 03f8f60576e3b3b95075585dd4e2e8b98c2e93f2 lines 319–380,427–486. [LLVM D10565](https://reviews.llvm.org/D10565), accepted 2015, shifted PC16 implicit addend; [LLVM JITLink MIPS reference](https://www.llvm.org/docs/doxygen/namespacellvm_1_1jitlink_1_1mips.html) corroborates word-scaled branch projection. Independent arithmetic only, no copied code.

R3.4 local GOT: [ABI mirror](https://www.uclibc.org/docs/psABI-mips.pdf) printed p.4-20 directly rendered, [historical EE BFD](https://github.com/GirianSeed/ee-gcc/blob/3d6b34a8b812a350cf0837df78060253b67dd748/bfd/elf32-mips.c#L4813-L4881) blob 03f8f60576e3b3b95075585dd4e2e8b98c2e93f2, lines 4813–4881 and 5365–5384. Independent narrower projection, no code imported.

R3.5 reinspection: [UFE3 peer binding reader, pinned 88d0e29c](https://github.com/idiazraz/ufe3-recomp/blob/88d0e29cf0272bffe5d0e849a9c6937e44d40c68/erx/step2/erx_bindings.py#L68-L110), also lines 11–20: same-name multiple providers and caller rebinding, no version filter in enumeration. Caller policy independently implemented, not asserted as observed Sony behavior.

- **EE-HW** — Sony EE User's Manual v6.0, April 2002, [HTML transcription](https://studylib.net/doc/25813272/emotion-engine-user-s-manual), printed pp.28–31,34–39 inspected 2026-12-07. Separate from EE-CORE. Transcribed field tables and prose reviewed; page-image verification not performed for this mirror. Reference only; no document bytes, images or manual text vendored. Further primary diagrams require an accessible PDF rendition.

- **GS-HW** — Sony GS User's Manual v6.0, April 2002, [HTML transcription](https://www.scribd.com/document/784545197/GS-Users-Manual), printed pp.73–78,94–95,101,111–112,122,132–134,144–146,154,156 reviewed 2026-12-07. Reference only; no manual bytes or images vendored. [Alternate rendered PDF](https://manuals.plus/m/daf72c776f6e27721149f28dc46ad47443e560b22a04f3d8ff4bcf74f254bf12) inspected at the same technical pages plus identity p.2 in I1.2; [scoped acceptance](validation/phase-i1-acceptance.md). Mirror binary identity not independently authenticated.

- **GS-HW supplement** — Sony GS User's Manual v6.0 Supplement, April 2002, 22-page alternate indexed PDF; rendered cover and pp.2,10,22 reviewed 2026-12-07. [I1.2 audit](analysis/phase-i-residual-research.md#i12--supplement-rendered-page-recovery-and-i22-preparation) records exact retrieval route and scope; binary digest remains outstanding; main diagrams reviewed separately in I1.2. No manual bytes redistributed.
- EE-HW additional [PDF mirror](https://manuals.plus/m/55bdc71d3aebc33752a7dad6526b78248b6c258294fcf8a3ebed1f010da22365.pdf), 218 pages, v6.0 April 2002; printed page = PDF index + 1. Rendered pp.17,21,175,182–186,188–189,191–199 inspected 2026-12-07 for R4.5. Earlier R4 findings remain transcription-based until explicitly reverified. Reference only; no manual material redistributed.

EE-HW PDF additionally rendered pp.17,23–24,28,30,42,61,74,175–182,185,197–198 for IPU event/FIFO/conversion and SIF EE DMAC/INTC observations. Other SIF mailbox and software protocol policies retain separate source provenance.

R5.1 independent reported VU hardware evidence: [PS2Recomp issue 165 comment 7071094624](https://github.com/ran-j/PS2Recomp/issues/165#issuecomment-7071094624) and attached output image, inspected 2026-12-07; [Fobes 2024 operand-order control](https://fobes.dev/ps2/detecting-emu-vu-floats). See [R5 numerical audit](validation/r5-numerical-audit.md) for reported ELF/checksum, inspected image identity, exact two reproducible raw pairs and limitations. Additional peer source pins (PS2Float, HardwareTests, ps2-floating-point-rs, eefloat) recorded in the same audit; no external implementation or transcript vendored.

R5.3 Rust reference provenance: [tests/lib.rs at 9182dfdc42971a4e3734d60e2a5aa0bff3d0bf6f](https://github.com/gregorygaines/ps2-floating-point-rs/blob/9182dfdc42971a4e3734d60e2a5aa0bff3d0bf6f/tests/lib.rs), blob d9244f85525f9a7fc677b6514b5f4dba35e735ab; both arithmetic groups explicitly identify adaptation from unknownbrackets/ps2autotests, so no independent hardware observations counted. The 12 representation cases are not hardware arithmetic results.

## Phase G additional references

[Extended source audit](analysis/phase-g-source-audit.md) and [machine-readable revision inventory](../data/comparisons/phase-g-sources.json) pin 17 comparison projects (including the previously screened HardwareTests source). All are reference-only; scoped file-level provenance is recorded in the linked domain audits, not an exhaustive per-file reuse-rights determination. No third-party implementation or game bytes imported. Repository licence metadata is not a reuse grant. The Markdown and JSON pin inventories agree on all 17 repository/revision pairs. Additional supporting source pins (including the separate DVP binutils revision) are identified in the domain audits.

G3 CodeWarrior toolchain evidence: [Decompedia MWCC pinned source](https://github.com/decompals/decompedia/blob/5b34313075b175e923136cb818f3875382610dba/compilers/MWCC.md), blob 75f247164e48ec4d24f08e910f23ddd3f89b6f1f; [CodeWarrior release catalogue](https://daniel-mccarthy.github.io/MW/) inspected 2026-12-07. Secondary public metadata, no proprietary SDK/compiler imported. [G3 audit](analysis/phase-g-mwcc.md) records private metadata-only corroboration and unresolved overlay field interpretation.

G3.1 pinned reconstruction configurations and release catalogue source revision: [CodeWarrior audit](analysis/phase-g-mwcc.md). Build recipes inspected only, not game source or compiler downloads.

G3.3 primary [DWARF 1.1.0](https://dwarfstd.org/doc/dwarf_1_1_0.pdf), UNIX International 1992-10-06, §§4.3–4.4 and Appendix 2; primary extracted text inspected, screenshots unavailable. See [G3 audit](analysis/phase-g-mwcc.md) for scope and peer discrepancy.

## Phase H additional references

[Phase H source audit](analysis/phase-h-source-audit.md) and [version-1 revision inventory](../data/comparisons/phase-h-sources.json) identify 21 distinct pinned GitHub projects. The [H7.4 evidence inventory](analysis/phase-h-evidence-coverage.md) classifies every pin: two executed tool/decoder projects, eleven source-inspected, one file-identity screen and seven candidate identities. The Markdown and version-1 JSON pin pairs reconcile 21/21; [H8 acceptance](validation/phase-h-acceptance.md) preserves the remaining evidence gaps. The PS2Docs fork is deduplicated; the non-GitHub LLVM sources and hpsx64 require exact identity resolution. No proprietary manuals or external implementation imported.

H2.1 LLVM R5900 support merged revision f4b593a792a61a53068f43b83854b39e304c03f9 and ps2max32/llvm development pin c8583461439e7c1fcd32798b99a2d8c75a74b277 recorded in [LLVM audit](analysis/phase-h-llvm.md). Upstream merge and later branch are distinct evidence sources; H2.1 was source-only. H2.3 subsequently ran the pinned contributor LLVM fixture, not upstream GCC/GAS or guest execution.

H3.4 exact Rabbitizer rendering/operand source pins and actual default/forced observations in [decoder audit](analysis/phase-h-decoders.md). H2.3 LLVM release tag ca7933e47d3a3451d81e72ac174dcb5aa28b59d1 lacks R5900 Mips.td feature; use existing contributor pin c8583461439e7c1fcd32798b99a2d8c75a74b277 for optional source build, not a new distinct source project. [LLVM audit](analysis/phase-h-llvm.md) records precise file identities and execution status.

## Phase I residual sources

[I3.1 source audit](analysis/phase-i-residual-research.md) inspects seven exact blobs from the existing spimdisasm, splat and decomp-kit pins. No pin advanced; cumulative 2 executed tool/decoder, 14 source-inspected, 1 file-identity and 4 candidate-only dispositions. H7.4 remains the historical Phase H inventory.

I3.2 [remaining four source screens](analysis/phase-i-residual-research.md#i32--remaining-four-pinned-source-screens): OpenRAC recipes, SDK scanner methodology, OpenGOAL form analysis and exact upstream LLVM feature/erratum source; 13 exact blobs, cumulative 2 executed tool/decoder, 18 source-inspected and 1 file-identity at unchanged pins. No actual new compiler or hardware run.


## Phase I actual peer execution

The existing pinned projects Play!, frno7 QEMU, DobieStation, Iris and PCSX2 are now also actual differential execution sources within the [I6 scoped acceptance](validation/phase-i6-acceptance.md). Exact source revisions, blob identities, original test adapters, build settings and raw artifact hashes are in the [peer execution audit](analysis/phase-i-peer-execution.md). No peer implementation is vendored or redistributed in the reference; optional workflows fetch the pinned sources independently. Evidence is differential, not physical; no automatic independence or reuse-rights inference.

## Phase I8 historical integer evidence

The existing [ps2autotests pin](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3) was not advanced. [I8 acceptance](validation/phase-i8-acceptance.md) records exact blob checks and 816 historical scalar/MMI result comparisons on both platforms. The source/setup distinction between scalar low64 and packed full128 is preserved in the [evidence audit](analysis/phase-i-physical-evidence.md). These are existing published expected transcripts, not new console runs. No upstream source or transcript content vendored.

I2.4 [historical compiler audit](analysis/phase-i-historical-compilers.md): exact public PS2DEV GCC 3.2.3 patch blob d05fc369bfbf9e8e9756a7f05ee353f03b0c5de0 at 33030016e8d4d4f95ec62b0e088361c3cbe9aca3 and OpenRAC public build recipe blob 60056aab44d3dba64102439723204d9afe6b683d. Source-inspected target/loop policy, actual original 28/28 object fixtures verified in [I2 acceptance](validation/phase-i2-acceptance.md); commercial compiler attribution remains secondary, no binary import.

## Phase J additional references

[Phase J source audit](analysis/phase-j-source-audit.md) and [version-1 inventory](../data/comparisons/phase-j-sources.json) reconcile eleven exact pins; hpsx64 remains unresolved. Ten pinned projects have scoped executable evidence, ARMSX2 is source-inspected only. orbum and ARMSX2 are PCSX2 derivatives; OpenVCL fork lineage is explicit. No independent architectural vote inferred from related projects.

- [J2 discovery and signatures](analysis/phase-j-discovery.md): BozoEngine, ps2-port-engine, web-recomp isolated executions; native scoring and captured-window evidence.
- [J3 VU compilers](analysis/phase-j-vu-scheduling.md): Oxide VCL/OpenVCL actual output with independent bounded listing evaluation; unresolved Q timing and additional-read observations.
- [J4/J5 peer and host audit](analysis/phase-j-emulator-arm64.md): MAME isolated headers, Chonky timers and orbum division adapter; ARMSX2 source findings and original AArch64/QEMU experiments are separate.
- [J6 capture and replay](analysis/phase-j-replay.md): Bozo actual reader and generated replay, explicit external effects and chaining; native consistency contract independent.
- [J7 assembly and formats](analysis/phase-j-assembler.md): exact naken_asm and ps2build DVP/SRX output, negative observations and native inspection.

[Integrated Phase J acceptance](validation/phase-j-acceptance.md) records current CI and independently checked artifacts, not a new full-emulator or physical hardware claim. Exact source pins remain unchanged; no peer implementation vendored.

## Phase K additional references

[hpsx64 v0500 source identity](analysis/phase-k-guest-evidence.md): official SourceForge v0500 archive SHA-256 verified in remote CI, 320 source-file identities recorded; downloaded inventory artifact digest/CRC independently checked. GPLv3 project metadata, reference-only. No source execution or architecture finding yet.

Permanent [63-file PS2 source inventory](analysis/hpsx64-v0500-ps2-inventory.tsv) retained from verified hpsx64 archive metadata.

K3.1 reuses the existing exact PCSX2 and R5900 runtime pins for conditional VI backup versus current operand visibility; see [guest evidence audit](analysis/phase-k-guest-evidence.md#k31--conditional-vi-visibility-versus-current-vi). Actual isolated comparison passed 2160 conditional controls and current JR/JALR; no new source pin or physical claim.

Phase K1/K4 [hpsx64 v0500 content screen](analysis/phase-k-guest-evidence.md#qualified-hpsx64-screen-result): exact archive identity retained; six verified files, 3809 identifier/line coordinates and qualified INTC operator locations. Source lexical corroboration only, no full semantic or executable comparison. Archive and output digests recorded in audit.

Phase L reuses the exact hpsx64 v0500 archive and INTC file pin for an optional isolated-expression comparison; see [Phase L audit](analysis/phase-l-peer-evidence.md). No new source pin or whole-handler claim.

Phase L1 executable hpsx64 INTC evidence: five exact raw-mask statements and exact line-327 pending condition, isolated adapter and independent result recomputation; no full handler, physical result or upstream code redistribution. See [L1 audit](analysis/phase-l-peer-evidence.md).

Phase L2 reuses pinned QEMU, Play! and PCSX2; exact new COP0.cpp/R5900.h blob identities and executable witness coordinates are recorded in [Phase L audit](analysis/phase-l-peer-evidence.md#l2-executable-results). No pin advanced, no upstream code vendored.

Phase L3 reuses existing exact PS2SDK, title-specific ERX prelinker and PCSX2 pins; exact body, helper, header and source identities are recorded in [Phase L audit](analysis/phase-l-peer-evidence.md). Original source isolated temporarily at CI execution, no upstream code retained in the repository or evidence artifacts. [Phase L acceptance](validation/phase-l-acceptance.md) records final scope and limitations.

Phase M reuses [pinned Zword 13399e636](https://github.com/sai2fast/zword/tree/13399e63690f8a15fdede1657a841b2aa420dcf6). [M1 exact source inventory and rights screen](analysis/phase-m-zword-source-audit.md); [M4 actual decoder evidence](analysis/phase-m4-zword-decoder.md) records exact source blobs, locked Rust toolchain, original artifact digests, corrected native corpus and offline operand report. M4.4 reuses the original actual peer stream; no new peer execution or source pin.

[M9.1 boot provenance](analysis/phase-m9-boot-provenance.md): pinned Zword ISO/BOOT2 source inspection plus ECMA-119 fifth edition (December 2024) primary-format review; PS2 boot syntax secondary evidence only. No new peer execution or private disc input.

[Final Phase M acceptance](validation/phase-m-acceptance.md): 18 original Zword pins, both ISO/BOOT2 pins, five binutils and two PS2SDK blob identities rechecked; four actual peer artifact IDs/reported digests reconcile with prior verified records. No new primary review or archive byte authentication in the final metadata audit. Source-inspected boot policy is not executed BIOS evidence; actual Rust runs remain limited to the recorded original synthetic decoder, flow and discovery workloads.


## Phase N candidate revision review

[N1 initial delta audit](analysis/phase-n-upstream-refresh.md): [ps2-web-recomp candidate 36006f7](https://github.com/snuri00/ps2-web-recomp/tree/36006f7001ed00bfb3db56916ec21c93274874c9), 11 commits ahead of unchanged Phase J executed pin d8a0a452274447b8e1da984bba1a82f7716e3e8f. Scoped source and compare-patch observations only; no new execution, reuse rights or replacement of existing pin. Other Phase N candidates require separate review.

N1.2 exact old/new isolated FlagPipe bodies executed locally with original adapter; both source-slice SHA-256 verified, 110 observations independently checked. Full pinned-header extraction and remote optional gate pending. [N1.2 comparison](analysis/phase-n-upstream-refresh.md#n12--isolated-clip-visibility-comparison-local-result). No prior pin advanced, no peer source imported.

N1.2 scoped acceptance: optional peer actual execution and authenticated report artifact 16223367407, exact local parity; primary EE-VU v6.0 printed pp.40,45,75,150 rendered rechecked 2026-12-08. N1.3 exact ELF reader pins and original native fixtures recorded in the [Phase N audit](analysis/phase-n-upstream-refresh.md); new peer execution pending. Historical source pins unchanged.

N1.3: both exact pinned web-recomp ELF readers executed, 16/16 original fixture executions, authenticated artifact 16224216055 and native parity. Updated constructor-window heuristic source-inspected only (recomp/main.cpp fd845e1841876e8805485520ff45fb7743a8374c); retain existing MWo3 profile ambiguity and prior pins. [Audit](analysis/phase-n-upstream-refresh.md#n13--executed-elf-comparison-and-overlay-profile-disposition).

N1.4 [primary/source DMA boundary audit](analysis/phase-n-upstream-refresh.md#n14--primarysource-dma-and-vif-boundary-comparison): rendered EE-HW pp.44–45,73–74,78,140,144 rechecked; exact old/new dmac.cpp blobs 494c8dd0d7912b8a2b1bb4e4ae19101352545aa4/557a6aa813eefe1b149402f7cfa4ea3c6ede36f5. Native capacity controls and isolated peer gate passed; authenticated artifact 16226560387, 156 peer cases and 160/160 verified rows. Prior pins unchanged.

N1.5 source-only initial review at 36006f7001ed00bfb3db56916ec21c93274874c9: system.cpp ae4859be8154fa39ca695b3ab93a2b30d3e5c733, kernel.cpp f5cafccefcc26714d6a5a466cb7292834f4e1b14, dispatch.cpp 4ab74d14f9e6193abf5c9c4376f4869a7da8dd2f and vu_micro.cpp 1942a9a4ba8f69e1bc9d342c4fd93ece23b447e0. See [N1.5 initial audit](analysis/phase-n-upstream-refresh.md#n15--initial-executable-lifecycle-and-vu-feedback-source-review). No new peer execution or blanket pin advancement.

N1.5.1: authenticated candidate system.cpp ae4859be8154fa39ca695b3ab93a2b30d3e5c733, unchanged lines 376–461 executed in isolation against ten original lifecycle fixtures. Strict Release/ASan/UBSan parity and artifact 16226198231 independently verified; explicit adapters supply disc, registry and kernel effects. [Acceptance](analysis/phase-n-upstream-refresh.md#n151--isolated-execution-results). No full peer or BIOS execution; historical pins unchanged.

N1.5.2 both historical/candidate vu_micro.cpp blobs executed in isolated lookup/candidate comparison, 288/288 rows across Release and sanitizer; artifact 16225668003 independently verified. Candidate inspected within all N1 scopes, no wholesale replacement of d8a0a452 historical execution identity. N2 candidate cabra-lat/ps2-fortran 8ad877fb783d15f76a481ec9acdb3514fccc7d4b, historical G3/G7 pin 8ad8291404b542db310d9669a0ce06e7ed365ba2 retained; no repository licence metadata established. [Phase N audit](analysis/phase-n-upstream-refresh.md#n2--initial-delta-screen).

N2.1: five exact candidate Fortran microcode modules authenticated and numeric words executed in existing native bounded VU1 model; 38 complete arithmetic and ten copy refusal cases per build, artifact 16225069322 independently verified. No Fortran runner, compiler, DMA or hardware execution, no vendoring or pin change. N2.2 source inspection of scripts/vu1pp.f90 a3aa36c13124a2c09df712ded1d61f76dd13c3dd and PATCHES/0019-gcc-fortran-vu-sentinels.patch 95bd740d99e01ec528c4a4cebfbf92979cbd49da begun. [Audit](analysis/phase-n-upstream-refresh.md#n21--executed-kernel-results).

N2.2 exact pinned vu1pp executed on host in two compiler configurations: 54 verified report rows, artifact 16228061464, source blob a3aa36c13124a2c09df712ded1d61f76dd13c3dd. N2.3 full upstream tests/MATRIX.md blob 6682f0a950d784f742332f1b1bdafff48ed69421 reports test_vu1_kernel real hardware PASS 0.24 s, emulator NOT RUN; earlier build-PASS wording corrected. No authenticated raw console transcript, GCC patch build or new VU compiler execution. [Audit](analysis/phase-n-upstream-refresh.md#n23--evidence-reconciliation). Historical G3/G7 pin unchanged.

N3 candidate libretro/parallel-ps2 d980c633b4860accb197d48e193c04250eba8756, historical H6 b21c33b45cfd72a6c81e651a44e2ed38fbd604d9 retained. Candidate C89 renderer shuffle/emulation code and upstream C++ parity driver source-inspected; optional exact-checkout gate pending. [Audit](analysis/phase-n-upstream-refresh.md#n31--exact-delta-and-parity-scope). Repository H6 GPL-3.0 metadata; relevant headers and reference source retain LGPL notices. No vendoring, licence selection or hardware claim.

N3.1 candidate exact-checkout C/C++ parity 120000 draws, artifact 16227157590 verified; N3.2 authenticated isolated GS helper bodies executed in two builds, artifact 16228926749 verified, exact summary parity. Shader predicate source OpenGL 2178ad8f98db8cd0fd13bf525a888e91c288ad02 and Vulkan b3feb3a8352014ffaea30930de0eedecc89512b6 inspected, not executed. No renderer-specific import, hardware claim or historical pin advance. [Audit](analysis/phase-n-upstream-refresh.md#n32--executed-projection-results).

N4 candidate llvm/llvm-project 00510f03a57c9b917d34dcc97796c224e829cea4, historical H2/I2 35809df27db6549d657b67e8c84a4df88cae6cf5 retained. Contributor ps2max32/llvm c8583461439e7c1fcd32798b99a2d8c75a74b277 unchanged. Source-screened MIPS I delay-slot and explicit relocation changes; optional pinned two-revision compiler/MC execution pending. [Audit](analysis/phase-n-upstream-refresh.md#n41--llvm-mips-delta). No mandatory compiler dependency or source imports.

N5 candidate luisbraganca/ps2n bd2857e7a4c355b48a5e64c7f11861757cfd0da0, historical G7 ec77c75d431152d13c9df80ad9989a1d280cabe0 retained; repository GPL-3.0 metadata. Source-screened new pause-menu capture/compile/module replacement; upstream v0.10 release records refer to 888c9f793c303477ed2333964df78fdfcb4a54d0, not the later documentation head. No release binaries or raw session logs authenticated, no new code imported. [Audit](analysis/phase-n-upstream-refresh.md#n51--initial-ps2n-010-delta-screen).

N5.2 exact candidate ps2n menu coordinator and headers authenticated, unchanged implementation executed with original supplied effects: 84 verified rows, artifact 16229278547. Runtime provider and loader remain source-inspected. No actual child or guest execution, source import or historical pin advance. [Audit](analysis/phase-n-upstream-refresh.md#n52--executed-coordinator-results).

N5.3 exact ps2n EE/IOP/VU helper bodies authenticated and executed with original synthetic layouts and inert callable identities; 170 combinations per build, 194 verified report rows, artifact 16229593903. Actual loader/guest/worker execution absent, historical pin unchanged. [Audit](analysis/phase-n-upstream-refresh.md#n53--executed-provider-results).

N4 corrected two-revision LLVM toolchain gate 48291759383 passed, sealed historical/candidate caches, artifacts 16277701756/16278686437 independently verified. N5.4 actual isolated Linux publication helpers passed 288 verified report rows, artifact 16277691689; all N5 component evidence bounded to supplied effects and synthetic layouts. No historical pin advance, imports or hardware claim. [N4 audit](analysis/phase-n-upstream-refresh.md#n42--corrected-compiler-execution) · [N5 audit](analysis/phase-n-upstream-refresh.md#n54--executed-publication-results).

N6 candidate TheBozos/BozoEngine 41269d320d86714af40e2df57c3066c54173d6a1 (observed master, release 0.7.50 merge), historical J2/J6 cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d retained. Exact comparison 67 ahead/0 behind, 74 files. Separate PS1 R3000A profile, existing EE analysis/emitter absent from changed paths. Source-inspected only; no new peer execution, imports or licence change. [Audit](analysis/phase-n-upstream-refresh.md#n61--exact-bozoengine-delta-screen).

N6.2.1 actual candidate PS1 helper header compiled unmodified in two configurations; 8704 rows each passed and artifact 16283501234 independently verified. Isolated RAM and arithmetic only; no implementation import, historical pin advance, PS2 IOP execution or new architecture verdict. [Audit](analysis/phase-n-upstream-refresh.md#n621--executed-helper-results).

N6.2.2 pinned BozoEngine standalone R3000A C++ profile executed to generate 12 original synthetic code cases, then generated code executed against controlled adapters, 24 selected-state rows verified; separately four upstream same-lineage fixtures, 12 normalized output pairs independently checked. Artifact 16285140966 authenticated. No native import, pin advancement or full runtime/physical claim. [Audit](analysis/phase-n-upstream-refresh.md#n622--executed-generated-code-observations).

N6.3 accepted within scope: integrated Linux 48302211426 actual 168/168, historical 816/816 and both consumers; metadata 48302569804 passed, both job logs inspected. Both evidence archives rechecked locally: 8704 unique helper inputs and byte-lane/integer expectations, 12 translation fixture hashes/word inventories/hazard counts and selected-state expectations, exact Release/sanitizer parity and 12 normalized upstream output pairs; outer digests and ZIP CRCs match. No new peer or physical execution, no native changes, historical pins unchanged. N7.1 initial exact comparison: Play! 1f27232772e484bfb79364b751b84f41f4c87481 to c15873b58aeaa6ae6dd0e2886b6d4804afa9c76d (3 ahead/0 behind, 4 paths); parent 62b273f900c841460d09d9957284ef0d2cf19728 to bf452cab75bc5f739662b04eedc08df737a2cbe6 (3 ahead/0 behind, 267 paths); R5900 5493a60a04d8483de0f90c64d47806e4b40bc755 to 753c30508096dfe64552fef0816338d9b0e0cfe8 (3 ahead/0 behind, 34 paths). Parent historical/current R3000A gitlink and live main all b9133c7cd7ab4685ccc1c3c8e6f9cf011b708a4c; parent current R5900 gitlink 75d7273324a2873b2ab36db254e7d6e8130a24e5 is distinct from candidate standalone main. Relevant Play! ELF destination range and R5900 symbol/section stride changes source-screened; parent discovery interface and remaining changed sources require follow-up. No new executable comparisons. Historical comparison pins and parent gitlinks retained, candidates are inspection identities only. [Audit](analysis/phase-n-upstream-refresh.md#n71--initial-play-and-own-project-exact-delta-screen).

N7.2 optional standalone candidate R5900 ELF loader / native reference valid stride comparison queued; exact pins retained, parent evidence attribution source-inspected, no execution claimed yet. [Audit](analysis/phase-n-upstream-refresh.md#n72--valid-elf-stride-comparison-and-parent-interface).

N7.2 optional 48303972733 at f7a8cb1 (job 148303386280 actual logs inspected): upstream focused 16/16 passed, 36 original valid ELF32 inputs, 144 symbol rows per implementation, 288 common projected rows matched independent expected values. Artifact 16284227804 (28844 bytes, SHA-256 6052ad69c9bf78bfc9e990d8386109d46abd178b6cf754aea120d579e64b3ad6) independently downloaded and verified locally: ZIP CRC, both revisions, all 36 input hashes, raw ELF header/section/symbol records and all 72 projection files against independently reconstructed expected values. Upstream 16/16 confirmed by actual test log and archive. No historical loader run, invalid input test, guest execution, full parent execution or native change. Integrated Linux 48303972717 remains pending log verification. Historical R5900 and parent pins retained, candidate standalone source not substituted for current parent gitlink. [Audit](analysis/phase-n-upstream-refresh.md#n72--executed-valid-elf-results).

N7.2 integrated Linux 48303972717 passed actual 168/168 CTest, historical 816/816 and both package consumers (job 148303386535 logs inspected). N7.3 re-screened remaining G/H/J manifest records and primary GitHub catalogue pins, with R3000A gitlink separately. Additional candidate changes in GCC, MAME, ARMSX2, PCSX2 and Zword; historical EE GCC branch unchanged. Play! CSO/ISZ and ARMSX2 presentation changes scoped out of ISA/lifting qualification; GCC MIPS backend/test and MAME MIPS CPU subtree identities unchanged. PCSX2 VU MAC dependency/publication and Zword 0.2.0 shared-analysis deltas require targeted follow-up before N7 acceptance. No new executable results. Exact additional source pairs and unchanged subtree identities recorded in [N7.3 audit](analysis/phase-n-upstream-refresh.md#n73--remaining-upstream-inventory-and-relevance-screen). No historical pins advanced, no code imports.

N7.4.1 source review: both exact VUops.cpp blobs inspected. Candidate adds independent MAC descriptor bit and gates ordinary elapsed-time arithmetic STATUS merge; forced drain and unconditional MAC snapshot publication unchanged. Native optional FMAC effects already exclude ABS/MAX/MINI. N7.3 metadata actual logs verified (1272/1273, known RSQRT residual retained). No new executable or physical evidence; N7.4.2 directed descriptor/ordinary-versus-forced retirement qualification next. [Audit](analysis/phase-n-upstream-refresh.md#n741--pcsx2-macacc-descriptor-and-retirement-source-review).

N7.4 scoped acceptance: corrected [peer 48309995157](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48309995157) and [Linux 48309995293](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48309995293) at c872b9667145f9034a8977fdb52af5ecb9c33a7b passed actual logs (jobs 148324308331/148324309305). Each of four reports verifies 3040 descriptor and 192 retirement rows, 12928 total; both revisions exact Release/sanitizer parity. Artifact 16288217064, SHA-256 239bfedabf5ce5137a583e984cf4d48caaf02de740c64c40b4bb80c097dec395, 48136 bytes, downloaded and independently checked: ZIP CRC, nine manifest hashes, reference/peer revisions, every coordinate and ACC/MAC marker and retirement state, report parity. Across revisions 2304 descriptor differences (only VIwrite/MAC bit), 16 ordinary retirement differences (only STATUS), zero forced drain differences. Linux 168/168 CTest, historical 816/816, source-observed and integrated EFU each 208/208, FDIV 1284/1284, CLIP 28/28, both consumers. Mathematical EFU 141/208 retained. Existing native timed flag effect model retained; no hardware or full peer arithmetic claim. Package 0.1.0, interface/interchange 1; no library or CLI source changes in N7.4. Windows deferred. N7.5 remains outstanding.
