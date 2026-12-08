# MIPS and Sony ELF formats: initial audit

Evidence class: source-inspected (2026-12-06).

| Field | Value | Meaning |
| --- | --- | --- |
| e_flags machine mask | 0x00FF0000 | MIPS machine variant |
| e_flags R5900 machine | 0x00920000 | Emotion Engine variant |
| e_type | 0xFF80 | IOP relocatable module |
| e_type | 0xFF81 | IOP relocatable module variant 2 |
| p_type | 0x70000080 | IOP module metadata |
| p_type | 0x70000090 | EE module metadata |
| p_type | 0x70000000 | MIPS register information |
| sh_type | 0x70000006 | MIPS register information |
| sh_type | 0x70000080 | IOP module section |

Source: [IDA MIPS ELF definitions](https://github.com/HexRaysSA/ida-sdk/blob/04c0a982c80fd08388e7a3c26ff711fc1c38344d/src/ldr/elf/elfr_mips.h) and [our IRX loader](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/iop/irx_loader.cpp). Note that identical numeric values in different ELF fields are not interchangeable.

## Confirmed source observations

- Public IDA header and file-type display recognise 0xFF80 but omit 0xFF81. This is not proof that a released IDA binary fails to load variant 2.
- Our IRX loader accepts both types and distinguishes HI16/LO16 conventions; [synthetic tests](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/tests/smoke/iop_irx_loader_test.cpp) cover both.
- Our EE loader records relocation offsets conservatively for static reads. Its symbol parser needs additional bounds and entry-size validation; ELF endianness and machine must be checked explicitly.
- GP can be outside the loaded image for IOP small-data addressing. Validate the effective address domain, not membership in the image alone.
- IDA reader names DVP overlay and overlay-table sections. Investigate their layout and availability in linked EE programs before using them for VU discovery.

## Open work

Verify ERX types and module layouts against pinned PS2SDK source and primary format documentation; distinguish ordinary MIPS symbol-based relocation from Sony module base relocation. Establish exact HI16 pairing, relocation widths, signed addends, overflow checks and malformed input fixtures. Investigate .reginfo, _gp, .MIPS.options and DVP metadata. Metadata is evidence for discovery, never permission to treat writable memory or an indirect target as immutable.

[EE loader](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/elf/elf_loader.cpp) · [IDA reader](https://github.com/HexRaysSA/ida-sdk/blob/04c0a982c80fd08388e7a3c26ff711fc1c38344d/src/ldr/elf/reader.cpp)

## Sony type cross-check

Pinned [srxfixup definitions](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxfixup_internal.h) identify 0xff80/0xff81 as IOP relocatable variants and 0xff90/0xff91 as EE relocatable variants. The [generator](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c) initially selects 0xff80 for IOP, can promote to 0xff81, and selects 0xff91 for EE. 0xff90 is defined, not proof of current tool output. PT/SHT module values are 0x70000080 (IOP) and 0x70000090 (EE). The [README](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/README.md) documents rebuilding relocations, module metadata and a zero-.text symbol check to catch uninitialised export targets landing on code. Verify sparse export handling independently.

## On-disk layouts

[ELF32 layout inventory](../../data/formats/elf-layouts.json) records 52-byte ELF headers, 32-byte program headers, 40-byte section headers, 16-byte symbols, 8-byte REL and 24-byte MIPS register information. Sony IOP module metadata has a 26-byte fixed prefix before its variable name; EE has a 42-byte prefix with library/stub address and size fields. These are serialized offsets, not native C++ sizeof values. Validate names within the section/segment range and all arithmetic before reading. See [srxfixup header](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxfixup_internal.h).

Our IRX implementation applies base relocation for NONE/32/26/HI16/LO16; V2 requires immediate paired LO16, V1 collects pending HI16. Keep this implementation contract distinct from general ELF symbol-based relocation and verify against module generator and loader rules. [IRX loader](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/iop/irx_loader.cpp).

## Relocation identifier and Sony extension inventory

[Relocation data](../../data/formats/mips-relocations.json) identifies 23 PS2SDK relocation values, five of which are handled by the pinned IRX loader. Standard ELF REL symbol-based relocation must remain separate from module base relocation. For ordinary signed-low HI16/LO16 pairs, the carry-adjusted upper word and low word preserve the instruction opcode bits. The module loader requires valid aligned in-image targets and stages writes before publication.

An important additional distinction: PS2SDK defines R_MIPSSCE_MHI16 (250) and R_MIPSSCE_ADDEND (251). The [generator](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c) can collapse repeated HI16 fixups into a linked sequence of word-relative steps, emitting MHI16 followed by ADDEND whose relocation offset carries the reconstructed addend. Those two types are **not supported by our pinned loader**; its ordinary HI16/LO16 V2 handling is not complete V2-format support. Exact chain traversal, signed step limits, malformed/cyclic chain rejection and real module applicability require further validation. The SDK also defines DVP relocation IDs 120–123; the generator has an EE-specific DVP_27_S4 case preserving bits outside 0x7ffffff0. No general DVP relocation engine is asserted.

## IOP library table observations

The pinned [IRX header](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/iop/kernel/include/irx.h)
defines import magic 0x41e00000 and export magic 0x41c00000. Both use
a 20-byte prefix: magic, raw next pointer, 16-bit version, 16-bit mode,
and eight name bytes (not necessarily NUL terminated). Static imports
contain JR RA and ADDIU zero,zero,ordinal pairs, terminated by two zero
words. Export entries are 32-bit addresses terminated by one zero word.
The pinned [loadcore check](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/iop/system/loadcore/src/loadcore.c#L956-L974)
also recognizes J in the first stub word and checks the ADDIU opcode
rather than the complete register fields. Our static scanner deliberately
uses a stricter register pattern as a candidate filter; this is not a
claim that other runtime stubs are invalid. Export addresses and next
pointers are not trusted, dereferenced or relocated. No ERX layout
equivalence or hardware validation is implied.

## MHI16 chain inspection

The pinned [srxgen.c](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c#L1756-L1850)
generator handles successive same-addend HI16 records by preserving each
instruction's high 16 bits and replacing the low 16 bits with a word-relative
link. The final link is zero. The generator bounds the byte distance by its
sign-extended 18-bit check, then stores the shifted distance in the low
16 bits. The first relocation becomes MHI16 with its offset adjusted by
the section address; the second becomes ADDEND with the reconstructed raw
32-bit addend in r_offset. The standalone reader implements a conservative
signed-16-bit link model with range, alignment and cycle checks, without
applying relocations. This is a source-inspected generator model, not a
new console observation or a complete loader contract. A target section
must be explicitly identified; cross-section chains are not inferred.

## DVP section identifiers

The pinned [IDA MIPS ELF header](https://github.com/HexRaysSA/ida-sdk/blob/04c0a982c80fd08388e7a3c26ff711fc1c38344d/src/ldr/elf/elfr_mips.h#L351-L352)
and [reader names](https://github.com/HexRaysSA/ida-sdk/blob/04c0a982c80fd08388e7a3c26ff711fc1c38344d/src/ldr/elf/reader.cpp#L2388-L2389)
identify section types 0x7ffff420 (DVP overlay table) and 0x7ffff421
(DVP overlay). These are now exposed in the generated format inventory.
No payload layout, overlay-to-VU address mapping or loader semantics
are inferred from names alone.

## DVP overlay payload: historical emitter and reader comparison

The historical [assembler emitter](https://github.com/GirianSeed/ee-gcc/blob/3d6b34a8b812a350cf0837df78060253b67dd748/gas/config/tc-dvp.c#L2453-L2595)
writes three consecutive 32-bit expressions: name-label reference, start
label (LMA), and destination expression (VMA). The section name itself
is NUL-terminated in .DVP.ovlystrtab. The shadow section need not contain
the actual payload: its logical size is derived from start/end labels.
The [Ghidra DvpOverlayTable](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/dvp/DvpOverlayTable.java)
and [string reader](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/dvp/DvpOverlayStringTable.java)
interpret name references as linked addresses relative to the string
section's address. Empty tables have a separate .vutext/.vudata path.
The importer is disabled in the pinned EE_ElfExtension; its mapping
is not a validated loader. Our reader parses only the 12-byte records
and resolves names conservatively for ET_EXEC, never applies relocation
or equates the overlay shadow's file offset to the LMA payload.
Raw VMA units and mapping are not generalized to other toolchains.

The historical [MIPS ELF header](https://github.com/GirianSeed/ee-gcc/blob/3d6b34a8b812a350cf0837df78060253b67dd748/include/elf/mips.h)
defines the following DVP relocation identifiers: 120 (11_PCREL),
121 (27_S4), 122 (11_S4), 123 (U15_S3). The full st_other values e8,
e9, ea and eb distinguish DMA, VIF, GIF and VU, with ec/ed reserved
by this source. The four relocation identifiers corroborate the existing
PS2SDK-derived inventory rather than adding duplicate definitions. The
symbol-other identifiers are separate from ordinary ELF visibility.
Recognition does not imply relocation or visibility support.

The linked payload candidate mapper follows the historical start-label
interpretation: match the resolved overlay name to exactly one
SHT_DVP_OVERLAY shadow, use its logical size, and map the recorded
LMA through ET_EXEC PT_LOAD virtual-address ranges. It rejects
ambiguous sections, ambiguous overlapping load ranges, wrapped ranges,
zero sizes and non-file-backed spans. It does not use p_paddr or the
shadow section's own bytes and leaves VMA raw. This is an independently
implemented conservative interpretation of the observed emitter and
disabled reader, not a validated Sony loader. Synthetic tests cover
distinct shadow/payload bytes, physical-address non-fallback,
partial file backing, overflow and ambiguous mappings.

The explicit DVP-to-VU adapters require an executable shadow, a
pair-aligned payload and caller-specified unit/byte base. The raw
VMA remains separate from this placement assumption. The selected
record, shadow and load segment indices and source file byte range
are retained in JSON. This does not automatically infer the VU unit,
destination units or launch entry from the historical format.


## Scoped ERX library/stub ranges and DVP relocation projection

The pinned [SRX generator, lines 674–706](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c#L674-L706)
copies the address and size of .erx.lib and .erx.stub to EEMOD;
missing sections use address 0xffffffff and size zero.
`ee-elf --erx-ranges-json FILE section|program INDEX` checks an
explicit EEMOD against the uniquely named sections, reporting
missing, ambiguous, inconsistent, non-file-backed and overflowing
ranges. A match describes section metadata and file bytes, not a
runtime load address, and does not assume the IOP library layout.
A sectionless file does not acquire inferred library records.
`project_dvp_27_s4` independently projects the selected EE generator
field update from [lines 1914–1927](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c#L1914-L1927):
add the supplied symbol value to the word's bits 4–30, retain only
those bits and preserve bit 31 and bits 0–3. No symbol selection,
relocation application or runtime loader claim.

## Independent ERX record candidate evidence

New source pin: [UFE3 recompilation prelinker](https://github.com/idiazraz/ufe3-recomp/blob/88d0e29cf0272bffe5d0e849a9c6937e44d40c68/erx/erx_prelink.py), inspected 2026-12-06. Its [reported corpus](https://github.com/idiazraz/ufe3-recomp/blob/88d0e29cf0272bffe5d0e849a9c6937e44d40c68/erx/README.md) covers one title and claims successful prelink self-checks for 59 modules. Those are external reports, not our validation. The project is GPL-3.0; no third-party implementation, original game bytes, linked images or manifest imported.

The source observes a 32-byte export prefix beginning with the six-byte library marker, raw name address at +16, raw version word at +20, followed by 32-bit entries; it stops at an all-ones sentinel or another library marker ([lines 73–91, 246–266](https://github.com/idiazraz/ufe3-recomp/blob/88d0e29cf0272bffe5d0e849a9c6937e44d40c68/erx/erx_prelink.py#L73-L91)). The [stub entry reader, lines 43–54](https://github.com/idiazraz/ufe3-recomp/blob/88d0e29cf0272bffe5d0e849a9c6937e44d40c68/erx/step2/erx_bindings.py#L43-L54) checks an eight-byte stub marker and reads raw name/version/start/end words at +16..+31. The [import reader, lines 215–244](https://github.com/idiazraz/ufe3-recomp/blob/88d0e29cf0272bffe5d0e849a9c6937e44d40c68/erx/erx_prelink.py#L215-L244) observes two-word break/ADDIU ordinal slots with zero padding. Our independent candidate API requires an explicit record start; preserves all eight header words, version high bits, unknown fields, raw word ordinals and termination reason; checks range arithmetic/alignment and limits; and deliberately requires exact zero-register ADDIU for a slot candidate. It does not bind names, resolve addresses, establish executable ownership, infer omitted headers, or apply relocations. The export prefix's trailing words and initial export/lifecycle positions remain raw. No section-wide or cross-title format proof is asserted. Synthetic tests cover sentinel, next marker, truncated and bounded records, invalid stub ranges and all 65536 ordinal encodings.

The peer's [relocation reader, lines 133–205](https://github.com/idiazraz/ufe3-recomp/blob/88d0e29cf0272bffe5d0e849a9c6937e44d40c68/erx/erx_prelink.py#L133-L205) interprets adjacent 250/251 entries as a target for subsequent LO16 in that title, without walking arbitrary MHI16 chains. This is compatible with considering ADDEND as data, but does not establish a general loader rule or replace our existing generator-derived chain model. Further independent format evidence, relocation grouping and actual module fixtures remain necessary.

### Bounded ERX address and relocation-group observations

The record reader now resolves name bytes and complete stub ranges only inside explicitly supplied file-backed address windows. No fixed file-offset bias, base adjustment or implicit ELF section selection is used. Name termination is bounded, non-UTF8 bytes remain intact, and every stub slot retains its original address and raw words, including padding and unknown patterns. Reject wrapped windows, partial ranges and count-limit overruns. Consumers remain responsible for establishing the selected window's provenance and uniqueness. A separate syntactic observation recognizes an adjacent Sony REL MHI16/ADDEND pair with equal raw symbol fields and counts immediately following same-field LO16 records. This records the single-title peer pattern described above without treating the ADDEND as a relocation site, applying relocations, or claiming that all associated LO16 records must be adjacent. General chain traversal remains separate. Tests use synthetic bytes only, including non-UTF8 names and truncated/overflowing windows.

### ERX binding candidate correlation

The pinned peer binding reader at [erx_bindings.py source lines 11–20,68–110](https://github.com/idiazraz/ufe3-recomp/blob/88d0e29cf0272bffe5d0e849a9c6937e44d40c68/erx/step2/erx_bindings.py#L68-L110) indexes raw export words by import ordinal, including the first lifecycle positions. Multiple modules may expose the same library; the peer enumerates all sources and does not enforce version compatibility in this loop. The independent `observe_erx_binding_candidates` API correlates explicit byte-exact resolved names and validated raw slots with caller-supplied export views. It preserves provider and record identity, full raw version, low-half version equality as an observation only, missing ordinal, incomplete prefix and raw word including zero. No automatic binding, active module selection, version negotiation, pointer relocation or executable-target claim. Unknown/padding slots, forged ordinal, invalid name/range and provider limit reject. No game artifacts or peer implementation imported.

### Source-model MHI16 chain word projection

Re-inspected pinned [PS2SDK srxgen.c lines 467–479](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c#L467-L479) and [chain construction lines 1809–1837](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c#L1809-L1837). The source uses the explicit ADDEND data and base to calculate a common carry-adjusted high half, then traverses all encoded word-relative links before their low fields are overwritten. The independent read-only projection first validates the entire bounded chain, then returns each original and projected word with its raw address, retaining the original upper 16 bits. Modular base addition is explicit. It does not apply relocations, infer LUI legality, choose LO16 sites or claim general ERX loader semantics. The pinned single-title prelinker uses a different current-HI/LO stream model (erx_prelink.py lines 139–207, including ORI handling); that is not a basis for silently replacing the generator chain interpretation. Directed carry/wrap, negative links, cycle/limit rejection and 393216 signed-low boundary comparisons are synthetic.

## Empty linked symbol tables

A zero-sized symbol section with a valid entry stride and a correctly linked, file-bounded zero-sized SHT_STRTAB is accepted as zero symbols. This is a narrow compatibility correction motivated by the private SDBZ regression. Nonempty symbols still require valid nonempty NUL-bounded names; malformed links, strides, ranges and section-name tables remain rejected. An empty symbol table cannot satisfy a relocation's symbol index. Native and CLI synthetic fixtures cover discovery, JAL scanning and GP metadata; no retail data is included.

### Ordinary MIPS REL halfword association (R3 residual research)

Directly reviewed the [System V ABI MIPS RISC Processor Supplement](https://refspecs.linuxfoundation.org/elf/mipsabi.pdf), printed pp. 4-17–4-19 (Figure 4-11). The composite AHL uses a signed low half. `compose_mips_ahl` and `project_mips_halves` implement modular low-32-bit arithmetic for ordinary non-_gp_disp HI16/LO16 fields with an explicitly caller-supplied S term, preserving the upper instruction fields. No symbol resolution or writes. The ABI describes adjacent pair processing and orphan lows using a previously defined high; the initial scanner deliberately limits association to an adjacent same-symbol pair at distinct aligned file-backed PROGBITS offsets in one ET_REL SHT_REL section. Orphan lows, unmatched highs, invalid sites and _gp_disp remain explicitly unresolved. RELA records are counted separately, linked images and Sony module types refused. No general loader, repeated-high grouping, GP-relative formula or actual relocation application. Synthetic native tests cover 1,638,400 signed-low/carry cases and native/CLI malformed tables and site boundaries.

### R3.2 — consecutive-high and orphan-low candidates

Pinned historical EE GCC/binutils mirror `3d6b34a8`, `bfd/elf32-mips.c` blob `03f8f60576e3b3b95075585dd4e2e8b98c2e93f2`, lines 853–860, 984–1031, 5112–5130 and 5341–5363 documents/implements consecutive HI16 runs followed by LO16. The new opt-in extended observation narrows this to same-symbol, distinct aligned valid sites in one contiguous relocation run; mixed symbols, invalid sites and duplicates are rejected as a group. Each high retains its own AHL; a low shared by different high fields has no unique composite AHL. Orphan-low candidates use zero high at section start or a preceding contiguous same-symbol successfully associated run with equal high fields; differing highs and absent context remain distinct unknowns. This is deliberately narrower than a general ABI orphan interpretation (see [2023 binutils discussion](https://sourceware.org/pipermail/binutils/2023-February/125983.html) on initial orphan low zero-high). Direct primary PDF access was blocked during this follow-up; prior reviewed ABI source remains pinned. Independent low-field projection does not require the high half. No arbitrary intervening relocations, cross-section state, symbol resolution or image mutation. Strict records unchanged; extended status is advisory.

R3.2 refinement: a repeated orphan site within the immediately preceding association context invalidates that context rather than reusing an inferred high. An intervening non-half relocation breaks the run. The strict CLI invokes only the original scanner, without extended allocations. Native results are unchanged by requesting the additional view.

### R3.3 — GP-relative field projections

Directly rendered MIPS ABI Supplement (third edition, February 1996), pp. 4-18–4-20, from [mirror](https://www.uclibc.org/docs/psABI-mips.pdf). `_gp_disp` requires consecutive relocation records and consecutive instruction addresses; high term is GP-P_hi and low term GP-P_lo+4. `observe_gp_disp` accepts ET_REL and an explicitly placed target PROGBITS section plus caller GP. It preserves valid adjacent same-symbol pairs and named unresolved half records, rejects duplicate relocation sites and repeated special highs, checks placement overflow, and projects low-32-bit fields without applying writes. Pure helpers expose GPREL16 signed-low arithmetic and signed-16 representability of the modular result, plus local GPREL32. The printed external GPREL16 formula uses +GP; pinned historical EE binutils `bfd/elf32-mips.c` lines 1241–1298 uses subtraction and [MCLinker](https://android.googlesource.com/toolchain/mclinker/+/13735032231ff57c72e0b25ac806dfc91bbd25b1/lib/Target/Mips/MipsRelocator.cpp) agrees. Preserve both explicit candidates, no default or general linker overflow ruling. Local-section GP0 is caller supplied. Historical BFD lines 5181–5208 also corroborate _gp_disp high/low placement terms. No symbol resolution, GOT allocation, loader, runtime GP selection or native algorithm change.

### R3.4 — remaining ordinary single-field projections

Directly reviewed MIPS ABI third edition [mirror](https://www.uclibc.org/docs/psABI-mips.pdf) printed pp. 4-16–4-20. `project_mips_field` implements NONE, 16, 32, REL32, 26, LITERAL, external GOT16/CALL16, GOTHI16/GOTLO16 and CALLHI16/CALLLO16 as pure caller-term projections. R_MIPS_16 uses a two-byte raw field (historical BFD HOWTO 319–332); the result exposes signed and unsigned fit separately, not a universal overflow decision. REL32 requires caller EA, not dynamic symbol/GOT resolution. R26 local uses the ABI's P region for addend reconstruction; independently compare decoded jump region using P+4 and retain alignment, never assume a truncated field is reachable. PC16 explicit unscaled (printed formula and historical BFD HOWTO shift 0, lines 457–470) and scaled branch-field models (LLVM D10565, 2015, shifted implicit addend; LLVM JITLink PC16). The scaled model uses byte displacement S+4*sign16(A)-P, preserving the encoded addend's own PC bias, checks alignment and signed-16 word range. No implicit PC+4 subtraction. GOT terms and literal mapping are supplied, local GOT16 association/slot allocation deliberately not implemented here. HI/LO and GP models stay in existing APIs. All projections are modular low-32-bit arithmetic with no image writes. Synthetic exhaustive and CLI cases added.

### R3.4 local GOT16/LO16 projection

ABI third edition p.4-20 (rendered again), historical EE BFD `bfd/elf32-mips.c` lines 4813–4881, 5365–5384. Selected adjacent REL GOT16/LO16 records with same local section symbol, distinct aligned file-backed PROGBITS sites; instruction addresses need not be adjacent. Reject other non-NONE relocations at the exact selected sites, including other REL/RELA sections, with bounded scan. Caller supplies actual destination, GP, slot address and slot value: no section placement inference or allocation. Preserve AHL independently from destination. Compute carry-adjusted page and signed-low consumer field; compare exact caller slot value to required page (stricter than historical BFD high-only reuse), and report slot alignment and signed GP delta fit separately. No execution, validity of opcode, overlapping byte-range relocation composition or write claim.

### R3.5 — explicit ERX provider policy observations

Rechecked the pinned single-title `erx/step2/erx_bindings.py` lines 11–20 and 68–110: raw ordinal matches are enumerated across same-name records, and the caller manages mission-specific rebinding. This is not evidence for universal ERX version negotiation or loader order. The new `observe_erx_provider_policy` is a separate native projection over `observe_erx_binding_candidates`: explicit caller active provider IDs and explicit ignore/exact-low16/exact-raw version policy, preserve every name match with active/version flags. Multiple matching records remain ambiguous, even when one is incomplete, zero, or has no ordinal. A unique record yields one of incomplete, missing ordinal, zero word or unique nonzero raw word; no target execution or binding claim. Duplicate active IDs, invalid policy, malformed input and provider limits refuse. Duplicate export records remain distinct. No IRX compatibility rule imported; genuine ERX loader compatibility still unknown. Native directed synthetic coverage; no new CLI interchange yet.

R3.5 native policy interchange: `--erx-provider-policy-json REQUEST` reads an explicit bounded version-1 whitespace-token request. The caller supplies raw stub header/slot, exact name bytes, opaque active IDs and provider export record observations. It validates the raw stub marker and slot, preserves raw versions and all matching records, and never dereferences supplied addresses or binds imports. Record termination and contents are caller observations, not authenticated ELF bytes. No inferred loader/version rule. Directed actual CLI tests include non-UTF8 name, uint64 max, >2^53 IDs, ambiguity and malformed requests.

The six post-F R3 implementation batches are complete within their bounded arithmetic, association and caller-policy scope. See [integrated acceptance](../validation/r3-formats-acceptance.md) for exact-source/test provenance, CI and private baseline comparison. General linker and genuine ERX loader rules remain unresolved.

### Sony placement candidate and group conflicts

The independent `sony_load_placement.hpp` observes an explicitly supplied additive base on IRX/ERX virtual PT_LOAD coordinates; it is a restrictive candidate, not a claim about the Sony loader. Original program fields and order remain visible. Overlapping memory, including BSS, is refused. Entry must be a complete file-backed executable word. `sony_group_conflicts.hpp` separately inspects immutable-window MHI16/ADDEND groups and adjacent LO16 sites, refusing duplicate sites without projecting an ordering or applying low relocations. No inferred connection between placement and a raw ADDEND. See [K5 evidence](../analysis/phase-k-guest-evidence.md).
