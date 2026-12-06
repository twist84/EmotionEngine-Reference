# IPU, SIF, timers and GS metadata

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
