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

## G3.1 toolchain configuration comparison and neutral MWo header

Three public reconstruction build configurations inspected (source-configured versions, not proof of the original retail build):

- [SPPS Makefile](https://github.com/Daniel-McCarthy/SPPS/blob/3b483cf95c8c7ff67ee442e8018e82cc6f820531/Makefile#L72-L79), blob f5941c35b8af81f042baac3bb8a02537d4c06207: MWCCPS2-2.4 with MWLD from same directory; -O0,p, symbols on, unsigned char and readonly strings; GNU assembler integration via mwccgap. Lines 233–310 distinguish MWLD link and converted outputs.
- [Goin' Quackers Makefile](https://github.com/AngheloAlf/goin_quackers/blob/f6bcf4d4115b89d2e45126cd2f51055de7f72191/Makefile#L92-L144), blob 5ad9d4c3d8b5c184a8e7fe57142b1f330b80b557: MWCC 2.3-991202, MWLD path but active GNU link (line 267), enum min and small data threshold zero. Lines 290–295 apply object patch tooling. Do not assume a raw compiler object equals final linked image.
- [Silent Hill 3 Makefile](https://github.com/dreamingmoths/memory-of-alessa/blob/e98f88c940057bacbc8f16b594e1dff337dcc987/silent-hill-3/Makefile#L45-L64), blob 83e8f3f57aecbcd50739f3a65dfaf8794586bf1b: MWCC 3.0.3, MWLD 2.4; per-file -O0,p versus -O3,p, small data threshold zero, linker overlay group/options. Mixed versions concretely demonstrate why an MWLD marker is not a compiler version key.
- [Release catalogue repository](https://github.com/Daniel-McCarthy/MW/tree/5fe9f47789d8a81fea5422ced3c178ed9405c24c), docs/index.html blob ba4cfc0edd079237c45626f2cac3e636e7e54c67. Other listed project repositories (Dark Cloud, Code Veronica X, Street Fighter III) did not return usable commit data in this connector inspection; no claims about their configuration.

Added independent `mwo_header.hpp` raw 64-byte header observation and `ee-mwo3 --observe-header <file>` via reusable serializer. Retain arbitrary version byte, both disputed words, exact raw header, candidate size/extent relation and separate source hypotheses. No chosen interpretation; ordered initializer endpoints and numeric difference do not imply valid addresses or a constructor count. This mode accepts truncated/extra candidate payload as evidence if the full header is present, not as a loadable format. Existing default strict MWo3 parser/JSON record unchanged. Tests cover all 256 version byte values, mismatches, overflow, every short header length, CLI exact raw bytes and conflicting endpoints. CI pending. No SDBZ discovery path or compiler binary touched.
