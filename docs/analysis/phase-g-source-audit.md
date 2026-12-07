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

## Initial inspected source map (historical)

- ps2kit: complete tree 60 entries; `elf.py`, `mdebug.py`, `mwo3.py`, `irx.py`, `ee.py`, `vif.py`, `vu.py`, `recomp/program.py`, `recomp/difftest.py`, `runtime/difftest.cpp`. README reports real game port experience, Ghidra comparison and differential tests; these are project reports, not independently verified game results.
- vcl: complete tree 88 entries; `internal/vcl/access.go`, `sched.go`, `slots.go`, `isa_table.go`, `pairing_test.go`, `internal/dvpas/elfout/elfout.go`, `internal/vsm/object.go`, `internal/vusim/vusim.go`, `dual_test.go`, `equiv_test.go`. Review scheduler policies separately from primary architectural restrictions. README identifies CC0; individual file provenance still requires review.
- libgpu2: complete tree 165 entries; `doc/HARDWARE.md`, `doc/PIPELINE.md`, `doc/notes/`, `tools/hwprep.py`, `tools/hwtest.py`, differential tests. Repository describes reconstructed proprietary Sony reference code; reference reported observations only, no implementation or game-derived dump reuse.
- ps2n: complete tree 474 entries; `docs/development.md` lines 791 onward distinguish console-recorded ps2autotests from own assembly and SDK tests, stock PCSX2 comparisons and lockstep checks. Fourteen own assembly expected-output files, including alternate FPU configuration expectation. Do not classify own fixture expectations as hardware recordings without specific provenance. PCSX2-derived implementations are not independent of PCSX2 by default.
- PS2 Fortran: `tests/MATRIX.md` reports real-console results for COP2/scalar mathematics, VU0 backend, ABI integration and timer wrapping. Pass/fail summaries are not raw numeric observations or timing calibration.
- HardwareTests: already screened during R5; retain original pin, do not count it twice.

The initial G1 screen established revision identity, not implementation features. The subsequent domain audits below record selected exact file/blob locations, comparisons, independent additions and limitations.

## Current domain dispositions

All seventeen G1 repository identities are represented in the scoped domain reviews below. This is selected file-level review, not exhaustive coverage of each repository or every candidate contribution. The Markdown pin table and version-1 JSON inventory were reconciled on 2026-12-07 (17/17 exact repository/revision pairs). Additional supporting source revisions are recorded in their domain audits, not counted as additional G1 projects.

| Stage | Reviewed sources and accepted additions | Remaining evidence-dependent scope |
| --- | --- | --- |
| G1 | 17 pinned projects, provenance and review map | Per-file reuse rights remain separate; no source import |
| G2 | [Emulator comparisons](phase-g-emulators.md): Play!, DobieStation, Iris and PCSX2-derived Reliquary; COP1 exceptional arithmetic, GIF boundaries and opt-in primary PRE, DMA terminal and pending-cause comparison | Actual peer runtime/physical exception, interrupt and arbitration evidence; full emulator coverage not claimed |
| G3 | [CodeWarrior metadata](phase-g-mwcc.md), [PS2 GDB](phase-g-ps2gdb.md), [binutils](phase-g-binutils.md), [CodeDesignerPS2, ICO and PS2 Fortran](phase-g-toolchains.md): bounded debug/toolchain observations, short-loop shape, DVP shadow fill, compiler controls | Exact MWCC compiler/options, actual compiler/assembler/debugger execution, raw Fortran ABI captures, erratum applicability |
| G4 | [VCL scheduling, object and simulator](phase-g-vcl.md): VU storage overlap, actual pinned object interop and scoped simulator comparison (19 cases; 60/60 vector words; 30 expected flag/Q differences) | Physical scheduling, numerical flags, completion and additional forwarding cases |
| G5 | [GS captures, storage and ordered dependencies](phase-g-gs.md): libgpu2 reported silicon comparisons; actual pinned paraLLEl-GS swizzle 1,223,680/1,223,680 across 13 formats; bounded storage/copy dependency queries | Physical cache, transfer visibility, rasterization, display/scanout |
| G6 | [ps2kit overlay/MDEBUG/entry evidence](phase-g-ps2kit.md), [EERecomp and PS2Recomp discovery](phase-g-recompilers.md): independent wide pointer-family observation | Loader/runtime identity, receiver provenance, additional real discovery evidence |
| G7 | [PS2Native/ps2kit checkpoint methodology and HardwareTests](phase-g-differential.md): native three-way comparator and three-domain reported-expectation projections; five experiments classified | Matched actual execution traces, new console captures; two display reports source-only |

G2–G7 scoped implementation and source-review batches are validated. Latest corrected [Linux library CI 47851132254](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47851132254) passed 102/102 CTest plus interchange, discovery and both consumer modes. Historical Windows results remain in the domain audits and [validation ledger](../validation/index.md); Windows is deferred for current Phase G revisions. [G8 integrated acceptance](../validation/phase-g-acceptance.md) completed with final Linux CI 47853876465 (102/102 and both extended consumers), exact-source private binary parity and explicit residual disposition. All eight stages are accepted within their reviewed scopes.

The chronological pre-review domain index is preserved at [bb3ad09](https://github.com/twist84/EmotionEngine-Reference/blob/bb3ad09630819e084cdb5b5e3cb063387093109a/docs/analysis/phase-g-source-audit.md). Exact source/blob locations, earlier CI and focused tests remain in the live domain audits and validation ledger.
