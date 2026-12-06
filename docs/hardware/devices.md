# IPU, SIF, timers and GS metadata

[IPU](../../data/hardware/ipu.json) records ten command identities and seven layouts. The pinned runtime handles nine; PACK falls through the unimplemented-command path. Input/output DMA use channels 4/3, and input starvation is distinct from completion. CTRL masks differ between the runtime and PCSX2. No VLC or codec tables copied.

[SIF](../../data/hardware/sif.json) distinguishes four hardware mailbox registers on both buses from software system register IDs and the 16-byte SIF CMD header. EE writes MSCOM/MSFLAG and clears SMFLAG; IOP writes SMCOM/SMFLAG and clears MSFLAG in the pinned bridge. Command IDs and DMA channel numbers are different namespaces. Readiness must be produced by the corresponding guest-side event, not inferred from a DMA request.

[EE timers](../../data/hardware/ee-timers.json) records four counter blocks and their IRQ lines. Mode control and W1C flags are separate. HOLD is indexed only for timers 0/1. The clock selector is not an absolute CPU cycle conversion; gate and blanking events require a scheduler model.

[GS registers](../../data/hardware/gs-registers.json) separates A+D register IDs, privileged MMIO addresses and pixel-storage mode IDs. Selected SDK packing fields are recorded with bit offsets and widths; aliases are retained. GS VRAM geometry and PSM values are source observations, not swizzle/addressing algorithms. Excluded questionable packing helpers require independent review, including DIMX and SYNCHV. Do not interpret SDK masks as authoritative writable masks.
