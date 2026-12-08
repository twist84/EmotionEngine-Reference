# Phase L — Executable peer discriminators

Authorised continuation 2026-12-08 after [Phase K acceptance](../validation/phase-k-acceptance.md). Target discriminating guest MIPS/PS2 observations, not host backends. No mandatory new dependencies, physical hardware or proprietary inputs.

## L1.1 — Exact hpsx64 INTC expression isolation

Reuse the verified v0500 archive and [qualified source screen](phase-k-guest-evidence.md#qualified-hpsx64-screen-result). Optional workflow verifies the archive and selected INTC source SHA-256, isolates exact statements at lines 228, 245, 268, 274 and 299, and compiles them unmodified in a deliberately narrow original adapter. Reject unsupported register/operand grammar instead of substituting a guessed expression. Raw mask versus bit-index inputs remain distinct. The adapter uses supplied 32-bit register and operand storage, avoids signed-literal high-bit shift, compares clear/toggle against existing latch helpers and set against raw mask union. No call to the complete handler, branch preconditions, bus mask, full register layout, IRQ delivery or hardware timing is claimed. Only metadata, identities and output rows are retained; no upstream code in the repository or artifact. CI pending.
