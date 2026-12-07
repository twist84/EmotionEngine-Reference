# Phase I6 — Scoped multi-emulator execution acceptance

Phase I6 validates actual execution of original synthetic instruction corpora by pinned external implementations and their comparison with independently constructed mathematical projections and the native reference. It does not establish physical hardware accuracy, complete instruction coverage or independent code ancestry.

## Accepted implementation

- Play! pinned 1f27232772e484bfb79364b751b84f41f4c87481: strict original VU1 VF captures, guest-visible MAC/STATUS projections, CLIP history and selected publication checkpoints, exact E-bit termination/PC. I6.1–2, I6.4, I6.8.
- QEMU R5900 pinned 5f48e76da75409ac7aa23716c8a626d8f40539ef: actual n64 Linux-user scalar low64 execution, automatic and explicit R5900 CPU selection, packed-copy controls and individually unsupported packed selectors. I6.3.
- DobieStation pinned 68dd073e751960fd01c839ac34ce6e056d70024a: direct interpreter encoded GPR dispatch, full128 destinations and unrelated-GPR change masks. I6.6.
- Iris pinned 90dae6afaa055444bdf89fa04f14cffafc271f9f: current cached EE single-step, strict synthetic bus fetch and post-step control checks, full128 destination/GPR mask. I6.9.
- PCSX2 pinned ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880: isolated direct invocation of actual scalar/MMI handlers, unchanged translation units, real register state, ordinary static section GC and strict link; decoder and full core not exercised. I6.11.
- Native multi-oracle transport and verified artifact importers reuse compare_oracles; no public interface change. I6.5, I6.7, I6.10, I6.12. See the [detailed evidence audit](../analysis/phase-i-peer-execution.md) for exact blob identities, capture configurations, artifact digests, raw disagreement coordinates and comparison limitations.

## Observations

| Scope | Coordinates | Agreement |
| --- | ---: | --- |
| Play! eight-pair VF | 46080 | 45968, 112 differing words in 108 programs |
| Play! ten-pair VF | 46080 | Same 112 differences; repeated projection |
| Play! raw flags | 8640 | 8616, 24 excluded overflow differences |
| Play! supported flag projection | 8640 | 8640; MAC Z/S, STATUS Z/S current/sticky, FCGET reset control |
| Play! nonzero CLIP | 7930 | 7930 (6344 FCGET, 1586 FCEQ); 25376 preserved VF words equal |
| QEMU scalar low64 | 480 per mode | 478 each; same two disagreements |
| QEMU packed-copy | 2 per mode | 2 each |
| QEMU packed selectors | 22 | Unsupported, SIGILL, not numerical comparisons |
| DobieStation full128 | 74208 | All match mathematical/native projection, zero unrelated changes |
| Iris full128 | 74208 | All match, zero unrelated changes |
| PCSX2 full128 | 74208 | All match, zero unrelated changes |
| Joint integer full128 | 74208 | 48 partitions, all known values agree |
| Joint integer scalar low64 | 480 | 478 all known agree; QEMU-only disagreements at ordinals 37,39 |

Full128 integer corpus includes the 480 deliberately repeated low64-initialized cases (49152 general, 24576 exhaustive byte, 480 overlap); QEMU modes share one lineage. Do not add repetitions and projections to claim unique hardware observations. Separate project lineage identifiers are not proof of independent ancestry. Hardware stream is explicitly missing. Unsupported is explicit unknown, not zero. No extent mismatch or same-lineage conflict in verified joint imports.

## Verification and residuals

I6.12 [56f066f](https://github.com/twist84/EmotionEngine-Reference/commit/56f066f183e083290f35b66aef661177dac56397) exact-source archive 16109929447 verified; GCC 14.2/Ninja Release strict 4/4 build and actual joint import of the four verified integer artifacts passed. Joint report SHA-256 681f3fb33aa4daefaf32525c281fa6a95ccb34ea6cf0222ad41a16c3653d9f45. Earlier three-peer mode also rerun successfully. All active I6 Linux gates passed. Final [I6.12 Linux run 47932385323](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47932385323) passed 132/132 CTest and both package consumers; structural validation 47932920623 passed after consolidation. No Windows pass claimed.

The Play! FTOI saturation/MUL overflow and QEMU ADDU zero-source findings remain [explicit discrepancies](../discrepancies.md), not hardware defects or reasons to alter the reference without stronger evidence. Peer workflows are optional; no peer source or proprietary data is vendored, no upstream submissions or production changes, no mandatory consumer dependencies. No fresh retail replay needed for test/evidence-only changes. Physical capture and specification reconciliation remain under I8; broad memory safety under I7. Earlier I1 rendered GS manual, I2 toolchain and H7.4 residuals remain open. Acceptance is scoped, not exhaustive.
