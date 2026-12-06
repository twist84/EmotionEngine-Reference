# DMA, VIF and GIF ordering

Separate DMA transport from consumer acceptance. Source-chain tags REFE, CNT, NEXT, REF, REFS, CALL, RET and END; TTE, TIE, IRQ, ASR and address/length fields affect transfer and completion. Tag bytes, optional tag transfer and payload are distinct.

VIF is stateful: command/payload can cross DMA boundaries. Track cycle, mode, mask, ROW/COL, BASE/OFFSET/TOPS, ITOP, MPG writes, UNPACK and launch/flush state. [Command inventory](../../data/hardware/vif-commands.json). MPG counts and destination must be validated before identifying code. GIF PATH1 comes from VU1 XGKICK, PATH2 from VIF1 DIRECT/DIRECTHL, PATH3 from GIF DMA. Arbitration, EOP, masks, FIFO/backpressure and IRQ visibility remain observable across host scheduling.

Sources: [source-chain audit](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M2_5_VIF1_SOURCE_CHAIN.md), [VIF1 consumer](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M2_6_NATIVE_VIF1_CONSUMER.md), [committed GIF traffic](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M2_3_GIF_GS_COMMITTED_TRAFFIC.md), [execution barriers](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/EE_EXECUTION_BARRIER_AUDIT.md). Historical implementation records, not complete hardware specs.

## Bitfield observation inventory

[Bitfield layouts](../../data/hardware/bitfields.json) cover VIF code, status and control, DMA source tags and CHCR/STAT, GIF tags and selected GS packed register payloads. Bit positions use numeric least-significant-bit indexing across the serialized word. Omitted bits are not automatically reserved. Data width does not establish supported MMIO access width, read/write semantics or reset value. Note the GIF tag high half contains sixteen four-bit register descriptors; NREG zero encoding and packet length semantics require separate validation.

## Stream and access metadata

[DMA source-chain tags](../../data/hardware/dma-chain.json) describe all eight selectors, including the two-entry CALL/RET stack and the REFS support gap in the pinned VIF1 chain. Keep checked wide-address arithmetic, SPR mapping and consumer acceptance separate. Source and destination chain IDs are not interchangeable.

[VIF UNPACK formats](../../data/hardware/vif-unpack.json) capture all sixteen VN/VL selector positions (thirteen defined by the peer table), payload sizes, NUM/WL zero handling, skip/fill count arithmetic and mask/mode choices. S replicates one source lane; V2 repeats XY; V4-5 expands 5/5/5/1 fields and bypasses STMOD arithmetic. V3 W is unresolved: our runtime generic path initializes W to zero, whereas PCSX2 uses alignment-dependent data. Do not use this reference as an exhaustive UNPACK oracle. The pinned [VIF1 implementation](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vif1.cpp) and [PCSX2 unpack source](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Vif_Unpack.cpp) are the comparison evidence.

[GIF packet data](../../data/hardware/gif-packets.json) covers four FLG values, NREG=0 meaning 16, odd REGLIST padding and IMAGE/IMAGE2 payload length. Parser acceptance is not hardware timing.

[MMIO access observations](../../data/hardware/mmio-access-observations.json) describe 29 pinned runtime register write policies: INTC status W1C, INTC mask W1-toggle, DMAC status split W1C/toggle, selected global DMA registers and VIF command/state registers. In the observed FBRST reset path ROW/COL and resident VU code/data survive; command state is reset. STC resumes pending FIFO data without re-fetching DMA. These are implementation observations, not complete architectural reset or access semantics.
