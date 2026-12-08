# Phase L — Executable peer discriminators

Authorised continuation 2026-12-08 after [Phase K acceptance](../validation/phase-k-acceptance.md). Target discriminating guest MIPS/PS2 observations, not host backends. No mandatory new dependencies, physical hardware or proprietary inputs.

## L1.1 — Exact hpsx64 INTC expression isolation

Reuse the verified v0500 archive and [qualified source screen](phase-k-guest-evidence.md#qualified-hpsx64-screen-result). Optional workflow verifies the archive and selected INTC source SHA-256, isolates exact statements at lines 228, 245, 268, 274 and 299, and compiles them unmodified in a deliberately narrow original adapter. Reject unsupported register/operand grammar instead of substituting a guessed expression. Raw mask versus bit-index inputs remain distinct. The adapter uses supplied 32-bit register and operand storage, avoids signed-literal high-bit shift, compares clear/toggle against existing latch helpers and set against raw mask union. No call to the complete handler, branch preconditions, bus mask, full register layout, IRQ delivery or hardware timing is claimed. Only metadata, identities and output rows are retained; no upstream code in the repository or artifact. CI pending.

### L1.1 executable result

[fcb7a86](https://github.com/twist84/EmotionEngine-Reference/commit/fcb7a86d7ae60fc8fee8011b42876224b801a64d), [48054725928](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48054725928), job 147437171770, passed 1800/1800 comparisons. Artifact 16163534540 ZIP SHA-256 `ec8b0bd96777a2488552f4f5bd09b2166bbfc9df829986bca191f8594113541f`; downloaded digest/CRC checked; results JSONL SHA-256 `7c440d4f42a07030bd2bc51edb1dd9b5f330709118168ae81df3e1f66904c5cd`. Independently recomputed all 1800 unique coordinates, mask transforms and expected words; 360 per line, zero mismatches. All five operands are direct raw masks, not indices. Lines 228/245 take Data; lines 268/274/299 take Interrupt. Register member is Value in each. The two set statement hashes coincide after comment removal. This confirms raw leaf operations with the supplied widths, not the entire peer handler or calling convention.

## L1.2 — Exact pending condition and ordered latch composition

Attempt to isolate the exact one-line condition at line 327, requiring the same qualified status and mask Value operands connected by bitwise AND. No stream-output expression is used. Refuse any other grammar rather than inferring a predicate. Execute 360 pending checks and 600 explicitly ordered five-statement sequences (3000 steps) with the existing original latch helpers. The caller orders statements, not upstream control flow or interrupt delivery. Optional CI pending.
