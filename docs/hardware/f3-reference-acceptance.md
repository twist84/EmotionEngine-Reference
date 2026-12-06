# Formats and device reference audit (F3)

This audit consolidates scoped independently executable observations, not a full PS2 device or loader implementation. The original F3 extended deliverable is accepted within this documented scope at ad0ebbed88b66b98a28999a1e69d18650478e67a; [integrated CI 47696336762](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47696336762) passed Linux (146230067461) and Windows (146230067735). Windows continues asynchronously relative to development per owner policy and is recorded separately. No new hardware tests or local builds are claimed.

## Evidence and accepted implementation boundaries

| Domain | Reference and evidence | Explicit residual |
|---|---|---|
| ERX/Sony relocations | Raw module records, import/export ordinal correlation, bounded address windows, DVP_27_S4 and MHI16 chain projection; CI 47691464281/47691575955 both platforms; 393216 synthetic halfword comparisons | Version/active-module selection, relocation application, LO16 association, full loader |
| GS | 13 formats, page and surface mapping, wrapped physical payload overlap, explicit copy models and logical host stream; [GS audit](gs-transfer-audit.md), CI 47692888593 both platforms | Physical wrap legality, colour conversion, real copy buffering, register rewrite and FIFO visibility |
| VIF | 13 UNPACK selectors, explicit V3 zero-W candidate, nonzero cycle plans (65025 pairs), state/MPG, local retirement, fragmented transport; CI 47693189203/47693339179/47694271784 both platforms | V3 peer packet-derived alignment, zero cycles, physical fill, interrupt resume, launch/flush timing |
| DMA/INTC | Flat chain preflight, CALL/RET/TIE, explicit TTE candidates, deferred consumer publication and independent interrupt latch/line observations; CI 47695058372 both platforms | SPR/REFS/MFIFO, partial DMA, priority, arbitration and physical interrupt timing |
| GIF | Caller-ordered PATH1/2/3 raw event plan, partial tags, tag/EOP candidates, mask and explicit acceptance; CI 47695235914 both platforms | Physical path arbitration, suspension and interleaving, GS effects remain external |
| IPU | Bounded fixed-command stream, explicit drain, caller-codebook VLC, DC/escape and integer CSC candidates; fixed stream CI 47695416443 both platforms, codec CI 47696164794 both platforms | Full MPEG tables, inverse quantization, IDCT, PACK, dithering, malformed-code timing and physical FIFO |
| SIF | Raw mailbox/reboot projection, SDK 64-byte RPC records and explicit completion candidates; CI 47695867100 both platforms | Service execution, active request identity, DMA ordering, remote readiness, reboot synchronization |

Sources and exact pins are retained in [sources](../sources.md), [device ordering](dma-vif-gif.md), [device notes](devices.md), and the existing ELF/IRX format notes. Synthetic fixtures are implementation regressions, not new hardware observations. The historical VIF STMOD differential is 336 recorded words already counted in the existing independent offline corpus; never count repeated platform or package runs as additional physical results.

## Residual evidence and minimal probes

- ERX: inspect multiple simultaneously loaded same-name libraries, version selection, lifecycle ordinal gaps, unresolved imports, complete relocation records and runtime loader outcomes. Keep raw inputs and chosen providers independent of inferred semantics.
- GS: see the directed overlap, transfer, register and wrap tests in the separate GS audit.
- VIF: vary byte/qword packet alignment and V3 element width, NUM, CL/WL, fill/skip, masks, TOPS, fragmented DMA, interrupt stop/resume and exact memory observation. Keep V3 candidates distinct.
- DMA/GIF: vary TTE at command versus mid-payload boundaries, masked PATH3 requests, EOP versus completed tags, PATH1/2 contention, REFS stall, pending and cancelled consumers and D_STAT/Cause observations. Do not infer device completion from request acceptance.
- IPU: record exact bit offsets, partially supplied input, valid/invalid VLC, DC and escape fields, raw coefficients and output for MPEG1/2; compare integer colour thresholds, clipping, dithering and RGB packing. Capture BUSY/BP/TOP/CTRL, input/output DMA and completion independently.
- SIF: retain direction, raw command and external data spans, client/packet lifetime identity, BIND success/failure, CALL response mode and RDATA/END/direct-DMA alternatives. Probe guest readiness and reset ordering separately.

No mandatory production integration, automatic scheduler, general hardware-accuracy percentage, copied proprietary inputs or unlicensed codec tables. Unsupported execution is explicitly bounded/rejected rather than silently approximated.

Integrated public package consumer covers immutable DMA chain planning, VIF command retirement and explicit channel/IRQ publication, plus GIF packet end, CSC and SIF BIND. The result validates composition, not automatic device scheduling. F3 is 4/4 original deliverables; Phase F is 14/16. The residual table is intentionally retained.
