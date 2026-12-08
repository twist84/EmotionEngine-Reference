# I2.4 — Historical compiler patterns and attribution

2026-12-07. Compare publicly reproducible source and original synthetic fixtures, not proprietary executables or retail objects. Distinguish compiler, assembler, linker and reconstruction layers. No production migration or changes to function ownership.

## Public PS2DEV GCC 3.2.3

[PS2DEV patch at 33030016e8d4d4f95ec62b0e088361c3cbe9aca3](https://github.com/ps2dev/ps2toolchain/blob/33030016e8d4d4f95ec62b0e088361c3cbe9aca3/patches/gcc-3.2.3-PS2.patch), Git blob d05fc369bfbf9e8e9756a7f05ee353f03b0c5de0, 191127 bytes in tree. This is a patch against public GNU GCC 3.2.3, not SN Systems source. OpenRAC [toolchain documentation](https://github.com/OpenRAC/rac1-decomp/blob/df077d6cb2aec583375d460103fcf2f4fe6dabad/docs/build/toolchain.md) and [frontend setup recipe](https://github.com/OpenRAC/rac1-decomp/blob/df077d6cb2aec583375d460103fcf2f4fe6dabad/tools/gcc323.py), blob 60056aab44d3dba64102439723204d9afe6b683d lines 26–34, 99–143, report the pinned GNU archive/patch SHA-256 and old host-C build options. Actual archive verification and execution subsequently succeeded; see [I2 acceptance](../validation/phase-i2-acceptance.md).

| Patch lines | Source-inspected observation | Discovery/analysis consequence |
| --- | --- | --- |
| 919–943 | R5900 GPR save mode uses TImode, distinct from ordinary word-mode selection; default alignment setup is separate. | SQ/LQ prologue/epilogue is a useful candidate feature, not necessary for all EE functions or proof of compiler identity. |
| 1327–1540 | Pre-scheduling loop pass plus final post-delay-scheduling pass; tracks labels and breaks on other branches/calls. Can insert NOPs before branch or bundle to increase distance, while a NOP slot needs no mitigation in the inspected final sequence. | Preserve exact backward target, extent, branch form and actual adjacent word. A useful delay is not an erratum violation if the loop is long enough. Compiler RTL lengths are not final words. |
| 1964–2020 | Switches for MMI/VU and disabling lengthening via -mno-lengthen-loop. | Do not reuse modern -mno-fix-r5900 as the historical compiler switch. |
| 4050–4150 | Target defaults EABI, MIPS III, single float, 64-bit GPR/longs, 32-bit pointer mode, separate 128-bit alignment and stack policy. | ABI and flags precede comparisons; modern O32 experiments are not equivalent to historical defaults. |
| 4507–4535 | ELF R5900 and IOP IRX targets separately configured. | Do not conflate IOP and EE compiler artifacts. |

Independent optional historical workflow verifies release archive SHA-256 9229434cfdfb79d3183149ac09e1093be642d4be377cc491e75c23b856243fda and patch SHA-256 0f563efed36319b8ad08c343aa324286c7c4038a239faa926826bde2e0afcfc7, builds C frontend only, generates original C assembly using target defaults, then assembles with pinned modern PS2DEV GAS with its fix disabled to isolate compiler mitigation as far as this setup permits. Preserve actual compiler assembly, separate assembly command and status, raw object words/symbols/relocations and executable hashes. 28 positive fixture invocations planned, including ten matched loop pairs, leaf/nonleaf/spills, alignment, switch and GP threshold observations. New loop parser includes branch-likely and nonlink REGIMM. Lengthening and NOP-delay shapes classified separately; no physical result or original retail equivalence. GAS can still affect emitted instructions, pseudo expansion and alignment; record that limitation.

## Historical reconstruction evidence

The same pinned OpenRAC toolchain document describes reported SN GCC 2.95.3 v1.14, v1.36 and v2.74, and Sony 2.9-ee-991111 profiles, different GPR spill widths and small-data thresholds, separate assembler and linker, and postprocessing for delay slots, pseudo instructions, jump tables and linker-dead remnants. These are secondary project observations, not independently executed commercial binaries. Existing [I3.2 audit](phase-i-residual-research.md#i32--remaining-four-pinned-source-screens) identifies source and recipe blobs. The document reports a distinction between 2.9-ee and v1.14 spill widths and scheduling; no single mnemonic or NOP count uniquely identifies a compiler. Compiler-specific features can be absent for leaf functions or overridden by assembler/linker changes. No proprietary executable fetched.

Metrowerks evidence remains the [G3 audit](phase-g-mwcc.md) and I3.1 spimdisasm/decomp-kit source screens. Configured table alignment and function padding are reconstruction policies unless independently reproduced at an identified compiler/assembler boundary. Keep STT_FUNC extent separate from aligned section size, linker slot and trailing bytes. A residual word after dead stripping is not a confirmed independent function. No commercial MWCC/SN execution required for scoped acceptance.

## Reusable evidence rules

- Treat frame setup, saved RA, GPR spill widths and epilogue restore as corroborating candidates, not universal start/end rules; leaf functions, tail calls and adjustor thunks may have no ordinary frame.
- Keep indirect-call instruction evidence, relocation-backed tables and typed receiver provenance separate. Multiple inheritance may introduce receiver adjustment; a vtable family is not a closed runtime target list.
- GP-relative addressing requires relocation and placement context; -G size policy alone does not establish final GP, section ownership or symbol identity.
- Record final raw words and ELF section/symbol extent separately; pseudo instructions, alignment, data tables and linker/postprocessing cannot be attributed to a compiler by appearance alone.

No new library heuristic or private retail regression warranted by this source audit. Actual public historical compilation accepted after global alignment option repair; inaccessible proprietary tool identity and hardware observations remain nonblocking residuals.
