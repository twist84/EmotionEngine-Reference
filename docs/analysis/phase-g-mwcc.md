# G3 — CodeWarrior toolchain identification

Owner supplied [Decompedia MWCC](https://decomp.wiki/compilers/MWCC), 2026-12-07. Exact source [decompals/decompedia 5b34313075b175e923136cb818f3875382610dba, compilers/MWCC.md](https://github.com/decompals/decompedia/blob/5b34313075b175e923136cb818f3875382610dba/compilers/MWCC.md), Git blob 75f247164e48ec4d24f08e910f23ddd3f89b6f1f, inspected directly. Rendered wiki cache lacked the newer overlay interpretation; pinned Markdown controls this observation.

## Private executable observation

Read-only local inspection of the four previously pinned SDBZ ELF inputs; all four SHA-256 values reproduced. Each has a 43-byte .comment with the public documented toolchain marker MW MIPS C Compiler (2.4.1.01) and platform marker PlayStation2. This is evidence of a Metrowerks-linked image, not exact MWCC build, flags or compiler provenance for every function. Each has an unnamed nonempty WAX section, empty symbol/string tables and no named .debug or .mdebug section. No MWo3 magic occurrence or zero-file/nonzero-memory PT_LOAD overlay reservation was observed in these four ELFs. This does not exclude overlays elsewhere on disc or dynamic loading. No retail executable, addresses, raw code or private derived inventory published.

[Independent CodeWarrior release catalogue](https://daniel-mccarthy.github.io/MW/), inspected 2026-12-07 (web catalogue, not independently authenticated compiler binaries), lists at least four distinct PS2 releases with this shared marker: R3.0 (2001-11-26), R3.01 (2002-01-23), R3.03 (2002-07-16), R3.04 MPTP1 (2002-09-26). These are candidates, not a closed list or confirmation of compiler choice. Do not use the public marker as an exact version key.

## Overlay semantic conflict

Decompedia's pinned source attributes its MWo header description to a CodeWarrior 2.4 runtime source from a game; this is a secondary report, not independently inspected or authenticated SDK code. It identifies bytes 0x00–0x02 as identifier, byte 0x03 as version, and words 0x18/0x1c as static initialization interval endpoints. The ps2kit MWo3 profile interprets the same words as BSS start and repeated BSS start. Header size, ID, load coordinate and size/name field offsets corroborate; semantic meaning of the final two words does not. Do not copy attributed proprietary structure/code, force BSS equality, or infer a universally correct loader. Existing version-1 reader preserves both raw words; its BSS-named fields and placement flags belong only to the named ps2kit hypothesis. Future additive profile-neutral observation should expose raw words, version byte and separate interpretations, preserving old schema. No evidence here selects a winning interpretation.

## Follow-up scope

- Review public matching-decompilation toolchain configurations for PS2 CodeWarrior (Dark Cloud, Goin' Quackers, Code Veronica X, Shaun Palmer, Street Fighter III Third Strike, Silent Hill 3); pin relevant public tooling/configuration, not proprietary game code.
- Inspect DWARF 1 metadata format and compare existing format support; no such section present in the four inspected private inputs.
- Evaluate source-reported intra-translation-unit register-preservation optimisation and compiler-generated thunks, frame setup, jump tables, aggregate returns, static initializers and virtual calls using independently authored fixtures and lawfully available toolchains only. A caller-saved register can remain live across a specific proven call; do not change the ABI default or assert preservation across unknown calls.
- Add compiler marker observations as opt-in bounded metadata, not a universal classifier or function-discovery acceptance rule. Regress existing discovery only if shared inspection changes.

No compiler binary acquired or executed. No codegen pattern verified yet. No production modifications or fresh discovery execution.
