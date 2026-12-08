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


### N1.2 — isolated CLIP visibility comparison, local result

Actual source-pinned FlagPipe classes from old d8a0a452 vu_ops.hpp blob d98afb748be31395b27db3f03405cdb9db8e52ad and new 36006f7 blob cc5b017f2d2566c2d9887450f3a6b0d6888cc535. Full source obtained via GitHub connector; direct local raw GitHub DNS unavailable. Locally reconstructed exact class excerpts including trailing LF independently match SHA-256 of connector-returned slices: old f410e37138cf42d228cd8562ea9364a4bdf1dde5ae4645ea2ee2d6c6ff51966f (2756 bytes), new cee077d864e5eae8285bff16f2d2c5e027c14029bcc5de9b14ab33238083bc00 (3321 bytes). Reauthenticated exact reference archive 16214179280, SHA-256 4bc8100c6a27677cf2ef233c716f8c87e703d702dbdbab67318e9d7a56a5e70a, both CRCs and embedded 1b17ebf2 revision; no include/ changes to current 9b2f10d. Native vu_micro_execution.hpp b09fbf892922b548a6a5e95e00c950fa00cc0d10 and vu_local_execution.hpp e6d40acb6d0ec4ba52b477a672e501efa739c813 locally and remotely agree.

Original probe (tests/web_clip_peer/probe.cpp, blob 412f691d21fcea6da77a47402fa0cd32ca44d19a) executes actual isolated peer start/set_clip/clip/now methods with minimal Vu0Regs field adapter and inline macro; original adapter supplies precomputed issue-time CLIP history and backdated FCSET as in inspected runtime/src/vu_micro.cpp 1942a9a4ba8f69e1bc9d342c4fd93ece23b447e0 lines 672–674,1125–1127,1188–1190. Native side executes raw encoded CLIP, FCSET and NOP pairs, and clones each snapshot for raw FCGET VI6 readback. Initial CLIP 0x15, judgment 1, FCSET 0x123. Same-pair peer precedence is supplied as fixture policy, not actual full peer dispatch; native same-pair actual raw pair. Elapsed-stall case injects three cycles before next NOP, not actual operand dependency stall execution. Tie case places FCSET at T=4 with the preceding CLIP due at T=4. Bounded short histories only, no timestamp wrap or ring saturation.

| Sequence | Samples | Native/old differences | Native/new differences | Old/new differences |
| --- | ---: | ---: | ---: | ---: |
| idle | 10 | 0 | 0 | 0 |
| CLIP alone | 10 | 0 | 0 | 0 |
| FCSET alone | 10 | 3 | 3 | 0 |
| CLIP then FCSET | 10 | 3 | 7 | 6 |
| FCSET then CLIP | 10 | 3 | 3 | 0 |
| two CLIPs then FCSET | 10 | 3 | 3 | 6 |
| equal effective timestamp | 10 | 3 | 3 | 0 |
| FCSET after CLIP retirement | 10 | 3 | 3 | 0 |
| CLIP/FCSET/CLIP | 10 | 3 | 3 | 2 |
| same pair (peer policy supplied) | 10 | 3 | 3 | 0 |
| injected elapsed stall | 10 | 1 | 8 | 7 |
| Total | 110 | 25 | 36 | 21 |

Independent Python event-list oracle (verify.py blob 5db131228ee718d44c069492f7b7d01e5451e6fb) reproduces every coordinate and all four result columns, without using peer ring implementation. Native FCGET low12 equals observed full CLIP low12 on 110/110 cloned reads. Strict GCC 14.2 C++23 O2 -Wall -Wextra -Wpedantic -Werror and Clang 17 O1 ASan/UBSan both passed; CSV outputs identical. Report SHA-256 063aab8bb7b720c8eb8145bfa27e799ec4228f3bf70580392172648f63c63196, local GCC executable eecd6c91eca7963d5905853fcd530f891a24e6477b08092847916fc404334fb6. Optional peer workflow blob 2f3ac0f02c6b06872dd405b719eae0f68267c779 fetches and authenticates entire pinned headers before extracting and executing, uploads only original observation rows and identities; no peer source retained. Local oracle and Python compile passed; full-header extraction and workflow execution pending because of local DNS. No full native test suite claimed.

CLIP then FCSET: after T=4 native/new 0x541, old 0x123; at T=5 and later native/old 0x123, new 0x541. Idle and single CLIP agree. More native/new differences do not establish worse hardware accuracy. The new peer changes effective-time selection rather than changing native retirement, and the independent oracle checks the chosen models, not physical results. Retain F2.15 and historical CLIP 28/28. Next verify optional gate and actual report artifact, revisit primary FCSET/CLIP timing before deciding disposition; no native model change or hardware prerequisite. Continue N1.3 independently as appropriate.


### N1.2 — scoped acceptance and primary reconciliation

At eb120aeaa30322acb5f87f42d9fbe2c52dc1158f, [optional peer 48173286980](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48173286980) job 147856586431, [reference metadata 48173286993](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48173286993) and [Linux library 48173286898](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48173286898) job 147856586327 completed successfully. Actual logs: 110 observations, 25/36/21 differences, 168/168 CTest, both consumers and historical scalar/MMI 816/816. Artifact 16223367407 SHA-256 e65a2eca63797fadacb16971712e94533aaaca653b4c719c45caf65630c9f97b, ZIP CRC clean, exact embedded reference revision. GCC 15.2.0 remote; reported full old/new headers SHA-256 890f410dc4accc8c43398dce62c1afb862f1487b7b0c97e6d42545a068daaf49 and 9e449ce5ff55f8266523cac14ef503982e69715cd12b01df07b750809e5a3d4a, exact class hashes agree with local authenticated excerpts. CSV SHA-256 063aab8bb7b720c8eb8145bfa27e799ec4228f3bf70580392172648f63c63196 independently verified through local oracle, byte-identical to GCC and Clang local streams. Headers and executable not included in artifact, no local rehash of remote full header bytes claimed. No fresh sanitizer CI at this revision; local focused sanitizer passed and prior native acceptance remains scoped.

Direct rendered review 2026-12-08: [Sony EE-VU v6.0 April 2002](https://docs.alexrp.com/mips/ee_vu.pdf), printed pp.40 (§3.3.3–4),45 (figures 3-2/3-3),75 (CLIP),150 (FCSET). Both CLIP and FCSET specify four-cycle latency; FCSET publishes at S and simultaneous upper effect on that flag is suppressed. This supports retaining F2.15 nominal delayed model, not immediate FCSET. It does not independently settle physical hazards or all history-forwarding cases. Peer source-specific immediate FCSET remains a separate divergence; no new hardware observations, no semantics change. Accept N1.2 within isolated comparison scope.

### N1.3 — initial ELF section controls

Original eight ELF32 fixtures exercise actual native r5900_elf_profile.hpp observations on two sections, with disjoint PT_LOAD regions. Local strict GCC 14.2 C++23 O2 and Clang 17 O1 ASan/UBSan native-only executable passed all eight (16 section observations). Native source blob ef5c2e7c3b9be3b59481af67b9999ba7c5b83725 matches the authenticated previous archive and current source. Original probe and verifier locally tested blobs ffb5bc87cac920a8a1f947b5e39f4c4445f1a4d6 and caf42aa1db43c6f21e195ae66c64f90bab13537c.

| Fixture | Native first | Native second | Expected updated peer envelope (not yet executed) |
| --- | --- | --- | --- |
| Disjoint | mapped | mapped | 0x1000–0x2010 |
| Named .text | mapped | mapped | 0x1000–0x1010 |
| Empty second | mapped | not examined | 0x1000–0x1010 |
| Non-executable second segment | mapped | rejected | 0x1000–0x1010 |
| Extends beyond initialized bytes | mapped | rejected | 0x1000–0x2020 |
| Section offset disagreement | mapped | offset mismatch | 0x1000–0x2010 |
| Unallocated second section | mapped | not examined | 0x1000–0x2010 |
| Overlapping non-executable BSS | rejected | not examined | 0x1000–0x1010 |

Peer old expected empty envelope except named .text; updated expected envelope reflects source policy, with a separate false executable point at 0x1010 in all fixtures. Do not infer executable coverage from the envelope. New optional workflow fetches both pinned ELF reader files, authenticates git blobs before compilation, executes actual Image::load/text/executable and native section observations. Old elf.cpp d6721a760b82454409d533e87d36711f0e3b04ca, new 64a4b5ab2825b2a5152d1921a7ee52146ba45f52, unchanged elf.hpp 5d85d077faaa12d403f26d1f776d3e51f277184b. Local direct Git DNS unavailable; actual peer ELF execution and CI pending. No imported peer source, no change to native section policy, no proprietary fixtures. Next verify peer artifact and inspect title-specific overlay constructor boundary.


### N1.3 — executed ELF comparison and overlay profile disposition

At [05da547](https://github.com/twist84/EmotionEngine-Reference/commit/05da547cab03fb16e114ec04cce8f949dc82ad59), [optional ELF 48174425759](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48174425759) job 147860545695, [metadata 48174425672](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48174425672), and [Linux 48174425911](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48174425911) job 147860546661 completed successfully. Actual logs confirm eight original fixtures per pinned reader (16 executions), 168/168 CTest, historical 816/816 and both consumers. Artifact 16224216055 SHA-256 5e281ab5951b528a427fe76b9f0ba7dbcce06a91ced5a9f9a950c58ae9043e71, ZIP CRC clean, exact embedded 05da547 revision. Old report 32c3a20649561a6e14290ff0dd8e4dca47f52582b9b0c714bcb0696e5d659e9f, new report d393bffe2c39b41139ef62af42bd810c24403982ddb1d8ef0fec7413e3b2af86. Locally regenerated eight original input hashes and checked all report rows against original verifier expectations; native fields match fresh local GCC and Clang sanitizer native-only outputs exactly. All predicted envelope results above reproduced. Reported remote old/new ELF source SHA-256 49df3b0ff8dddb96df23dc67b5fc596fd0c56af6360b8c193f5a37116c88a2d2 and 421135d0ef6f0d4deac03bad01b901ad0d1cf2471beb5e84c34a6330a80bced7, header dfabe51531ba77a489751dcc78eec85da29158dc7b3b199148a6c118f06be1c1; executable SHA-256 19ea07584dd1be98701c4f5c616cc9e8c1c2a4132b8b1699cb7d335b0af7cc40 and ffad6ee7f4298e436759a3f9b820744028987f7797aa37aceceaccc6e32eca7b. Source/executable not included in metadata artifact; no local rehash of remote source bytes claimed. GCC 15.2.0 remote. Seven fallback ranges change; named .text unchanged. Both peers report the tested gap address 0x1010 non-executable in all cases. No actual function discovery or retail image claim. Retain per-section mapping; envelope is not full coverage. Scoped ELF comparison accepted.

Overlay change [1f4f07c](https://github.com/snuri00/ps2-web-recomp/commit/1f4f07cdb5b242f4ee7de2821b91da387b5b6ddc), updated [recomp/main.cpp](https://github.com/snuri00/ps2-web-recomp/blob/36006f7001ed00bfb3db56916ec21c93274874c9/recomp/main.cpp#L95-L141) blob fd845e1841876e8805485520ff45fb7743a8374c, lines 95–105,107–141: captured window filenames carry base, minimum size 0x400, four-byte size alignment, same-base exact-byte deduplication. Recognized MWo3 magic and matching load field select header-relative code start 0x40 and declared text extent. New rule interprets raw words at 0x18/0x1c as constructor start/end, extends code end to the start relative to base if end is numerically greater than start, relative start exceeds existing code end and is within captured size. This is a source-inspected title-specific heuristic, not verified constructor-table semantics; the predicate does not establish the entire table range, actual instructions in the extension, or runtime ownership. The exact executed ELF comparison does not execute this overlay path.

The discrepancy is not new universal format evidence: [G3 audit](phase-g-mwcc.md) already distinguishes Decompedia's reported initializer endpoints from ps2kit's repeated BSS-start interpretation, and the neutral mwo_header.hpp header observation preserves both hypotheses. [G6 audit](phase-g-ps2kit.md) retains the strict ps2kit-profile default parser. Current mwo3.hpp blob 4653ff2a315068232527592c9430ed1291cf1276 preserves both raw words and declared text/data split; overlay_inventory.hpp f00d3fd20c4c06cb4c26797583c26e1e01921d8d excludes ambiguous BSS intervals from comparable coordinates. Do not adopt the peer extension as native executable coverage, rename the old API fields, or infer a physical constructor count. No direct captured overlay or independent format specification establishes which profile applies.

Extend existing tests/mwo3.cpp with six original 1024-byte control images at base 0x1000, declared 64-byte text and 896-byte data. Compare paired raw values 0x1200/0x1220, 0x1200/0x1200, 0x1080/0x10a0, 0x1400/0x1420, 0x1500/0x1600, 0x0ff0/0x1000: interior, equal, exact declared text boundary, exact window end, outside, below base. Native parser retains all raw values, exact text/data bytes and extent [0x1040,0x1080)/[0x1080,0x1400), separately reports equality and after-image flag. Source-derived peer extension would include 0x1200 and 0x1400 endpoints for the first and fourth cases; not actual executed peer evidence. Local existing source test base 051118eb58ca311d0f5ab59a52fac3f686c2ffc0 and mwo3.hpp blob match authenticated 1b17ebf2 archive content; expanded test blob 7283ccb5e0070d170810d2370b7025bfd17ce65e compiled/run strict GCC 14.2 and Clang 17 ASan/UBSan, passed all six and all previous controls. No library code change; no full local suite or peer overlay execution. Integrated gate pending. This closes source-level overlay triage, not the underlying format ambiguity. Next N1.4 primary/source DMA/VIF review; keep prior evidence pins and correspondence baseline unchanged.
