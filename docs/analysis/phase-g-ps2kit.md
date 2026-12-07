# G6.1 — ps2kit CodeWarrior overlay profile

Pinned [ps2kit f88f20d3](https://github.com/vs-sr-dev/ps2kit/tree/f88f20d367b325ee118aabb16996ae24f28e671c), inspected 2026-12-07. [mwo3.py](https://github.com/vs-sr-dev/ps2kit/blob/f88f20d367b325ee118aabb16996ae24f28e671c/mwo3.py), blob c10847c544b42818693d0a942f7538e99dbb856a, lines 1–75 (header and placement), 78–137 (entry candidates and host references), 140 onward (synthetic ELF view). Source-inspected profile; peer reports Extermination validation, not an independently reproduced retail result. No retail bytes or peer implementation copied.

## Raw profile

| Offset | Bytes | Peer interpretation |
| --- | ---: | --- |
| 0x00 | 4 | MWo3 magic |
| 0x04 | 4 | Overlay number (reported one-based) |
| 0x08 | 4 | Load address |
| 0x0c | 4 | Text byte size |
| 0x10 | 4 | Data byte size |
| 0x14 | 4 | BSS byte size |
| 0x18 | 4 | BSS start |
| 0x1c | 4 | Repeated BSS start |
| 0x20 | 32 | Original filename byte field |
| 0x40 | Variable | Text followed by data |

All numeric words are little-endian. The peer's text-coordinate interpretation is load+0x40, data follows text. Its prose BSS alignment formula is ambiguous about the header's contribution; its synthetic ELF view uses the stored BSS start and includes the header in its loaded image. Preserve the raw addresses independently of either inferred formula. Empty/multiple same-address host PT_LOAD entries are candidates for overlay reservations, not identity or simultaneous ownership evidence.

## Independent native reader

`ee_reference/mwo3.hpp` exposes `read_mwo3` for the bounded exact-length profile: 64-byte minimum, magic, widened size arithmetic and exact text/data extent. Raw filename field is retained with bounded prefix bytes (no lossy text decoding), including full-width nonterminated names. The placement query retains 64-bit half-open intervals and independent observations for repeated BSS agreement, 128-byte alignment, BSS after image, address-space fit and text alignment. Contradictory coordinates are returned explicitly; no ELF fabrication, loading, inferred entry point or relocation. Zero-length payload is structurally accepted, not proof of a valid historical overlay.

Directed native fixture: valid text/data/name, every truncated length 0–75, invalid magic, overflowed payload lengths, 32-byte nonterminated name, 32-bit address overflow, conflicting/overlapping BSS, misaligned text and empty payload. CI pending. Header-only addition; no existing ee-elf path changed.

## Next investigation

Peer entry seeds combine direct JAL, stack setup after return/delay and padding, and raw words/host references. Compare with existing bounded discovery; direct JAL uses PC+4 upper region, not the overlay start as a universal base. Do not treat an address shared across overlay variants as a confirmed function or ownership relation. Review MDEBUG PDR symbol value interpretation separately. Add optional native CLI/interchange and actual synthetic format validation before accepting G6.1; no retail inputs needed until shared ELF inspection or private parity conditions change.

G6.1 validation: [library CI 47823898782](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47823898782) Windows passed, Linux passed; structural CI 47823896297 passed. Exact archive 16062500169 commit 1c7d61717113636534d03d5b288c1a44e56f6e4a verified, GCC 14.2/Ninja Release focused 2/2 including G4.1. Rebuilt ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 matches accepted baseline. No new private retail run. G6.1 native scope only; CLI and broader overlay analysis pending.

### G6.1 standalone CLI integration

Added `ee-mwo3 <overlay-file>` and reusable `mwo3_json.hpp`. Version-1 single-record JSON includes exact raw name bytes, separate file and candidate loaded half-open intervals, and independent placement diagnostics. 256 MiB input cap; malformed file exits nonzero without JSON. Contradictory placement is valid as raw evidence, not a loadable image. No existing `ee-elf` source or header dependencies changed. Actual CLI fixture checks deterministic output, full schema, high coordinates past 32-bit boundary, arbitrary bytes, malformed and missing input. CI pending; no retail format validation claimed.

## G6.2 MDEBUG file-relative associations

Pinned [ps2kit mdebug.py](https://github.com/vs-sr-dev/ps2kit/blob/f88f20d367b325ee118aabb16996ae24f28e671c/mdebug.py#L65-L108), blob 2eb2a6962f71a4496370f905b77d495aefc0f68f, enumerates FDR-local procedures and associates PDR symbol indices relative to FDR isymBase. It uses the symbol value as an absolute address and describes PDR adr as file-relative; do not generalise that report to every producer. [CCC mdebug_section.cpp](https://github.com/chaoticgd/ccc/blob/359f25a77819099db4ee37ceccf584aeeccd93a5/src/ccc/mdebug_section.cpp#L125-L177), blob d915bb731aec5961edb720f69967b758d5640e0c, corroborates FDR string/symbol/PDR bases and local symbol association but supports a moved-debug-section offset heuristic; we retain strict absolute offsets. [Historical BFD sym.h](https://github.com/GirianSeed/ee-gcc/blob/3d6b34a8b812a350cf0837df78060253b67dd748/include/coff/sym.h#L113-L125), blob 76204af59adc82a4b351ac01a8b3e0d469888db6, declares unsigned ipdFirst, signed cpd; [mips.h](https://github.com/GirianSeed/ee-gcc/blob/3d6b34a8b812a350cf0837df78060253b67dd748/include/coff/mips.h#L195-L207), blob d4665b1f3964bf92d6592f091e27dae73fbaa127, and [ecoffswap.h](https://github.com/GirianSeed/ee-gcc/blob/3d6b34a8b812a350cf0837df78060253b67dd748/bfd/ecoffswap.h#L182-L206), blob 0d28d16883e1345522c26e14bc82d5138999a3b8, corroborate raw 16-bit positions. ps2kit unpacks first as signed and count as unsigned; CCC treats both unsigned. Preserve raw words, reject high-bit count interpretation as disputed, and use widened bounds before indexing. This is source comparison, not primary ABI proof.

Added independent `mdebug_files.hpp`: `c_mdebug_files::open` reuses existing raw parser, `descriptor` preserves the full 72-byte FDR, `file` bounds local string/symbol/procedure ranges, `association` resolves caller-selected relative PDR ordinal to local symbol/name bytes, retaining raw PDR address, raw SYMR value and widened file-base-plus-PDR candidate and agreement flag. Missing filename sentinel retained, no overread of per-file strings, no ownership/entry selection; multiple file contexts may share a PDR. Fixture tests conflicting candidate addresses, high-bit counts/bases, range overflow, invalid local index, unterminated local name, arbitrary bytes, missing name, non-procedure symbol, empty string table with stale offset and overlapping FDR procedure ranges. CI pending. Additive API only, no existing ee-elf code changed.

G6.1 CLI validation: library CI 47825761075 both platforms passed, Linux full 81/81 CTest. Local exact-source GCC 14.2/Ninja Release 2/2 focused native and CLI tests; ee-elf rebuilt SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 identical. No shared inspection behaviour change or private retail test.

G6.2 exact tracked-source archive 16062873842 inner SHA eddc7e711c495a0d70b8420dc7a2fead5e0ac169 verified; GCC 14.2/Ninja Release native MDEBUG tests 2/2 passed (0.01 s), structural CI 47827332065 passed; library CI 47827332071 Linux passed, Windows in_progress. No existing ELF or discovery input source changed; no private retail rerun. CLI association export and broader MWo3 discovery are separate follow-ups.

## Subsequent conflicting overlay evidence

See [G3 CodeWarrior audit](phase-g-mwcc.md): pinned Decompedia describes the final two header words as static initializer endpoints, not repeated BSS start. Existing raw fields are lossless, but BSS-named observations are ps2kit profile hypotheses only. No evidence chooses between interpretations; future neutral raw-word and alternative-view addition must preserve version-1 output.

G3.1 adds the opt-in raw header view; both source interpretations remain unresolved. Default MWo3 API and exact JSON record unchanged. See [G3 audit](phase-g-mwcc.md).

## G6.3 overlay-local entry evidence

Pinned [mwo3.py](https://github.com/vs-sr-dev/ps2kit/blob/f88f20d367b325ee118aabb16996ae24f28e671c/mwo3.py#L78-L137) scans raw JAL, leading nonzero words, ADDIU stack-frame shapes following JR RA/delay/padding, raw words and host references landing on entry-like shapes. Existing discovery already supports direct JAL and frame/leaf candidates for ELF, but overlay identity is not an ELF PT_LOAD ownership relation. The peer uses overlay-start high bits for local JAL and instruction-PC high bits for host JAL; general R5900 uses PC+4. New independent bounded `mwo3_entries.hpp` preserves separate evidence rows with target word, source file offset and raw word or caller-supplied external key. ADDIU and DADDIU negative SP frame shapes; only text/data scanned, data tail bytes counted, no header or guessed ownership. Direct JAL is raw shape evidence even if the target is zero or unverified code. Duplicate references retained; no CFG proof or automatic seeds added. Text interval alone must fit and align; disputed BSS fields do not veto observation. Limits 1048576 words/references, 65536 evidence rows; fails transactionally. Optional `ee-mwo3 --entries` uses no external inputs; library can accept explicit opaque external references without asserting resident overlay. Synthetic region crossing, malformed and raw provenance tests; CI pending. Existing default MWo3/ELF outputs unchanged. No retail overlay present in pinned SDBZ ELF inputs.

G6.3 exact archive 16067401773 inner SHA 931b4c53ddb52a6edef1165602153ca8083ad5b8 verified; GCC 14.2/Ninja Release focused MWo3/header/entry CTest 5/5 (1.97 s). CI 47837557133 passed Linux and Windows, including native and CLI fixtures and package consumer modes.
