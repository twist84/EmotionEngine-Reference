# Phase H6 — Device and runtime observations

## H6.1 — Pinned graphics submission policies

Source-inspected software conventions, not executed libraries, hardware measurements, or complete dependency audits. No third-party implementation imported.

### gsKit

Pin [19e43bcfb40a1ab76feab170385334122e0fe648](https://github.com/ps2dev/gsKit/tree/19e43bcfb40a1ab76feab170385334122e0fe648).

- [ee/dma/src/dmaCore.c](https://github.com/ps2dev/gsKit/blob/19e43bcfb40a1ab76feab170385334122e0fe648/ee/dma/src/dmaCore.c#L20), blob 61e8894dcb882982b23ed37a5e13c1bbed644f91, 20–56: ordinary wait polls channel CHCR.STR with iteration-count timeout; fast wait uses SYNC.L, SYNC.P and BC0 polling, without an explicit channel parameter. Do not convert its iteration count to time or infer that it polls a single specified channel.
- Same file 61–80,146–194: normal cached send clears CIS, synchronizes D-cache, supplies QWC/MADR and starts CHCR; cached chain clears QWC and supplies TADR. UCAB chain subtracts 0x30000000 and has no explicit SyncDCache call in that helper. Distinct address mapping and coherency preconditions; no universal cache exemption or independently verified cache effects.
- [ee/gs/src/gsCore.c](https://github.com/ps2dev/gsKit/blob/19e43bcfb40a1ab76feab170385334122e0fe648/ee/gs/src/gsCore.c#L124), blob 488ae6b058fd04711d3b3a855175c1876935b474, 124–126,170–187,555–614: FINISH CSR poll and VSYNC CSR poll are separate. Queue submission appends a packed FINISH write, closes DMA END, waits prior FINISH except first frame, acknowledges FINISH, waits DMA and sends a GIF chain. Nonpersistent queue changes buffer immediately after submission; persistent queue restores host bookkeeping and waits DMA before reuse. Do not infer hardware FINISH latency or copy persistent-state implementation.
- [ee/gs/src/gsTexture.c](https://github.com/ps2dev/gsKit/blob/19e43bcfb40a1ab76feab170385334122e0fe648/ee/gs/src/gsTexture.c#L243), blob 73ef218dfcb9924d4b8884ff5f9b9279628419b7, 243–334,348–418: rounds texture bytes to QWC; setup writes BITBLTBUF, TRXPOS, TRXREG, TRXDIR then separates IMAGE headers from DMA REF data. Immediate path emits END, with TEXFLUSH except CLUT texture case; waits before submit and before freeing packet storage. Queued path inserts separate transfer tags and conditionally TEXFLUSH; no immediate completion wait in inspected function. Neither proves all texture writes visible at DMA completion, and CLUT case is not a universal TEXFLUSH exemption.

### ps2gl

Pin [881fbae441c69ef1c8b40316e4054b670d364abc](https://github.com/ps2dev/ps2gl/tree/881fbae441c69ef1c8b40316e4054b670d364abc).

- [src/glcontext.cpp](https://github.com/ps2dev/ps2gl/blob/881fbae441c69ef1c8b40316e4054b670d364abc/src/glcontext.cpp#L64), blob b513dd05ee39c9d40edd2897ef36c290be33aaf0, 64–71,253–330: current/last/immediate VIF1 packets use uncached accelerated mapping and tag transfer; terminal End/Flush/Direct emits a packed A+D GS SIGNAL write with EOP and application signal identity. Immediate and normal render use distinct identifiers; forced immediate cancellation not implemented in inspected function.
- Same file 337–406,409–451,513–522: normal render drains completion semaphore before Send; interrupt handler reads CSR and SIGLBLID, recognizes owned signal and dispatches distinct semaphores, acknowledges CSR; VSYNC is handled in a separate else-if branch. This is handler priority policy, not hardware priority evidence. FinishRenderingGeometry waits semaphore; pglWaitForVU1 actually waits VIF1 DMA channel. Buffer swapping and delayed frees are caller/library lifetime policy, not a proof of VU1/GIF/GS completion. No assumption about signal mask packing beyond observed raw write; lower-level packet dependency not audited.
- [src/base_renderer.cpp](https://github.com/ps2dev/ps2gl/blob/881fbae441c69ef1c8b40316e4054b670d364abc/src/base_renderer.cpp#L401), blob 82887290d7d91113c9c56131d78bc1605972830d, 401–429: aligned microprogram storage, count in 64-bit instructions, REF length in qwords, MPG chunks at most 256 instructions, 256 encoded as zero, increasing micro address, MSCAL(0) after upload. No implicit guarantee that image fits unit memory or is the only microprogram.
- [src/linear_renderer.cpp](https://github.com/ps2dev/ps2gl/blob/881fbae441c69ef1c8b40316e4054b670d364abc/src/linear_renderer.cpp#L52), blob 78a1dc32e06206eeab86a018485288483c957d40, 52–67,231–247: context setup MSCAL(0), FLUSHE, BASE/OFFSET; per-buffer header then MSCNT. [src/indexed_renderer.cpp](https://github.com/ps2dev/ps2gl/blob/881fbae441c69ef1c8b40316e4054b670d364abc/src/indexed_renderer.cpp#L31), blob 075dd21f454709718b70ce89aa19305b23911c28, 31–46,135–197: same initialization, masked double-buffer S-16 and V4-32 unpack, STMOD/ROW/CYCLE changes and MSCNT. MSCNT address remains runtime TPC evidence, never inferred as zero from MSCAL(0).

### Reference implications and directed fixture

Keep DMA completion, GIF tag/EOP boundaries, GS register commands, signal identity, CSR/IRQ, semaphore publication and VSYNC distinct. A packet containing FINISH or SIGNAL is not a completion event; neither TEXFLUSH nor uncached mapping is an unconditional synchronization guarantee. Preserve ordered source bytes, path number and A+D payload. Existing stream API remains unchanged; no new arbitration or timing model.

Independent synthetic PATH3 IMAGE (non-EOP), TEXFLUSH and FINISH A+D followed by PATH2 SIGNAL with a synthetic full mask. Not a captured gsKit/ps2gl packet; combined command sequence is a reference framing fixture. Assert all nine ordered events, raw payload/address/path, EOP state, strict EOP inter-path conflict and rejection without publication. Strict local Release build of existing reference_device_streams passed 1/1 using verified H5.2 source archive and unchanged H5.3-relevant stream files; changed test blob verified before commit. New CI pending. No private ELF replay, peer execution or production modifications.

Next H6.2: pinned parallel-ps2 and Zmbor runtime/lineage and relevant SIF/IPU/cache source screen; keep runtime policies distinct from physical hardware.
