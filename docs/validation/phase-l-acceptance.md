# Phase L — Scoped executable peer discriminator acceptance

Accepted 2026-12-08 within the delivered scope. Baseline [Phase K acceptance](phase-k-acceptance.md) at [0da4e61](https://github.com/twist84/EmotionEngine-Reference/commit/0da4e6196636b89db8e5f02d9038ea97d67ecb06); final evidence implementation [93939b3](https://github.com/twist84/EmotionEngine-Reference/commit/93939b3b41a4618b0a0e4392e0c19b034308ca88). See [Phase L audit](../analysis/phase-l-peer-evidence.md) for exact pins, coordinates, artifacts, methods and limitations.

| Stage | Accepted evidence | Remaining boundary |
| --- | --- | --- |
| L1 | hpsx64 5160 checks: 1800 raw-mask leaves, 360 pending predicates, 3000 steps in 600 ordered sequences | Isolated expressions and ordered model composition, not whole handlers or hardware timing |
| L2.1 | QEMU 332 scalar inputs per mode; 22 ADDU and 10 SUBU differences; all 110 DADDU controls agree | Auto and explicit R5900 modes share one lineage; low64 and Linux-user only |
| L2.2 | Play! 492 targeted VU programs including 108 exact replays; 288 differ, 532 VF words and 96 raw flag words differ | Physical conversion saturation, multiply overflow, flags and precise timing unresolved |
| L2.3 | PCSX2 exact isolated TLBP and upstream type layout; 4032 ordinary comparisons, 1764 differences; 24 unjudged scratchpad inputs | Pinned host adapter, not full dispatch, other versions or scratchpad contract |
| L3.1 | Exact SRXGEN fixed-location handler agrees 251/251; title-specific ERX methods differ in 130/251; 11 unjudged malformed/conflicting observations | Includes 151 replayed inputs and 100 new controls; no complete runtime loader or physical placement proof |
| L3.2 | PCSX2 1296 D_STAT writes, 8192 interrupt-scheduling contexts, 1024 GIF states (7168 Boolean observations), 470 VIF initialisation/transfer controls | Named synthetic inputs, callback boundaries and isolated handlers; no DMA completion integration, real packet acceptance, actual IRQ delivery or physical timing |
| L4 | Integrated Linux, reference validation, historical comparison, both consumers, archive checks, complete tree compatibility review | Existing Phase K native sanitizer evidence retained; Windows deferred |

Numerical differences are retained as evidence, not treated as failing execution gates. Counts use the unit indicated; repeated fixture inputs and multiple projections are not independent hardware observations.

## Final integrated evidence

- [Linux 48066344736](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48066344736), job 147477246218: 151/151 CTest, 816/816 historical scalar/MMI, installed and embedded package consumers passed.
- [Reference validation 48066344739](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48066344739) passed at final evidence revision.
- Optional peer execution runs 48054725928, 48055081710, 48056185203, 48056185272, 48056583661, 48064164431, 48064942213, 48065872953 and 48066344920 were checked as completed successfully at their recorded revisions. Prior independently checked artifacts remain recorded in the chronological audit. The final device and historical archives were independently downloaded and verified again.

| Final artifact | ID | ZIP SHA-256 |
| --- | --- | --- |
| Device and VIF evidence | 16170840545 | e9adf0fbb8cbc328fcda837ee9199575c07fcf51c6cd5a17dd0438a5f9353675 |
| Historical integer comparison | 16170741968 | 61e6ecac686b79fc1d8f87ab73eb89bd9faadf6e1dca713ab7fe0c0e3a7a06b1 |

Both ZIPs pass CRC and published digest checks. Device archive embeds exact reference revision; all 10512 earlier device rows reproduce byte-for-byte and were independently recalculated, along with all 470 new VIF rows and fixture coordinates. VIF raw results SHA-256 77a6afe39e45624d4466fe4a085e4dd5e7cf03b805c94fcb1767f919b087fd34. Historical JSON SHA-256 44d49867f281c1269edd10f85b3effc9d6636ea6ffa71901ce24921323cc124a, exact final reference and historical pin 97469ffbed8631277b94e28d01dabd702aa97ef3; partition summary 70,714,10,22 with zero differences. No new physical observations.

## Compatibility and validation scope

Complete non-truncated recursive Git tree comparison, Phase K accepted baseline tree f7e239d3508dcd5df7cfd5855145b718144a17d8 versus final evidence tree c1c657ac0b94cf74bb2cf9c02851010dfb7a84ac: 587 versus 602 non-tree entries, 15 additions, seven modified paths, zero deletions. All 157 existing include blobs, seven CLI source blobs, production build/package files, generated data and native tests are unchanged. Changes are four optional peer workflows, ten new test-only adapter files, one new audit, five updated existing documents and two updated optional capture scripts. Package 0.1.0 and interface/interchange/source schema 1 remain unchanged. No shared inspection change or new private retail parity measurement.

[Phase K sanitizer run 48053429464](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48053429464) remains the accepted native baseline at c0d0755: 151/151 and both consumers, 113/113 instrumented commands. No new native implementation changes justify a rerun; this does not mean the new isolated peer adapters were sanitizer-tested. Windows remains intentionally deferred, with original platform steps and commented matrix retained. No new local native build or hardware execution.

## Residual disposition

- Retain [Phase I residual ledger](../analysis/phase-i-residual-ledger.md), [Phase K acceptance](phase-k-acceptance.md) and [discrepancy ledger](../discrepancies.md), including the withdrawn EE-019 claim.
- QEMU encoded-zero ADDU/SUBU, Play! VU conversion and overflow, and pinned PCSX2 TLBP observations remain implementation-specific. No reference change or silicon verdict.
- SRXGEN and the title-specific prelinker have distinct chain/low-opcode policies. EE-009 and actual Sony runtime loader, malformed native handler and genuine placement behavior remain unresolved.
- DMAC artificial reserved-bit contexts are not proof of actual writeability or delivery. VIF partial progress can coexist with zero return; real caller cursor advancement, DMA completion, GIF packet consumption/arbitration and interrupt delivery remain separate residuals. hpsx64 full device handlers were not executed.
- No production dependency, external submission, licence selection, proprietary redistribution or new host-specific AArch64 work.

L1–L4 accepted within the delivered scope. Further research is separately scoped by the owner; physical hardware is not a prerequisite.
