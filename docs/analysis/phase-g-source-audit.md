# Phase G — Extended cross-project consolidation

Owner-authorised expansion, 2026-12-07. Accepted Phases A–F, discovery 0–7 and R1–R5 remain unchanged. This is new reference research, not a production migration.

## G1 — Source identities and scope

All 17 repositories below resolved through GitHub to exact commits. Repository-level licence labels are GitHub's metadata, not per-file licence determinations. No external code or binary imported. Source-only comparison is the default, including for MIT and CC0 projects. See [machine-readable pins](../../data/comparisons/phase-g-sources.json).

| Repository | Pinned revision | Repository licence metadata | Review stage | Candidate contribution |
| --- | --- | --- | --- | --- |
| [vs-sr-dev/ps2kit](https://github.com/vs-sr-dev/ps2kit/tree/f88f20d367b325ee118aabb16996ae24f28e671c) | `f88f20d3` | MIT | G6/G7 | ELF/MDEBUG, overlays, VIF/VU, EE differential execution |
| [aap/libgpu2](https://github.com/aap/libgpu2/tree/89c9c4d5dccf90d890ed26d635c4b70e2b60014a) | `89c9c4d5` | Not established | G5 | Reported GS silicon comparisons; reconstructed Sony implementation |
| [luisbraganca/ps2n](https://github.com/luisbraganca/ps2n/tree/ec77c75d431152d13c9df80ad9989a1d280cabe0) | `ec77c75d` | GPL-3.0 | G7 | Lockstep, overlay/self-modifying code, EE/IOP/VU differential fixtures |
| [ps2build/vcl](https://github.com/ps2build/vcl/tree/6974db22ad67a13ffb8097263459fc71f001ffc2) | `6974db22` | CC0-1.0 | G4 | VU scheduling, encoding, objects, simulator |
| [Arntzen-Software/parallel-gs](https://github.com/Arntzen-Software/parallel-gs/tree/cc6184af7e0c03da603045ca371ffa5dae9b0655) | `cc6184af` | LGPL-3.0 | G5 | Compute-shader GS implementation and ordering |
| [danny199012/PS2-Recomp-Tool](https://github.com/danny199012/PS2-Recomp-Tool/tree/71aaba36d61201c3b023f74333d2e0eaa469ffb1) | `71aaba36` | GPL-3.0 | G6 | Static discovery and recompilation |
| [ran-j/PS2Recomp](https://github.com/ran-j/PS2Recomp/tree/ccc1655f4fe015b1615eb1a5d63e15acf6d69561) | `ccc1655f` | GPL-3.0 | G6/G7 | ELF, translation, runtime and indirect dispatch |
| [ps2dev/binutils-gdb](https://github.com/ps2dev/binutils-gdb/tree/530530b9df4ca59bb66fa01f31a6fc5600f67c97) | `530530b9` | GPL-2.0 | G3 | Inspect actual R5900/DVP support and relocation definitions |
| [jpd002/Play-](https://github.com/jpd002/Play-/tree/1f27232772e484bfb79364b751b84f41f4c87481) | `1f272327` | NOASSERTION | G2 | Independent EE, VU and hardware model |
| [PSI-Rockin/DobieStation](https://github.com/PSI-Rockin/DobieStation/tree/68dd073e751960fd01c839ac34ce6e056d70024a) | `68dd073e` | GPL-3.0 | G2 | Independent EE/VU and hardware implementation |
| [allkern/iris](https://github.com/allkern/iris/tree/90dae6afaa055444bdf89fa04f14cffafc271f9f) | `90dae6af` | MIT | G2 | Independent EE and device interfaces |
| [DiscoStarslayer/pcsx2-reliquary](https://github.com/DiscoStarslayer/pcsx2-reliquary/tree/030ea8c733525306ba1cc7f836f933fc018b738a) | `030ea8c7` | GPL-3.0 | G2 | PCSX2 derivative; isolate changed arithmetic models |
| [FatalityDevelopment/CodeDesignerPS2](https://github.com/FatalityDevelopment/CodeDesignerPS2/tree/b554e0307efb32e3248af2690441e6af6924c558) | `b554e030` | GPL-3.0 | G3 | Assembler/encoder and debugger |
| [nathanialf/ico](https://github.com/nathanialf/ico/tree/5ebb9a4bd285ff63dac17ad5689a41c1a8663442) | `5ebb9a4b` | NOASSERTION | G3/G6 | Historical build and overlay tooling; no game code/data |
| [cabra-lat/ps2-fortran](https://github.com/cabra-lat/ps2-fortran/tree/8ad8291404b542db310d9669a0ce06e7ed365ba2) | `8ad82914` | Not established | G3/G7 | ABI and reported real-console COP2/runtime tests |
| [ps2dev/ps2gdb](https://github.com/ps2dev/ps2gdb/tree/40b2649137beab13c9d078d6410085527dad63ba) | `40b26491` | Not established | G3 | Debugger register and exception contexts |
| [PCSX2/HardwareTests](https://github.com/PCSX2/HardwareTests/tree/18db379128d8643285afc774ecf29a2f5eb58fdb) | `18db3791` | MIT | G5/G7 | Hardware experiment source; previously screened for R5 |

## Initial inspected source map

- ps2kit: complete tree 60 entries; `elf.py`, `mdebug.py`, `mwo3.py`, `irx.py`, `ee.py`, `vif.py`, `vu.py`, `recomp/program.py`, `recomp/difftest.py`, `runtime/difftest.cpp`. README reports real game port experience, Ghidra comparison and differential tests; these are project reports, not independently verified game results.
- vcl: complete tree 88 entries; `internal/vcl/access.go`, `sched.go`, `slots.go`, `isa_table.go`, `pairing_test.go`, `internal/dvpas/elfout/elfout.go`, `internal/vsm/object.go`, `internal/vusim/vusim.go`, `dual_test.go`, `equiv_test.go`. Review scheduler policies separately from primary architectural restrictions. README identifies CC0; individual file provenance still requires review.
- libgpu2: complete tree 165 entries; `doc/HARDWARE.md`, `doc/PIPELINE.md`, `doc/notes/`, `tools/hwprep.py`, `tools/hwtest.py`, differential tests. Repository describes reconstructed proprietary Sony reference code; reference reported observations only, no implementation or game-derived dump reuse.
- ps2n: complete tree 474 entries; `docs/development.md` lines 791 onward distinguish console-recorded ps2autotests from own assembly and SDK tests, stock PCSX2 comparisons and lockstep checks. Fourteen own assembly expected-output files, including alternate FPU configuration expectation. Do not classify own fixture expectations as hardware recordings without specific provenance. PCSX2-derived implementations are not independent of PCSX2 by default.
- PS2 Fortran: `tests/MATRIX.md` reports real-console results for COP2/scalar mathematics, VU0 backend, ABI integration and timer wrapping. Pass/fail summaries are not raw numeric observations or timing calibration.
- HardwareTests: already screened during R5; retain original pin, do not count it twice.

G1 pins are complete. Remaining repositories require domain-specific file inspection, not assumed implementation features. In G2–G7 record exact file/blob and locations, compare with existing reference, classify equivalent/differing/unsupported cases and implement independently only where justified. G8 requires validated additions, explicit residuals, cross-platform CI and exact-source/retail parity when shared inspection changes.

## Domain audits

- [G4.1 VCL scheduling and storage overlap](phase-g-vcl.md): native bounded query, both CI platforms passed and exact-source local fixture passed.

- [G6.1 CodeWarrior MWo3 overlay profile](phase-g-ps2kit.md): independent bounded reader, exact-source local fixture passed; Windows passed, Linux passed.

- [G5.1 GS repeated-capture evidence](phase-g-gs.md): bounded raw comparison helper, exact-source local fixture and both CI platforms passed.

- G4.2 [VCL object interoperability](phase-g-vcl.md): independent synthetic object and optional pinned actual Go peer build, existing native inspection interfaces; local synthetic and dedicated actual VCL peer CI passed. Standard library CI passed both platforms.

- G6.2 [MDEBUG file-relative associations](phase-g-ps2kit.md): bounded additive native API, exact-source local 2/2 (old/new MDEBUG), structural passed; both library platforms passed.

- G3 [CodeWarrior compiler/linker identification](phase-g-mwcc.md): pinned secondary source, private metadata-only confirmation and conflicting overlay interpretation; compiler version unresolved.

- G3.1/2 [CodeWarrior profile and toolchain metadata](phase-g-mwcc.md): neutral MWo header and standalone ELF toolchain CLI; exact local 5/5 combined, four private metadata-only replays. G3.1 both platforms passed; G3.2 both platforms passed; subsequent G3.3–5 completed below.

- G3.3–5 [DWARF1 and compiler codegen evidence](phase-g-mwcc.md): bounded raw/association metadata, independently authored probe fixtures and optional provenance collector. Exact local DWARF tests and both CI platforms passed (89/89 final DWARF batch); collector synthetic test and six generic MIPS32 Clang control objects passed locally. Actual MWCC comparison not performed.

- G5.2 [GS storage footprint observations](phase-g-gs.md): exact physical word masks and conservative block-mask candidates, exact-source local GS tests 3/3 and both platforms passed.

- G5.2 isolated pinned paraLLEl-GS swizzle comparison workflow and exact-source storage footprint tests 3/3; actual peer workflow 47836471050 passed 1,223,680/1,223,680 exact normalized bit coordinates/widths across 13 formats; standard library CI tracked separately.

- G6.3 [MWo3 entry observations](phase-g-ps2kit.md): bounded independent provisional evidence API/CLI, exact-source local 5/5, both platforms passed.

- G7.1 [Differential checkpoint evidence](phase-g-differential.md): pinned methodology and independent three-way native comparator; exact-source local 1/1, CI 47838192644 both platforms passed.

- G2.1 [COP1 exceptional arithmetic peer comparison](phase-g-emulators.md): all four pinned emulator sources inspected for selected DIV/SQRT/RSQRT paths; source-only differences in saturation, signed zero and flag handling. No model change or new physical evidence.

- G3.6 [PS2 GDB wire payload](phase-g-ps2gdb.md): pinned source inspection and independent bounded native read-only decoder; exact-source local focused 1/1; CI 47840637837 both passed. No live debugger or hardware evidence.

- G3.7 [modern binutils short-loop observations](phase-g-binutils.md): independent bounded shape query, exact-source corrected fixture 1/1, structural CI passed, corrected library CI 47842692230 both passed; source-reported erratum only.
- G4.3 [VCL simulator](phase-g-vcl.md): source comparison of forwarding, interlocks, MAC, Q and completion scope; scoped actual execution completed below.

- G4.4 isolated pinned actual VCL simulator workflow, original finite and exceptional operand fixtures, exact-field comparison with explicitly retained differences; actual CI 47843772596 passed, 19/19 completed cases and 60/60 vector words; 30 expected flag/Q differences retained; native synthetic control and standard library CI 47843772552 both passed.

- G6.4 [recompiler discovery comparison](phase-g-recompilers.md): EERecomp and PS2Recomp pinned source review, independent optional 36–64 byte pointer-family query; exact-source local 1/1; library CI 47844495981 both passed. No changes to default discovery or ee-elf.

- G3.8 [additional toolchains](phase-g-toolchains.md): CodeDesignerPS2 round-trip scope, ICO historical DVP shadow fill including exact upstream DVP pin, PS2 Fortran reported ABI/hardware scope. Independent shadow-fill observation, exact-source local DVP tests 2/2; Linux CI 47846387318 passed, Windows deferred.

- G2.2 [GIF source comparison](phase-g-emulators.md): four pinned peer implementations, mask admission vs publication and double SIGNAL differences; optional primary PRE projection, exact-source local 2/2, structural CI passed, Linux library CI 47847786701 passed.

- G5.3 [ordered storage dependencies](phase-g-gs.md): pinned peer transfer/cache policy and independent bounded ordered RAW/WAR/WAW query; corrected exact-source local 5/5, structural CI passed, corrected Linux CI 47849137508 passed.

- G2.3 [DMA terminal and IRQ source comparison](phase-g-emulators.md): four pinned peer paths and optional raw D_STAT pending-cause comparison; exact-source local 1/1, Linux CI 47850143855 passed.

- G7.2 [HardwareTests expected-result projection review](phase-g-differential.md): all five reported experiments classified; three-domain native projection fixture, two display reports deferred; corrected exact-source local 2/2, structural CI passed, corrected Linux CI 47851132254 in_progress.
