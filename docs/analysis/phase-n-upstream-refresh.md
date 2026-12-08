# Phase N — upstream revision refresh, N1 initial source screen

Owner-authorised on 2026-12-08 after outgoing diagnostic acceptance at 5727d25. Historical source identities and executed evidence remain fixed. New revisions are candidate inspection pins, not replacements for prior executable gates.

## Programme

| Stage | Scope |
| --- | --- |
| N1 | ps2-web-recomp: VU flag timing, ELF/overlay range, DMA/VIF, launch and feedback |
| N2 | ps2-fortran: VU kernels, toolchain annotations and evidence provenance |
| N3 | parallel-ps2: GS shuffle and test evidence |
| N4 | LLVM: MIPS backend changes |
| N5 | ps2n: version 0.10 execution and compilation lifecycle |
| N6 | BozoEngine: R3000A and shared lifting changes, distinguish PS1 scope |
| N7 | Play! and own-project ELF/interface deltas; low-priority other changed sources |
| N8 | Reconcile exact revisions, evidence, directed tests and acceptance |

No mandatory third-party dependency, production changes or physical hardware prerequisite. Use pinned source review and original synthetic comparisons; never infer hardware correctness from a peer title-specific workaround.

## N1.1 — exact delta and reference gap triage

[Comparison](https://github.com/snuri00/ps2-web-recomp/compare/d8a0a452274447b8e1da984bba1a82f7716e3e8f...36006f7001ed00bfb3db56916ec21c93274874c9): ahead 11, behind 0, 20 changed files. Base d8a0a452274447b8e1da984bba1a82f7716e3e8f remains the Phase J executed evidence pin. Candidate 36006f7001ed00bfb3db56916ec21c93274874c9. Repository MIT metadata from Phase J, no new per-file reuse audit or imports.

| Commit | Scope | Disposition |
| --- | --- | --- |
| 54a9f7785cdbc159cb7b63a06aac09e46e56ee83 | CLIP visibility | distinct timing model to compare |
| e8d5bba6e97ae754c7c13ed05b47f48347ecc6ba | VU feedback | separate translated/JIT availability evidence |
| f203e0e62bc1e7acf6c69297d94d781f31116d3e | Host input | out of reference scope |
| adaa97df485c45854b0dfd00ad48bf55929ded2d | ELF text fallback | range evidence, not instruction ownership |
| 738d04c2b3c483d5aa796dab873ae4d0011c7cf9 | SPR TTE | explicit transfer ordering candidate |
| 1f4f07cdb5b242f4ee7de2821b91da387b5b6ddc | Overlay constructor boundary | title-specific policy, further source review |
| 9d9be407fb02b92df09dd84a6f1dc5cbf11316a9 | CLIP merge | do not count as independent evidence |
| d98d21a2f7d0154f61488e2602fbf1a2862fd40d | VU feedback merge | do not count as independent evidence |
| 93a6847284640e59fd9ac97b46ccd3bcbf2261d8 | VIF terminal DMA | queued-word capacity policy |
| 33d0d83815be1c7e0fb52e19dd01c08b1273a433 | LoadExecPS2 | model transition, not BIOS observation |
| 36006f7001ed00bfb3db56916ec21c93274874c9 | LoadExecPS2 restart/handler | model policy and explicit limits |

### N1.2 planned — CLIP chronological visibility discriminator

[vu_ops.hpp](https://github.com/snuri00/ps2-web-recomp/blob/36006f7001ed00bfb3db56916ec21c93274874c9/runtime/include/ps2/vu_ops.hpp#L495-L580), blob cc5b017f2d2566c2d9887450f3a6b0d6888cc535, lines 495–500,538–542,566 onward: eight-slot history, chooses latest eligible effective timestamp rather than latest inserted eligible record. Delay for CLIP four cycles; source models FCSET immediate through backdated timestamp. Equal timestamp retains most recently inserted slot by reverse traversal and strict greater-than comparison. [New peer test](https://github.com/snuri00/ps2-web-recomp/blob/36006f7001ed00bfb3db56916ec21c93274874c9/tests/vu_clip_flag_test.cpp), compare response blob 912fc7aff03b993ec9df7f38f04f9ce826d4dadd, reports five intended checks: two CLIPs then FCSET, immediately following read and later read 0x041; standalone FCSET immediate 0x123; three-cycle early CLIP retains 0x123; fourth-cycle visible 0x48c2. Test source inspected via exact compare patch, not executed. The peer comment cites a game use case, not a hardware transcript.

Existing native [F2.15 audit](../isa/vu-flag-audit.md) and tests/vu_micro_execution.cpp blob b6680039edf312271271197421984f4b40d9b21d lines 408–429 explicitly model adjacent CLIP/FCSET at chronological *nominal retirement*; CLIP followed by FCSET gives 1 at T=4 and 0x1234 at T=5, reverse order gives 0x1234 then 0x48d01. Thus FCSET's modeled visibility time differs from the peer immediate write. The new peer also stores precomputed full CLIP history rather than proving that every queued history update agrees with native accumulation at retirement. Do not change native timing or reclassify historical 28/28 CLIP reads without a discriminating test and primary evidence. Next run isolated old/new peer against original synthetic controls: both adjacent orders, FCSET before pending CLIP retirement, same effective timestamp, same-pair priority separately, reads immediately before/at/after retirement and independent stalls; compare native exact raw-pair path. Ring capacity and timestamp wrap outside initial scope.

### N1.3 planned — ELF and overlays

[recomp/elf.cpp](https://github.com/snuri00/ps2-web-recomp/blob/36006f7001ed00bfb3db56916ec21c93274874c9/recomp/elf.cpp#L52-L76), blob 64a4b5ab2825b2a5152d1921a7ee52146ba45f52, lines 52–75,110–116: for PROGBITS with usable section-string-table index, keep named .text if nonempty; otherwise compute an envelope spanning nonempty SHF_EXECINSTR sections with an executable file-backed starting address. This is not proof of executable coverage of every intervening byte or full section extent. Native r5900_elf_profile.hpp blob ef5c2e7c3b9be3b59481af67b9999ba7c5b83725 lines 67–123 retains per-section name/flag hints, allocation, file backing, complete unique mapping and offset agreement, with DVP/compression separation. entry_audit.hpp blob e0bba952ba62bd974f66821613816cf2a9429ef6 lines 419–445 retains conflicting section evidence. No need to flatten native disjoint regions. Design actual peer/native synthetic controls for missing .text, disjoint executable ranges, empty section, non-executable start, mixed mappings and named .text precedence. Overlay constructor-table policy requires further precise source inspection; no title-specific inference imported.

### N1.4 planned — DMA/VIF

[dmac.cpp](https://github.com/snuri00/ps2-web-recomp/blob/36006f7001ed00bfb3db56916ec21c93274874c9/runtime/src/dmac.cpp#L109-L324), blob 557a6aa813eefe1b149402f7cfa4ea3c6ede36f5: lines 109–111,214–220,238–246,319–324 allow terminal stalled VIF DMA to finish when pending queue is at most 32 words (VIF0) or 64 words (VIF1); nonterminal chain stalls still pause, TIE/IRQ counts as terminal in final predicate. [vif.cpp](https://github.com/snuri00/ps2-web-recomp/blob/36006f7001ed00bfb3db56916ec21c93274874c9/runtime/src/vif.cpp), compare blob c828870073423818d552d4410fe528ef293ba3c2, exposes pending.size(), not an independent physical FIFO measurement. DMAC lines 271–273 copy full 16-byte tag to SPR for channel 9 with TTE, then advance/wrap SADR before payload. Native vif_transport.hpp e81a69976aca20b84beeb824d9fe3e0c8a141c66 explicitly calls capacity a reference resource limit, vif_gif_boundary.hpp cd527b623504d43bc3be56a11fa4ec3c20b1a40b excludes inferred DMA completion, dma_execution.hpp 808fe4b8d7ba99221a65ef5501edcbffda3efd28 lines 11–90 scopes explicit TTE candidates to flat VIF1 source chain without SPR translation or live timing. Keep these distinct. Compare primary FIFO and SPR transfer rules before considering independent scoped candidate helper; boundary controls capacity-1/exact/+1, terminal versus nonterminal and TIE, tag/payload order, SADR wrap and unsupported modes.

### N1.5 planned — launch and feedback

[system.cpp](https://github.com/snuri00/ps2-web-recomp/blob/36006f7001ed00bfb3db56916ec21c93274874c9/runtime/src/system.cpp#L423-L460), blob ae4859be8154fa39ca695b3ab93a2b30d3e5c733, refuses interrupt-handler request, normalizes program basename, resolves disc file, selects built translation, reads payload, resets kernel, loads ELF, supplies arguments, preserves budget and marks unwind. Selection/reset are distinct ordered effects; no atomic transaction guarantee established. [kernel.cpp](https://github.com/snuri00/ps2-web-recomp/blob/36006f7001ed00bfb3db56916ec21c93274874c9/runtime/src/kernel.cpp#L511-L519), blob f5cafccefcc26714d6a5a466cb7292834f4e1b14, caps args to 16, failure halts and ExecPS2 unsupported. Existing M9 boot provenance is read-only and does not establish runtime loading, kernel restart or actual BIOS behaviour. [vu_micro.cpp](https://github.com/snuri00/ps2-web-recomp/blob/36006f7001ed00bfb3db56916ec21c93274874c9/runtime/src/vu_micro.cpp#L1029-L1050), compare blob 1942a9a4ba8f69e1bc9d342c4fd93ece23b447e0: feedback now tests absence of pretranslated program rather than absence of callable implementation, including JIT fallback. This supports separate observation coordinates for translated availability and execution mechanism; not proof of resident microcode identity. Further exact code and negative controls pending.

No new native source, executable peer run, physical observation or source-pin replacement in N1.1. Existing 168-test acceptance and private correspondence baseline unchanged. Next N1.2 targeted comparison, not blanket source upgrades.
