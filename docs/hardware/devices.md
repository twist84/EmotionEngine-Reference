# IPU, SIF, timers and GS metadata

The [R4 primary hardware audit](r4-primary-audit.md) adds separate specification-derived constraints; the source-observed timer W1C candidate below does not resolve the primary OVFF acknowledgement ambiguity.

[IPU](../../data/hardware/ipu.json) records ten command identities and seven layouts. The pinned runtime handles nine; PACK falls through the unimplemented-command path. Input/output DMA use channels 4/3, and input starvation is distinct from completion. CTRL masks differ between the runtime and PCSX2. No VLC or codec tables copied.

[SIF](../../data/hardware/sif.json) distinguishes four hardware mailbox registers on both buses from software system register IDs and the 16-byte SIF CMD header. EE writes MSCOM/MSFLAG and clears SMFLAG; IOP writes SMCOM/SMFLAG and clears MSFLAG in the pinned bridge. Command IDs and DMA channel numbers are different namespaces. Readiness must be produced by the corresponding guest-side event, not inferred from a DMA request.

[EE timers](../../data/hardware/ee-timers.json) records four counter blocks and their IRQ lines. Mode control and W1C flags are separate. HOLD is indexed only for timers 0/1. The clock selector is not an absolute CPU cycle conversion; gate and blanking events require a scheduler model.

[GS registers](../../data/hardware/gs-registers.json) separates A+D register IDs, privileged MMIO addresses and pixel-storage mode IDs. Selected SDK packing fields are recorded with bit offsets and widths; aliases are retained. GS VRAM geometry and PSM values are source observations, not swizzle/addressing algorithms. Excluded questionable packing helpers require independent review, including DIMX and SYNCHV. Do not interpret SDK masks as authoritative writable masks.


## GS page-local address and transfer observations

`gs_address.hpp` provides independently derived bit permutations for
13 pixel formats (32/24, 16/16S, 8/4, high indexed and depth variants).
PSGPU24 is deliberately excluded. The five base layouts were
compared exhaustively against the pinned PCSX2
[block and column observations, lines 21–214](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSTables.cpp#L21-L214):
2048 word, 4096 halfword, 4096 alternate halfword, 8192 byte and
16384 nibble coordinates, all agreeing in the source comparison.
This is a source-level calculation comparison, not physical GS evidence.
No peer tables or implementation code are reproduced. Native tests
check boundary samples and nonoverlapping payload bits over every page.
Depth variants XOR 24 blocks for aligned pages, as observed in
[GSLocalMemory.h lines 479–483](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSLocalMemory.h#L479-L483).
High indexed formats share word addressing with payload offsets 24/28;
24-bit formats preserve unused upper bits. See
[transfer widths and masks](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSLocalMemory.cpp#L183-L189)
and [high-format masks](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSLocalMemory.cpp#L234-L236).
General base-pointer addressing, buffer stride, depth XOR with nonaligned
base, wrapping, CLUT, pixel conversion and transfer state remain open.

The same header decodes raw BITBLTBUF/TRXPOS/TRXREG/TRXDIR fields from
the existing register-layout inventory. Host-transfer sizing uses
destination PSM for direction 0 and source PSM for direction 1
([pinned runtime transfer interface](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_gs.h)).
Report logical bits and rounded byte/quadword counts, not actual FIFO
consumption or packet scheduling. Local copies, unknown formats and
zero dimensions return no extent. Raw width/order are retained without
interpreting the surface or rectangle traversal.


## Scoped IPU fixed-input and SIF mailbox observations

The independent contiguous-input projection in `ipu_observations.hpp`
checks FDEC, SETIQ and SETVQ before reading any payload. FDEC observes
32 MSB-first bits after FB but advances only by FB; SETIQ observes
64 bytes in stream order and SETVQ 16 big-endian bitstream halfwords.
The nonintra selector is retained separately; no zigzag matrix
permutation or codec tables are copied. Insufficient input returns
need_data without a partial result or cursor advance. The pinned
[bit reader](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ipu/ee_ipu.cpp#L187-L225),
[rollback](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ipu/ee_ipu.cpp#L441-L460)
and [command handlers](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ipu/ee_ipu.cpp#L591-L624)
are source evidence. A separate completion projection models the
post-decode/drain gate at
[lines 663–688](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ipu/ee_ipu.cpp#L663-L688);
it does not schedule DMA or deliver an IRQ. BCLR, VLC, codec output,
FIFO compaction and CTRL/BP reset semantics remain open.

`sif_observations.hpp` models the four normalized mailbox IDs
and EE software IDs, with explicit writer ownership and bitwise
set/acknowledge transitions. Reboot projection clears the IOP
mailbox, both flags and software ID 0x80000002, preserving the
EE mailbox and other software values. Based on
[ee_sif.h lines 62–119](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_sif.h#L62-L119)
and [IOP bridge lines 50–66](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/iop/iop_sif_mmio_link.h#L50-L66).
No implicit readiness publication, MMIO width rule, DMA/RPC
or reboot scheduler is inferred. Directed tests distinguish
rejected writes, selective acknowledgement and preserved state.

## GS surface address projection

The independent `observe_gs_surface_pixel` helper extends the page-local permutation to raw 14-bit BITBLTBUF block base, 6-bit width and 11-bit coordinates. The pinned [PCSX2 GSOffset construction and block lookup, lines 99–102 and 129–170](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSLocalMemory.h#L99-L170) corroborate page stride truncation for 128-wide pages, 256-byte base granularity, page offsets and applying depth XOR to the combined block address. [Pixel lookup, lines 219–255](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSLocalMemory.h#L219-L255) uses a partially masked row base; this query instead exposes the independent unwrapped byte address and an explicit final 4 MiB modulo-normalized projection. Do not compare the unwrapped value directly with all peer raw intermediate addresses. No assumption of legal odd/zero widths, rectangle traversal, pixel-format conversion, framebuffer register unit conversion, transfer state, or hardware wrap correctness. Tests compare every supported format at aligned multi-page coordinates with the earlier page-local query, all 16384 raw block bases for depth/color origin, and directed wrap, odd-width, zero-width and high-nibble cases. No physical GS observations.

## Nominal GS local-copy order and raw payload operations

The pinned [TRXPOS bitfields](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSRegs.h#L899-L908) and [Move implementation](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSState.cpp#L3059-L3275) establish DIRX/DIRY selection and the ordinary rectangle traversal. The new query describes nominal direction-selected coordinates for an explicit local-to-local descriptor and pixel ordinal, normalizing coordinates modulo 2048 in each dimension. The peer also applies overlapping-copy direction heuristics and masks X during its loop; this independent normalized projection is not an exact reproduction of those heuristics, Y intermediates, aliasing detection or hardware buffering. No overlap-safe copy is claimed.

Separate raw extraction/merge helpers project the low payload bits to and from the caller's storage unit, preserving unrelated bits. This corresponds to the pinned [read pixel helpers](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSLocalMemory.h#L671-L710) and [write helpers](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSLocalMemory.h#L818-L879), including 24-bit alpha preservation and indexed high-byte/nibble fields. All 13 formats are covered; ordinary PSMT4 requires an explicit nibble selector. These describe raw integer transfer payloads, not colour conversion, CLUT lookup, TEXA expansion, packet FIFO or hardware legality of cross-format copies. Tests cover all four direction values with wrap, every one-hot storage/payload bit across 14 format/nibble choices, preservation of every other bit and malformed inputs.

## Bounded GS local-copy execution

Re-inspected pinned PCSX2 [GSState.cpp lines 3059–3275](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSState.cpp#L3059-L3275). The peer traverses pixels with direction selection, special intersection/page heuristics and distinct raw payload widths; its buffering explanation is explicitly tentative. New `gs_transfer.hpp` uses independent normalized address and payload-bit projections, caller-owned exactly 4 MiB bytes, equal payload widths and bounded work. It classifies any source/destination payload-bit overlap, read-after-earlier-write and repeated destination bits, including normalized aliases, and does not confuse disjoint high/low nibbles with conflict. Default execution rejects overlap; explicit nominal-order and source-snapshot candidates demonstrate different outcomes without asserting hardware buffering or copying peer heuristics. All policies reject repeated destination bits and malformed descriptors before writes. Zero/fractional page strides and cross-width conversion remain unsupported. Directed synthetic tests cover 13 formats, little-endian fields, unrelated bits, forward/reverse overlap, alias and limits. No physical measurements.

## Logical GS host-transfer state

Re-inspected pinned [GSState.cpp lines 2282–2317](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSState.cpp#L2282-L2317) and [2907–3057](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/GS/GSState.cpp#L2907-L3057). These show separate transfer directions, host buffering and completion handling in the peer, not proof of hardware timing. The bounded logical-byte `c_gs_host_transfer` takes an explicit descriptor and 4 MiB span, plans active-side normalized pixel addresses in increasing X/Y order, snapshots downloads at begin and commits uploads only after exact logical byte count. Chunks may split a pixel or row; 24-bit data is contiguous, 4-bit payload is low-nibble first, unused terminal high nibble ignored on upload and zero on download. Excess bytes, wrong direction/extent, repeated destination bits and invalid stride reject without consuming input; cancel discards staged bytes. Packet qword padding, transfer-register rewrite/abort behaviour, FIFO/HWREG/BUSDIR/GIF arbitration, partial physical visibility, readback padding and timing remain separate evidence tasks. No automatic binding to a VRAM identity: caller supplies intended storage at completion. Tests cover all 13 formats, odd nibble count, row boundaries, snapshot semantics and 24-bit alpha preservation, fragmented/oversized/invalid chunks and cancellation.

See [GS transfer evidence and residual probes](gs-transfer-audit.md). A staged host stream is noncopyable; moving it transfers the logical payload and resets the old object to idle. Synthetic vertical overlap, independent pairwise interval oracle, colour/depth alias and partial-upload move tests supplement the earlier fixtures. CI pending.

## Bounded IPU fixed-command stream and FIFO observations

Re-inspected pinned [IPU bit reader/compaction, lines 179–264](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ipu/ee_ipu.cpp#L179-L264), [rollback 441–460](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ipu/ee_ipu.cpp#L441-L460), [fixed handlers, drain and status 538–803](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ipu/ee_ipu.cpp#L538-L803). Independent `ipu_stream.hpp` retains bounded explicit input fragments, command busy/starvation, BCLR offset, FDEC peek, SETIQ/SETVQ transmitted-order values, SETTH and complete-qword compaction only after success. No copied matrix tables or codec computation. Separate source-model CTRL/BP/TOP and output-qword drain projections preserve explicit accepted/refused outcomes; no inferred DMA delivery or IRQ. BCLR ahead of input waits; no implicit pull/top-up, hardware FIFO size, automatic scheduling, busy command overwrite or partial output. Tests exercise all byte split positions, cursor/parameter rollback, unaligned peek and compaction, thresholds, status counters, capacity and explicit drain. VDEC/IDEC/BDEC/CSC/PACK remain unsupported; no physical evidence claimed.

## SIF RPC raw records and correlation

Pinned PS2SDK [common/include/sifrpc-common.h](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/common/include/sifrpc-common.h) defines 32-bit guest field order; [EE RPC source lines 26–36,115–205,290–400,624–658](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/ee/kernel/src/sifrpc.c) uses 64-byte records and distinct BIND/CALL/RDATA/END behavior. [CMD send lines 60–102](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/ee/kernel/src/sifcmd.c#L60-L102) separates external data from command bytes. Independent `sif_rpc.hpp` reads exact 64-byte wire records, preserving raw fields, signed-word bits and trailing words, without native pointer casts. CALL and END have typed field queries. Candidate END correlation preserves all opposite-side matching client/original-CID observations; raw packet address, RPC ID and record ID equality are separately reported, not assumed. SDK bind/rdata echo packet addresses but CALL completion is not guaranteed to do so; no inferred uniqueness, server lookup, callbacks, DMA completion, thread wakeup or readiness. Explicit caller-supplied candidate list bounded; no dereference. Synthetic truncation, layout, ambiguous/reverse-direction and stale-ID cases.

## IPU bounded codec primitives

Pinned runtime [VLC and coefficient fields, lines 234–307](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ipu/ee_ipu.cpp#L234-L307) and [integer CSC, lines 393–425](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ipu/ee_ipu.cpp#L393-L425) inform independent caller-codebook prefix validation, raw DC and MPEG1/2 escape field projection and integer CSC/RGB16 candidates. Incomplete versus impossible prefix is a mathematical distinction, not the runtime's padded lookup invalid-code timing. No imported codec tables, full decoder, hardware numeric or dithering claim. Synthetic 256 prefix inputs, 131071 DC fields, 4096 MPEG2 escape fields, 512 extended MPEG1 cases and directed colour/threshold tests.
