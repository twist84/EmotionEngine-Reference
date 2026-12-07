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


## Scoped interrupt-latch and deferred publication observations

`irq_observations.hpp` projects INTC status W1C and mask W1-toggle,
pending status AND mask, D_STAT low-half W1C/high-half W1-toggle
and the pinned DMAC pending expression for channels 0–9 only.
Masked raises still latch status; changing the mask can expose an
already pending cause. The two line projections preserve all other
COP0 Cause bits and replace IP2/IP3 independently. Sources:
[INTC lines 6–54 and 78–102](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_intc.cpp#L6-L102),
[DMAC pending expression](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_dmac.h#L260-L267),
[DMAC line/raise/write paths](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_dmac.cpp#L150-L165)
([raise](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_dmac.cpp#L596-L606),
[write](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_dmac.cpp#L2053-L2059)).
Other D_STAT bits remain visible but are not treated as supported
channel causes. No Status gating or exception entry follows.

The deferred VIF1 publication observation accepts an explicit
consumer result. Pending, rejected and cancelled do not publish
the next channel state or latch completion. Successful completion
publishes channel state before raising channel 1; a chain rejection
records the sink rejection separately. See the pinned
[submit/finish/cancel paths](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_dmac.cpp#L384-L439).
The observation is for the deferred transaction boundary, not a
general DMA state machine or guarantee of scheduling order outside
that path. No host polling, arbitration, memory writes or IRQ
delivery is implemented. Directed tests exercise all encoded INTC
causes and physical DMA channels, simultaneous lines, masked
completion, toggles, acknowledgements and publication outcomes.


## VIF alignment and V3 fourth-lane comparison

`vif_observations.hpp` keeps two source models independent.
The pinned [generic VIF1 runtime, lines 263–299](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vif1.cpp#L263-L299)
initializes V3 W to zero. The pinned PCSX2
[x86 V3 emitters](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/x86/Vif_UnpackSSE.cpp#L205-L240)
and [ARM64 V3 emitters](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/arm64/Vif_UnpackNEON.cpp#L216-L251)
use the following-element lane with conditional zeroing. For 32/8-bit
elements the raw iteration must equal the emitter alignment to retain W;
for 16-bit elements an even iteration and the documented modulo-four
condition force W to zero. Setup and iteration are not generic
physical-address alignment:
[setup lines 243–249](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Vif_Unpack.cpp#L243-L249),
[iteration changes lines 167–210](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/x86/Vif_Dynarec.cpp#L167-L210).
Caller supplies raw emitter iteration/alignment (bounded 0..256 and
0..4), not a derived packet position. The query decodes XYZ from
little-endian source bytes, records both W candidates, preserves
signed/unsigned expansion, and reports missing lookahead explicitly.
It does not consume the fourth element. No implicit zero padding,
out-of-range reads, stream resynchronization or emitter scheduling
is inferred. Hardware applicability and packet-context derivation
remain open, including fill, split DMA and interpreter vs JIT paths.

The independent per-lane projection covers the pinned generic
[runtime mask/mode handling, lines 301–341](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vif1.cpp#L301-L341):
cycle clamp at 3, fill data redirected to ROW, mask selection of
ROW/COL/protected lanes, unsigned 32-bit row addition, mode 2/3
row updates only for data lanes, and V4-5 bypass of STMOD.
Neither helper implements a complete unpacker, and matching peer
source is not new console evidence.

The [STMOD historical differential](../validation/index.md#vif-stmod-historical-differential) now corroborates the mode/ROW projection for both VIF units, all four modes and diagonal ROW masking (336/336 recorded values). The native regression exercises the eight distinct input configurations independently of recorded output text. Fill, COL/protect masking, packed expansion and general packet timing remain separate evidence tasks.

## Bounded VIF UNPACK execution

Re-inspected pinned [generic VIF1 source lines 195–219,263–357](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vif1.cpp#L195-L357). `vif_execution.hpp` independently projects complete framed UNPACK commands into caller-owned VU data vectors, retaining explicit cycle, mode, mask, ROW/COL and TOPS. All 13 defined selectors have signed/unsigned raw expansions including V4-5; V3 requires explicit zero-W source-model policy, never chooses it by default. Planner exposes cycle, destination and source-vector index or fill, with skip/fill counts and unit-specific wrap. Active fill and masks use the pinned generic model, not physical fill evidence. Nonzero CL/WL required for execution (raw count query unchanged); VIF0 TOPS-relative and IRQ-marked UNPACK refuse; command padding is consumed as framed but never decoded as another source element. Validate entire payload before writes. No VU synchronization, DMA splitting, hardware write visibility or implicit peer lookahead. Synthetic tests cover all selectors, 65025 nonzero CL/WL pairs at NUM=0 (16646400 destination steps), masked fill/ROW update, wrap and malformed rejection. No new hardware observations.

## Local VIF command retirement and external boundary

The pinned [generic command dispatch and start completion, lines 362–532](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vif1.cpp#L362-L532) informs the independent bounded local packet context. Retire one complete command at a supplied aligned offset with explicit initial state and exact data/micro spans. NOP, STCYCL, BASE/OFFSET (VIF1), ITOP, STMOD, MARK (without IRQ), STMASK/ROW/COL, MPG and supported UNPACK update only their local fields. MPG preserves lower/upper word order, unit-specific pair wrap and uploaded pair count for caller invalidation; no code execution or stamp cache. Explicit start acknowledgment projects TOP/ITOP, DBF and next TOPS normalized to ten bits (the pinned runtime uses a raw sum; normalization is a bounded model choice, not a hardware verdict). Launch, flush, DIRECT/DIRECTHL, MSKPATH3 and IRQ-marked commands stop without retirement; no automatic acceptance, FIFO state or IRQ delivery. VIF0 unit-specific restrictions distinguish unsupported from external boundaries. Synthetic full packet, MPG wrap/truncation, TOPS double-buffer sequence, IRQ and unit rejection fixtures.

## Fragmented VIF transport and explicit external acceptance

Pinned [VIF1 pending input and command record paths, lines 631–761](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vif1.cpp#L631-L761) distinguish retained command words, staging, command advancement and IRQ suffix restrictions. The independent `c_vif_transport` is a bounded logical byte queue, not a hardware FIFO: caller-selected fragments may split command or payload, and a complete local command retires only at its front. Caller owns the local context and memory. Complete non-IRQ external frames carry stream-local offset/raw/length receipts; pending/rejected/cancelled dispositions preserve bytes and accepted removes only that frame. A stale or malformed receipt cannot advance the next command. The caller separately publishes external state, launch and IRQ effects. No automatic DMA completion, IRQ resume, unit migration, real FIFO capacity or backpressure timing. Explicit pending discard is abandonment, not retirement or hardware reset. Tests split a multi-command sequence at every byte boundary; verify incomplete-command preservation, external payload boundary, capacity, stale receipts, cancellation/rejection and VIF0/IRQ rejection.

## Complete flat VIF1 source-chain projection

Re-inspected pinned [DMAC source-chain preflight and consumer boundary, lines 833–1095](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_dmac.cpp#L833-L1095) and deferred publication lines 384–439. `dma_execution.hpp` independently plans complete immutable flat captures with explicit initial VIF1 source-chain state, bounded tag and byte budgets, repeated tag plus active-stack cycle detection, source tag and payload order, CALL/RET and TIE termination. REFS, unsupported address mappings and malformed ranges refuse. TTE is explicit: high-64-byte sequence or the pinned runtime's zero-padded qword candidate; these may differ when a VIF payload spans tags. Neither is an inferred physical FIFO guarantee. The plan contains candidate terminal CHCR/MADR/TADR/ASR and private payload bytes. Publication requires matching original state and explicit consumer disposition; pending, rejected and cancelled do not advance channel or latch IRQ; completed projects the channel update and D_STAT channel 1 latch, independent of masks. No real DMA or IRQ delivery, global arbitration, guest RAM mapping or automatic VIF acceptance. Tests cover subroutine reuse with distinct stack, exact payload, TTE candidates, TIE, budgets, cycle, REFS and stale publication.

## Ordered GIF path candidate and acceptance

Pinned [GIF event parser and ordered PATH1/PATH2 boundary, lines 115–262 and 303–383](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_gif.cpp#L115-L383) supplies source observations of PRE, register descriptor cycling, odd REGLIST padding, IMAGE/IMAGE2 and staged sink acceptance. Independent `gif_execution.hpp` plans caller-ordered PATH1/2/3 segments with per-path partial-tag and packet-open cursors, explicit tag-boundary versus stricter EOP-boundary candidates, conservative PATH3-mask refusal, and raw ordered events (including derived packet_end). No implicit priority, interruption, arbitration or DMA completion. Accepted projection requires matching original context; refused projection keeps it unchanged. No GS writes or hardware timing inferred. Tests cover partial REGLIST, high-half padding, PRE, all FLG values, path conflict, zero-loop non-EOP distinction, explicit masks, bounds and stale publication.

R4.2 initial DMAC register batch: EE-HW v6.0 HTML transcription pp.63–80 reviewed, not rendered diagrams. Nine global and 44 channel register instances, documented masks/access directions, D_CTRL selectors/release cycles, D_STAT documented status clear/mask toggle with stall/MFIFO/bus-error causes, D_PCR CPCOND0 and channel-enable predicate, MFIFO power-of-two size and alignment, CHCR mode/stack and normal/interleave nonzero-QWC observations. Primary projection separate from source-observed helpers; no DMA execution/arbitration/exception delivery. Tests cover 1,048,576 CPCOND0 pairs, 2048 control words, 176 channel predicate cases, 77 channel register queries, 640 start-field combinations, 28 ring sizes and directed status/invalid cases. R4.1 reference CI 47804964557 and library 47804964540 passed both platforms. New CI pending. Next source/destination chain restrictions, suspend/restart, and event boundary audit. No local or hardware execution claimed.
