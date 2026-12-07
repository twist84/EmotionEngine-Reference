# EE hardware interfaces

For the active independent primary-field audit and distinction from source-observed models, see [R4](r4-primary-audit.md). The original device inventory below is a source-observed baseline, not a complete access specification.

[MMIO inventory](../../data/hardware/mmio-addresses.json) records named SDK addresses; not access widths, reset values or proof of presence.

| Block | Base/anchor (hex) |
| --- | --- |
| Timers 0–3 | 10000000, 10000800, 10001000, 10001800 |
| IPU | 10002000 |
| GIF | 10003000 |
| VIF0/1 | 10003800, 10003c00 |
| VIF0/1/GIF FIFOs | 10004000, 10005000, 10006000 |
| IPU out/in FIFO | 10007000, 10007010 |
| DMA channels 0–9 | 10008000, 10009000, 1000a000, 1000b000, 1000b400, 1000c000, 1000c400, 1000c800, 1000d000, 1000d400 |
| Global DMAC | 1000e000 |
| INTC | 1000f000 |
| SIO | 1000f100 |
| SBUS/SIF | 1000f200 |
| GS privileged | 12000000 |

## VU aperture discrepancy

[PCSX2 Memory.cpp](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Memory.cpp) maps 0x11000000 to VU0 code, 0x11004000 to VU0 data, 0x11008000 to VU1 code, 0x1100c000 to VU1 data. [Our VU0 mapping](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_memory.cpp) and [VU1 integration record](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M2_6_NATIVE_VIF1_CONSUMER.md) agree. [PS2SDK vif_registers.h](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/common/include/vif_registers.h) names the same apertures in reverse code/data order. Source discrepancy, not proven SDK runtime defect; independently confirm hardware and VU0 aliasing.

## Research sources

[DMAC](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Dmac.cpp), [VIF](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Vif_Codes.cpp), [GIF](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Gif_Unit.cpp), [IPU](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/IPU/IPU.cpp), [timers](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Counters.cpp), [SIF0](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Sif0.cpp), [SIF1](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Sif1.cpp), [GS privileged](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/common/include/gs_privileged.h), [register definitions](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/common/include/ee_regs.h). For each register document access widths, fields, reset, W1C/toggle, ordering and IRQ effects independently.

The SDK inventory now includes the previously omitted VIF1_BASE address.
Additional peer labels remain in [MMIO review observations](../../data/comparisons/ghidra-mmio-review.json), not architectural access rules.
