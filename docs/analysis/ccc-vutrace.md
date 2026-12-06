# CCC and vutrace — comparison audit

## CCC

Pinned [359f25a77819099db4ee37ceccf584aeeccd93a5](https://github.com/chaoticgd/ccc/tree/359f25a77819099db4ee37ceccf584aeeccd93a5).
The source library is MIT; the README explicitly lists GNU demangler
GPL/LGPL components and other dependencies. No implementation imported.

The [symbolic header reader](https://github.com/chaoticgd/ccc/blob/359f25a77819099db4ee37ceccf584aeeccd93a5/src/ccc/mdebug_section.cpp#L11-L118)
and [procedure record](https://github.com/chaoticgd/ccc/blob/359f25a77819099db4ee37ceccf584aeeccd93a5/src/ccc/mdebug_section.h)
describe a 96-byte header (magic 0x7009), 72-byte file descriptors,
52-byte procedure descriptors, 12-byte local symbols and 16-byte
external symbols. Local symbol packed fields use 6-bit type, 5-bit
storage class, one reserved bit and 20-bit index. STABS marker is
(index & 0xfff00) == 0x8f300. This is a scoped little-endian source model,
not a complete ECOFF specification. CCC's print_header also identifies
dense/auxiliary/relative-file strides, but not optimization stride.
Raw procedure fields are candidate evidence; not function boundaries.

[Compiler quirks](https://github.com/chaoticgd/ccc/blob/359f25a77819099db4ee37ceccf584aeeccd93a5/docs/CompilerBugs.md)
include stale absolute offsets after moving .mdebug and ambiguous
built-in types. Strict reference parsing intentionally leaves moved
sections unresolved rather than guessing a correction. The documented
[JSON history](https://github.com/chaoticgd/ccc/blob/359f25a77819099db4ee37ceccf584aeeccd93a5/docs/JsonFormat.md)
and [serializer](https://github.com/chaoticgd/ccc/blob/359f25a77819099db4ee37ceccf584aeeccd93a5/src/ccc/symbol_json.cpp)
identify v15, optional addresses/sizes, function stack sizes and hashes,
and indexed relationships. A future adapter should verify version,
image identity and executable mappings and preserve source-scoped
type information. Do not assume current CCC JSON matches an older
Ghidra extension's stdump contract. No third-party executable required.

## vutrace

Pinned [2a4125abd64bbbe7d6a84c85637c9c2f78fe435b](https://github.com/chaoticgd/vutrace/tree/2a4125abd64bbbe7d6a84c85637c9c2f78fe435b).
GPL-3.0; no implementation imported. Its [README](https://github.com/chaoticgd/vutrace/blob/2a4125abd64bbbe7d6a84c85637c9c2f78fe435b/README.md)
documents a VU1 trace format (VUTR header, little-endian version,
v3 fixed-size packets). R holds 67 128-bit register slots, M and I
hold 16 KiB memory/code, r/m patch a register/word, L/S describe
memory accesses, and P publishes a snapshot. Old versions embed
host-specific PCSX2 structs; do not infer portable layouts.
The [reader](https://github.com/chaoticgd/vutrace/blob/2a4125abd64bbbe7d6a84c85637c9c2f78fe435b/vutrace.cpp#L743-L910)
has an exclusive upper bound for memory patch addresses that excludes
the last valid four bytes. Check against the writer and declared range
rather than copying that boundary. The pinned patch is tied to
PCSX2 e5bc1defa293524aa1da9cfbc568d5f986884801, not current PCSX2.
Its trace is interpreter evidence, not independent hardware proof.
Use delta frames, bounded streaming, code identity and recorded memory
accesses for potential comparison; keep GIF/GS ordering separate.

The pinned [producer patch](https://github.com/chaoticgd/vutrace/blob/2a4125abd64bbbe7d6a84c85637c9c2f78fe435b/pcsx2_e5bc1defa293524aa1da9cfbc568d5f986884801.patch#L365-L469)
emits aligned memory patches through 0x3ffc, confirming the reader
boundary discrepancy. The reference parser accepts that final valid word,
preserves raw register and memory-access values, requires initial full
state before delta packets, and never treats snapshot TPC as a proven
retired instruction or branch edge. The [trace register numbering](https://github.com/chaoticgd/vutrace/blob/2a4125abd64bbbe7d6a84c85637c9c2f78fe435b/pcsx2defs.h)
places TPC at VI slot 26. Tests use only synthetic v3 files.
