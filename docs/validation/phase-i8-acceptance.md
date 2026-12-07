# Phase I8 — Historical evidence reconciliation acceptance

Owner direction on 2026-12-07: new physical hardware measurements are not a prerequisite for Phase I completion. Existing specified, historical/reported, differential, source-inspected and synthetic evidence remains separately classified. Missing matched physical evidence remains explicitly missing.

## Validation

Implementation [d8d9e99](https://github.com/twist84/EmotionEngine-Reference/commit/d8d9e991cd7ab3b44b08cfcda0e5aee3319cc387); [structural validation 47939048359](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47939048359) passed. [Integrated Linux and Windows 47939048347](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47939048347) passed 134/134 CTest each, both package consumers, existing historical and interchange checks, and the new exact pinned-source integer comparison.

| Historical scope | Results per platform |
| --- | ---: |
| Scalar low64 (upper64 not established) | 70/70 |
| Scalar and packed full128 | 714/714 |
| Scalar zero-register low64 readback | 10/10 |
| Packed zero-register full128 readback | 22/22 |
| Total | 816/816 |

All four partitions have matching coordinate lists, protocol SHA-256 and native grouping SHA-256 across platforms; no disagreements. The comparison uses 32 selectors and three pinned transcripts, nine authenticated source blobs, original native probe and mathematical projections. The historical source is separately identified from the explicitly missing fresh physical stream. Do not double-count the two platform executions or infer unobserved register bits, exact compiler-selected encodings, or hardware timing.

Verified artifact 16113752623 (Linux), SHA-256 29e962b75f81282645776fcf31212fb573550084865f9ac51a7aa4fa039cb647; report a60d0d418c77e292f0703519cf8285bee71d818eb825efd0ab68f282145c4399. Verified artifact 16113653008 (Windows), SHA-256 ed4c8d6164c0b7ac53a40a823b1c60faa3f1347d34c50d506c5a401d95a2ecad; report d7673f0a6185946af89e0f0cd271916ed006b4938a4b4804123e8eb13a878b49. Both reports identify reference d8d9e99 and historical pin 97469ffbed8631277b94e28d01dabd702aa97ef3. Artifact digests and comparison coordinates checked independently after download.

## Residual disposition

The [detailed physical evidence audit](../analysis/phase-i-physical-evidence.md) reconciles prior historical numerical evidence, primary audit findings and the actual I6 peer discrepancies. Retain I6-D1 Play! conversion and overflow differences, I6-D2 exact QEMU ADDU witnesses, historical RSQRT and TriAce differences, unresolved ACC/flag/device timing questions and unsupported peer capabilities. H1 rendered GS material, H2/I2 compiler/toolchain residuals and the H7.4 evidence boundaries remain open. No model change, new physical measurement or private retail execution required.

I8 accepted within the recorded scope. Proceed to I9 integrated acceptance, including both reinstated platform gates and version-1 compatibility. No new licence choice, external submissions or production repository changes.
