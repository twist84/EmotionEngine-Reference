# Phase H — Additional architecture, toolchain and analysis research

Owner authorised 2026-12-07, after scoped Phase G acceptance. Keep existing acceptance and version-1 interfaces. This inventory records candidates and exact identities, not technical completeness. See [machine-readable pins](../../data/comparisons/phase-h-sources.json).

## Source identity inventory

| Repository | Exact revision | Licence metadata | Scope |
| --- | --- | --- | --- |
| [ninjadynamics/PS2Docs](https://github.com/ninjadynamics/PS2Docs/tree/3a6e97416b0e23c4e94288515adef521cf077682) | `3a6e9741` | Not established | H1/H6: Manual archive and reported renderer lessons |
| [OpenRAC/rac1-decomp](https://github.com/OpenRAC/rac1-decomp/tree/df077d6cb2aec583375d460103fcf2f4fe6dabad) | `df077d6c` | GPL-3.0 | H2: Toolchain recipes only; no game code |
| [kira-502/decomp-kit](https://github.com/kira-502/decomp-kit/tree/3ae9a231d887f187617e25756c7fa866703fa5a1) | `3ae9a231` | CC0-1.0 | H2/H4: Compiler and overlay tooling |
| [Decompollaborate/rabbitizer](https://github.com/Decompollaborate/rabbitizer/tree/724a49a5b4dbfb99f1a9e6992e63964fd29c90c8) | `724a49a5` | MIT | H3: R5900 selectors and operands |
| [Decompollaborate/spimdisasm](https://github.com/Decompollaborate/spimdisasm/tree/999252b56aa8c40a2da51626d30cff22a5a03692) | `999252b5` | MIT | H4: Symbol, relocation and overlay observations |
| [ethteck/splat](https://github.com/ethteck/splat/tree/b35a4414b31725c3b3f423829427b08ccde119dc) | `b35a4414` | MIT | H4: Segmentation and toolchain profiles |
| [LostTemplarRH/sce-symbol-scanner](https://github.com/LostTemplarRH/sce-symbol-scanner/tree/211920996aa3655dcd9e8fd5ddeded90ca6caccb) | `21192099` | Not established | H4: SDK recognition methodology only |
| [open-goal/jak-project](https://github.com/open-goal/jak-project/tree/acf0c39262c03b9df5f4e2b7ff377c593cd2ae88) | `acf0c392` | ISC | H4: Decompiler analysis; no game assets |
| [SandstoneDev/PS2RC](https://github.com/SandstoneDev/PS2RC/tree/8cd56bb6feee32f963d6e430ff0eda85565d1005) | `8cd56bb6` | NOASSERTION | H7: Differential fixtures |
| [frno7/linux](https://github.com/frno7/linux/tree/82c5894db8469566d45c7f45bf4d3f230ce3da3f) | `82c5894d` | NOASSERTION | H5: R5900 kernel and MMU |
| [frno7/qemu](https://github.com/frno7/qemu/tree/5f48e76da75409ac7aa23716c8a626d8f40539ef) | `5f48e76d` | NOASSERTION | H5/H7: Scalar execution peer |
| [Arawn-Davies/kernelreloaded](https://github.com/Arawn-Davies/kernelreloaded/tree/9619ab7d6846baaba63c9b4037e7eb2e3774feb2) | `9619ab7d` | GPL-2.0 | H5: Boot and kernel interface evidence |
| [andruxaster/ps2-linux](https://github.com/andruxaster/ps2-linux/tree/4e5c36b4666d28a0917078420fc2bc02ef494f4d) | `4e5c36b4` | Not established | H5: Modern PS2 Linux policy |
| [TamaribaEmu/OpenPS2BIOS](https://github.com/TamaribaEmu/OpenPS2BIOS/tree/85646a49cbf69137389b972fb2eb9c7d104d8ba3) | `85646a49` | MIT | H5: Open kernel service observations |
| [m7kor/Zmbor](https://github.com/m7kor/Zmbor/tree/d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4) | `d3d91a1e` | GPL-3.0 | H6/H7: PS2Recomp lineage; compare changes, not independent vote |
| [libretro/parallel-ps2](https://github.com/libretro/parallel-ps2/tree/b21c33b45cfd72a6c81e651a44e2ed38fbd604d9) | `b21c33b4` | GPL-3.0 | H6: Runtime/JIT and scheduling policy |
| [ps2dev/gsKit](https://github.com/ps2dev/gsKit/tree/19e43bcfb40a1ab76feab170385334122e0fe648) | `19e43bcf` | NOASSERTION | H6: GS packet and memory management |
| [ps2dev/ps2gl](https://github.com/ps2dev/ps2gl/tree/881fbae441c69ef1c8b40316e4054b670d364abc) | `881fbae4` | LGPL-2.1 | H6: VU1 rendering and DMA submission |
| [gcc-mirror/gcc](https://github.com/gcc-mirror/gcc/tree/82bc3811be13a463e147c69989f4d4728a14c714) | `82bc3811` | GPL-2.0 | H2: Upstream MIPS backend |
| [llvm/llvm-project](https://github.com/llvm/llvm-project/tree/35809df27db6549d657b67e8c84a4df88cae6cf5) | `35809df2` | NOASSERTION | H2: Upstream comparison baseline, not R5900 fork |

| [ps2max32/llvm](https://github.com/ps2max32/llvm/tree/c8583461439e7c1fcd32798b99a2d8c75a74b277) | `c8583461` | NOASSERTION | H2: R5900 contributor development branch |

21 distinct GitHub projects pinned. 4kbyter/ps2docs is a fork at the same exact revision as ninjadynamics/PS2Docs; not a second independent source. Upstream LLVM main is a comparison baseline only, not the R5900 implementation.

## Pending external identity resolution

- [R5900 LLVM fork](https://git.techwritescode.dev/ps2/llvm) and [toolchain](https://git.techwritescode.dev/ps2/llvm-toolchain): search-visible short revisions 1367a01416 and 2c02d4f3f8, respectively, but direct endpoint access failed. No exact branch SHA established. Toolchain README snippet points to a new GitHub repository; resolve it before technical audit.
- [LLVM PR 176666](https://github.com/llvm/llvm-project/pull/176666): verified merged 2026-01-28 at f4b593a792a61a53068f43b83854b39e304c03f9. See [H2.1 audit](phase-h-llvm.md) for exact source inspection and distinction from later development branches.
- [hpsx64](https://sourceforge.net/projects/hpsx64/): GitHub mirror lookup returned 404, SourceForge lists versioned source archives; require exact archive digest or revision before comparison.
- No source downloaded or vendored. No claim of per-file rights, independence or implementation features merely from identity.

## Initial H1 primary documentation scope

[PS2Docs pinned archive](https://github.com/ninjadynamics/PS2Docs/tree/3a6e97416b0e23c4e94288515adef521cf077682), README blob c8ddc2b4710938d3388a2c4427d066fec6625c5f, lists the following additional candidate primary material. Tree blob identities verified, not PDF bytes or rendered pages.

| File | Git blob SHA | README page count |
| --- | --- | ---: |
| GS_Users_Manual.pdf | 438d664114ac209efed19a22ede7352cb1a548d6 | 177 |
| GS_Users_Manual_Supplement.pdf | 3f8aad2992daae09b47390ab62eb60c50b783451 | 22 |
| EE_Overview_Manual.pdf | 7a8e8e97059655e54e97d4adf0948861cb0fecd0 | 65 |
| vu-instruction-manual.pdf | 1089ea2dfe2b068d55cdba7cc1f310331fea3b86 | 129 |
| SPU2_Overview_Manual.pdf | 6044916cfedce3e99686f1a7bf3563775651c896 | 80 |

Direct PDF endpoints for both GS documents and [alternate supplement PDF](https://manuals.plus/m/352ff1e8ac7d4c0c5c389ac98c0ec06db48384b48d0b4cc02192502c630281d8.pdf) were unavailable to the rendering tool. Do not count as rendered primary audit. Existing transcription-based GS evidence remains unchanged. Compare page numbering and revision before using the copies. SPU2 stays limited to EE-facing system interfaces, not expanded audio emulation. The archive credits its TM2 notes to OpenKh; trace to upstream before interpreting. No proprietary documents copied.

## Initial H3 Rabbitizer source inspection

See [decoder audit](phase-h-decoders.md). Pinned source contains VIADDI, VSQRT and both interlocked/noninterlocked QMFC2/QMTC2 identities. Do not presume historical issue reports remain reproducible. Actual H3.2 differential completed: 387/387 identities, 11981 words, 2648 retained difference rows, pinned peer CI 47857867489 passed. See decoder audit for triage and scope; no decoder changes.

## H2.1 LLVM source review

[Upstream merge and contributor development pin](phase-h-llvm.md): verified historical merged support, scoped soft-float, atomic lowering restriction, conservative same-block short-loop policy and 12 negative assembler expectations. No actual LLVM execution or reference model change.

## H2.4 GCC source screen

See [pinned GCC audit](phase-h-llvm.md#h24--pinned-upstream-gcc-source-screen) for scalar selection predicates, assembler-managed short-loop policy and reused compiler real format. Seven exact source blobs inspected; no GCC execution, no imported implementation or new hardware claim.

## H5 kernel and MMU source screen

Five pinned projects inspected; see [H5 audit](phase-h-kernel-mmu.md). R5900 kernel policy, generic R4000 peer model, assembler overrides and service conventions remain distinct from primary CPU constraints. No kernel boot, QEMU execution or hardware claims.

## H6 graphics submission source screen

[H6.1 device/runtime audit](phase-h-device-runtime.md) records seven pinned gsKit/ps2gl source blobs and scoped DMA/cache, GIF, GS completion and VU1 submission observations, plus an independent synthetic stream fixture. No executed peer or physical timing evidence.

[H6.2 runtime audit](phase-h-device-runtime.md#h62--runtime-lineage-and-observation-boundaries) adds fourteen pinned source/document blobs across parallel-ps2 and Zmbor; distinguish PCSX2/PS2Recomp lineage, SIF endpoints, IPU command/DMA, cache shortcuts, VIF/worker visibility and raw-GIF ordering. Source-only comparator precondition witness H6-D1; no peer run.

## H7.4 evidence disposition

[Evidence coverage inventory](phase-h-evidence-coverage.md) maps all 21 catalogue pins to documented Phase H evidence: two executed tool/decoder fixture projects, eleven source-inspected projects (including four exact PS2RC harness blobs), one manual archive file-identity screen and seven candidate identities at their catalogue revisions. H7-D1 equal incomplete-result comparator precondition witness is source-only. No new peer execution or physical evidence.
