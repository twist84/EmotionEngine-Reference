# Phase M5 — Scoped flow and traversal acceptance

Accepted 2026-12-08 within the bounded original synthetic graph and provenance scope. See [flow audit](../analysis/phase-m5-zword-flow.md), [primary audit](../isa/primary-manual-audit.md), [M4 acceptance](phase-m4-acceptance.md), and [existing discovery model](../analysis/discovery.md).

## Exact tested revisions

| Revision | Gates and evidence |
| --- | --- |
| [85153707](https://github.com/twist84/EmotionEngine-Reference/commit/8515370758947206be3c534274276edb085c66b6) shared flow fixtures | [Actual pinned peer 48121694716](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48121694716), job 147673707053; 23 graphs, 46 original native policy projections; [Linux 48121694851](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48121694851), job 147673707358, 161/161 CTest, both consumers, 816/816 historical |
| [c5971d38](https://github.com/twist84/EmotionEngine-Reference/commit/c5971d38fc281e452ccc8775602db46e217d8a5e) reviewed annulled-path policy | [Linux 48123282256](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48123282256), job 147679390653; [ASan/UBSan 48123282333](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48123282333), job 147679391111; 161/161 each, both consumers, Linux historical 816/816; validation 48123282244 |
| [caa5e573](https://github.com/twist84/EmotionEngine-Reference/commit/caa5e573b24a21c47801b12e127b1eb8433ea12c) final native startup observations | [Linux 48124821878](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48124821878), job 147684895106; [ASan/UBSan 48124821572](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48124821572), job 147684894309; 161/161 each, both consumers, Linux historical 816/816; validation 48124821535 |
| [53aa36b7](https://github.com/twist84/EmotionEngine-Reference/commit/53aa36b7062d4e04904b7910e08e518a83a77874) final test-only tail controls | [Linux 48125844524](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48125844524), job 147688473383, 161/161, both consumers, 816/816 historical; [validation 48125843808](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48125843808), job 147688472110; strict local full discovery fixture and focused local instrumented added controls passed |

Actual relevant job logs inspected. Exact source and sanitizer artifact SHA-256, CRC and revision markers retained in the flow audit. Final historical artifact 16196722612 SHA-256 76c0ce25b07e07e13b24cb185bb813f398fb425be20dc1359ff2eaad724892ba independently verified. No fresh full sanitizer run for test-only 53aa36b7; full native baseline caa5e573 remains controlling. Initial local full instrumented fixture compilation timed out; focused build of exact added tail controls passed ASan/UBSan. Windows remains owner-deferred; historical Windows results do not validate these revisions.

## Executed peer and bounded projections

Actual pinned Zword 13399e63690f8a15fdede1657a841b2aa420dcf6, Rust 1.98.1 locked dependencies. Raw artifact 16196740876 independently verified SHA-256 3971bb92b4a7832af60897fa4b5b42f3d398ee42fcb181e2f7a1c9a95fa8ca33, ZIP CRC clean. Twenty-three original sparse cases; two legacy policies produced 46 native records. No new peer build needed for later comparisons.

| Entry-target projection | Match |
| --- | ---: |
| Direct edges | 15/23 |
| Intraprocedural candidates | 19/23 |
| Opt-in intraprocedural annulled candidates | 23/23 |

Only explicitly labelled peer delay-slot-end records are collapsed; intraprocedural call-target evidence excluded from traversed target sets. Original 46 native graph records preserved exactly. All four unresolved likely-slot differences resolved in the new opt-in projection. Entry-target matches are not complete CFG, path feasibility, timing or execution equivalence. Graph layout, independent ordinary entry into slots, warnings and call-return policies remain distinct.

## Accepted additive native scope

- Seven primary-reviewed scalar likely forms retain the possible annulled false path when a slot is missing or complex in the new library-only policy. Preserve unresolved boundary and delay metadata; no taken path or guessed call-return edge through it. Local 28 positive combinations, 56 old-policy preservation checks, 28 node-budget checks and negative/control fixtures passed; integrated and sanitizer gates passed. BLTZALL inconsistent prose and operation and COP likely forms excluded from the refinement; no new claim of complete instruction legality.
- Graph-local startup syscall observations qualify exact PS2SDK SetupThread, SetupHeap and FlushCache pairs with a unique observed sequential predecessor and no known competing incoming edge or slot context. Linked adapter rechecks bytes and executable mapping with explicit work budget. No traversed successor, BIOS return guarantee, implicit effects or global predecessor proof. All eight shared startup cases in each native policy agree with retained peer resume-address evidence; peer continuation is not adopted as a native edge.
- Tail provenance source review establishes that pinned Zword's general tail-jump promotion is X86 PE-specific. Existing EE narrow thunk shape, separate ordinary/delay membership and independent retained seeds remain controlling. New original ELF controls distinguish an unseeded direct jump from an independently seeded target, shared entry, linking/conditional transfer, complex slot and BSS-only mapping. No automatic function promotion, ownership, ABI or tail-call proof.

## Residuals and handover

The original direct-edge default, prior intraprocedural behavior, discovery and CLI/interchange outputs remain unchanged. No broader actual peer discovery differential, private retail replay, physical console observation or production repository change was made in M5. Keep tail-call/ownership ambiguities, unsupported likely cases, unresolved BIOS effects, possible context joins, and mapping/budget distinctions explicit. Wider synthetic or rights-verified public discovery is M7, four-build private regression is M8. Proceed to [M6 effects](../analysis/phase-m6-zword-effects.md), with no mandatory Rust dependency or upstream submission.
