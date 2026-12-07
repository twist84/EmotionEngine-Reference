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

Independent synthetic PATH3 IMAGE (non-EOP), TEXFLUSH and FINISH A+D followed by PATH2 SIGNAL with a synthetic full mask. Not a captured gsKit/ps2gl packet; combined command sequence is a reference framing fixture. Assert all nine ordered events, raw payload/address/path, EOP state, strict EOP inter-path conflict and rejection without publication. Strict local Release build of existing reference_device_streams passed 1/1 using verified H5.2 source archive and unchanged H5.3-relevant stream files; changed test blob verified before commit. [Linux CI 47878929981](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47878929981) passed, including both consumer modes. No private ELF replay, peer execution or production modifications.



## H6.2 — Runtime lineage and observation boundaries

Source inspection only, no peer build or execution. Pin [parallel-ps2 b21c33b45cfd72a6c81e651a44e2ed38fbd604d9](https://github.com/libretro/parallel-ps2/tree/b21c33b45cfd72a6c81e651a44e2ed38fbd604d9); [README.md](https://github.com/libretro/parallel-ps2/blob/b21c33b45cfd72a6c81e651a44e2ed38fbd604d9/README.md#L4), blob f7d05e746a31ac46178dff68c8a3797072eb51a8, identifies PCSX2 ancestry and AArch64 development. Pin [Zmbor d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4](https://github.com/m7kor/Zmbor/tree/d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4); [README.md](https://github.com/m7kor/Zmbor/blob/d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4/README.md#L16), blob 450f4f11994d53a9d7908712e2df9cffb830c5ce, 16,67,75–86 identifies PS2Recomp lineage, hybrid incomplete timing and optional SIF0 and GPU transport. Treat inherited code and cited PCSX2 expectations as related evidence, not independent votes.

### parallel-ps2 — source observations

- [Sif0.c](https://github.com/libretro/parallel-ps2/blob/b21c33b45cfd72a6c81e651a44e2ed38fbd604d9/pcsx2/Sif0.c#L129), blob 4e128160713b9dad163597243b4950af9182b165, 129–150,252–306: IOP->EE FIFO progress separately gated by producer free space and consumer whole qword availability, or each side's terminal state; busy alone is insufficient. Endpoint completion schedules events, later IRQ entry clears STR. Not an atomic cross-processor completion. [Sif1.c](https://github.com/libretro/parallel-ps2/blob/b21c33b45cfd72a6c81e651a44e2ed38fbd604d9/pcsx2/Sif1.c#L66), blob 1f8d7eff1be383a272cfc7ed1696a22e015b6c9c, 66–82,103–134,204–250: TTE sends two tag words, TIE+IRQ terminates source chain, stall address and whole-qword free-space gate EE progress. A residual 1–3 free words does not permit a whole qword move; separate terminal state can advance without data. Comments identify title-specific event delays; no physical timing inferred. The loop gating is a peer policy, not a general model of every IOP payload fragment.
- [IPU/IPUdma.c](https://github.com/libretro/parallel-ps2/blob/b21c33b45cfd72a6c81e651a44e2ed38fbd604d9/pcsx2/IPU/IPUdma.c#L37), blob 21318a623060dfa5d4cdb7032a12626e7f844566, 37–84,149–186,246–269: input bounded by mapping and FIFO accepted count; suspended DMA or absent request defers input; output bounded by QWC, OFC and contiguous mapping; update MADR/QWC by actual transferred qwords; output DMA IRQ and command-processing event scheduled separately. Terminal channel IRQ clears STR independently of command BUSY. No inferred FIFO watermark or physical event delay.
- [Cache.c](https://github.com/libretro/parallel-ps2/blob/b21c33b45cfd72a6c81e651a44e2ed38fbd604d9/pcsx2/Cache.c#L75), blob 2efeffe2da04248eb2b747907feb50d92f1efc85, 75–94,220–291: dirty+valid line writeback, hit and index invalidation paths; DXLTG performs a writeback and exposes only flags because internal tags hold host addresses, DXSTG preserves host address and changes flags. IXIN/BFH not modelled there. Source-level shortcut and storage convention, not architectural TagLo semantics or universal SYNC.L writeback.
- [Vif1_Dma.c](https://github.com/libretro/parallel-ps2/blob/b21c33b45cfd72a6c81e651a44e2ed38fbd604d9/pcsx2/Vif1_Dma.c#L161), blob 39800e1d1b59202f855c8bc65906c80894abc4de, 161–190,218–271,403–427: TTE stores high64 in padded host qword but initially submits only two words, retains partial stall offset; VU1 finish and PATH2 release paths distinct from terminal DMA IRQ. Stalled terminal chain not completed prematurely; queued program and pending worker notify handled before IRQ. Retain raw TTE bytes and separate host representation.
- [MTVU.c](https://github.com/libretro/parallel-ps2/blob/b21c33b45cfd72a6c81e651a44e2ed38fbd604d9/pcsx2/MTVU.c#L120), blob 8fa5a177a8fabab9cd27bac17b7c84b4b161c5b8, 120–145,611–617: documented lazy VIF unpack notification separates immediate release-store publication from wakeup; deferred kick is explicitly flushed before wait-empty, since that observation relies on work count. Source comments name other command, shutdown, full-ring and DMA/MFIFO end flush points; this audit directly verifies wait-empty and VIF1 DMA end call sites, not every caller. This is host scheduling correctness, not guest hardware timing.

### Zmbor — source observations

- [Kernel/Stubs/SIF.cpp](https://github.com/m7kor/Zmbor/blob/d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4/ps2xRuntime/src/lib/Kernel/Stubs/SIF.cpp#L297), blob b6805b6c123d27c3542e61bcc9600bbbdfb522f3, 297–337,647–664,1114–1125,1213–1216: HLE receive slot serialized via in-flight flag and handler return callback; DMAC ownership suppresses HLE cause-5 delivery and leaves queued HLE packets untouched; transfer status differs between ownership modes. Cache writeback stub returns zero without modelling cache. Do not interpret return value as proof of cache visibility or infer SDK DmaStat semantics.
- [docs/decisions/0001-gs-raw-gif-seam.md](https://github.com/m7kor/Zmbor/blob/d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4/docs/decisions/0001-gs-raw-gif-seam.md#L14), blob 4713a2620754e295135027067aa8b7dcfd4d63f7, 14–39: proposed raw backend seam retains guest-visible SIGNAL/FINISH/LABEL/CSR handling at frontend, stream-order privileged snapshot and earlier-call visibility for readback. This is a design record, not proof of all current backend behaviour.
- [ps2_vif1_interpreter.cpp](https://github.com/m7kor/Zmbor/blob/d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4/ps2xRuntime/src/lib/ps2_vif1_interpreter.cpp#L645), blob 0bf2d3b250f681c14a4732a27bfb69a9c94a3e9d, 645–679,783–880: partial PATH2 IMAGE payload re-tagged for backend, including synthesized EOP on final portion; MSCAL/F latch TOP/ITOP and toggle DBF, MSCNT has separate callback without static PC; partial MPG retained but out-of-range tail clipped rather than modelling wrap. Distinguish transformed packets from original raw stream, exact micro image and launch identity. No new legality or wrapping rule.
- [IPU semantics document](https://github.com/m7kor/Zmbor/blob/d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4/docs/engineering/PS2_IPU_SEMANTICS.md#L17), blob 8a9b64e243b930b3f2f5265012fe1f4c51bc761f, 17–26,32–33,46–51: records source/model differences and unknowns for CSC below TH0, alternate-scan quantizer indexing, busy command writes and VDEC/FDEC short input; completion when input and output capacity permit in its model, not hardware timing. This item is document inspection, not verification of decoder implementation.

### H6-D1 — GIF sort ordering precondition

[Arbiter implementation](https://github.com/m7kor/Zmbor/blob/d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4/ps2xRuntime/src/lib/gs/ps2_gif_arbiter.cpp#L22), blob 04100bd5670d7416b5edb6897eb3cc2487407214, 10–68; [header](https://github.com/m7kor/Zmbor/blob/d3d91a1e38a006b26a01863fe69ab8d6d8e1e6e4/ps2xRuntime/include/runtime/gs/ps2_gif_arbiter.h#L8), blob c5353a97349ab0155b8efa05374ea10b474d7f02, enum paths 1,2,3. Queue copies submission data and marks first-tag IMAGE/IMAGE2 and DIRECTHL; then stable-sorts with pairwise PATH3 IMAGE precedence over DIRECTHL and otherwise numeric path priority.

Minimal synthetic relation witness, directly derived from lines 41–53, no imported code:

| Label | Submission | path2DirectHl | path3Image |
| --- | --- | --- | --- |
| A | PATH2 ordinary DIRECT | false | false |
| B | PATH2 DIRECTHL | true | false |
| C | PATH3 IMAGE | false | true |

Comparator results (row is left operand, column right):

| less | A | B | C |
| --- | --- | --- | --- |
| A | false | false | true |
| B | false | false | false |
| C | false | true | false |

A and B compare equivalent, yet A precedes C and C precedes B; strict transitivity would require A precede B. This violates the strict weak ordering precondition of std::stable_sort if all three submission classes occur in the same queue. Source-level witness, not an actual peer execution or observed retail failure; queue reachability with all three not established. A stable sort does not resolve the inconsistent relation. Any peer correction would need a consistent ordering or stateful arbitration model, and separate evidence for actual guest-visible behaviour. No upstream report sent, no reference implementation changed, no hardware arbitration winner inferred.

### H6.2 disposition

Fourteen source/document blobs across two pins (seven per project). Keep separate transport progress, endpoint IRQs, guest command completion, host work publication/wakeup, and raw versus transformed GIF bytes. Existing reference APIs already separate many of these observations; do not import model-specific timing or the invalid comparator. H6.2 source audit complete; directed reusable invariant tests and H7 validation infrastructure next. Documentation-only commit; no new native/peer/retail execution claimed.

## H6.3 — Bounded independent invariant fixtures

Additive `runtime_observations.hpp`: `observe_qword_progress` projects whole-qword payload progress under caller-supplied permission, requested QWC, FIFO words available and contiguous mapped QWC. No inference of tag handling, address alias, FIFO hardware capacity, endpoint completion or interrupt. `audit_strict_weak_order` checks a finite row-major binary relation (up to 64 elements), rejecting malformed matrices and returning a deterministic witness for reflexivity, strict transitivity or equivalence transitivity violations. It does not sort or choose an arbitration policy. The H6-D1 matrix is rejected; an artificial total ordering is a positive control, not a proposed peer or hardware correction.

Independent local GCC 14.2 C++23 -O3 -Wall -Wextra -Wpedantic -Werror compile and executable test passed: 5,832 payload capacity/permission combinations and full uint32 boundary; all 512 relations on three elements matched an independent integer-rank oracle (13 valid relations); malformed and 64-element bound tested. Both new files match local Git blob hashes. New CTest registration and integrated Linux CI pending. No peer execution, new hardware evidence or shared inspection changes. H6 scoped acceptance after CI; H7 next.
