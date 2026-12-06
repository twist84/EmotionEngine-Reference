# DMA, VIF and GIF ordering

Separate DMA transport from consumer acceptance. Source-chain tags REFE, CNT, NEXT, REF, REFS, CALL, RET and END; TTE, TIE, IRQ, ASR and address/length fields affect transfer and completion. Tag bytes, optional tag transfer and payload are distinct.

VIF is stateful: command/payload can cross DMA boundaries. Track cycle, mode, mask, ROW/COL, BASE/OFFSET/TOPS, ITOP, MPG writes, UNPACK and launch/flush state. [Command inventory](../../data/hardware/vif-commands.json). MPG counts and destination must be validated before identifying code. GIF PATH1 comes from VU1 XGKICK, PATH2 from VIF1 DIRECT/DIRECTHL, PATH3 from GIF DMA. Arbitration, EOP, masks, FIFO/backpressure and IRQ visibility remain observable across host scheduling.

Sources: [source-chain audit](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M2_5_VIF1_SOURCE_CHAIN.md), [VIF1 consumer](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M2_6_NATIVE_VIF1_CONSUMER.md), [committed GIF traffic](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M2_3_GIF_GS_COMMITTED_TRAFFIC.md), [execution barriers](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/EE_EXECUTION_BARRIER_AUDIT.md). Historical implementation records, not complete hardware specs.

## Bitfield observation inventory

[Bitfield layouts](../../data/hardware/bitfields.json) cover VIF code, status and control, DMA source tags and CHCR/STAT, GIF tags and selected GS packed register payloads. Bit positions use numeric least-significant-bit indexing across the serialized word. Omitted bits are not automatically reserved. Data width does not establish supported MMIO access width, read/write semantics or reset value. Note the GIF tag high half contains sixteen four-bit register descriptors; NREG zero encoding and packet length semantics require separate validation.
