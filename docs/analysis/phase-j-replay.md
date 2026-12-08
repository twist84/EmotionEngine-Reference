# J6 — Isolated replay and lifting evidence

Exact peer pins in [J1 inventory](phase-j-source-audit.md); no private captures or retail game input.

- [BozoEngine replay specification](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/docs/specs/replay.md), blob `77bd6620acb8a45d5d9589276efe528acbdc231b`, lines 24–27, 60–92, 94–100: ordered external records with kind, target, arguments and side effects, separate remaining-call/exception/budget verdicts, chained memory, and explicit provisional zero/ignored-register behavior. [capture.h](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/tools/replay/capture.h), blob `95c7a6efeb985813c20ee44d1a5ea41ac28fa32b`, lines 13–35, 49–79, 90–97: 332 context words, flat memory runs and external state changes, truncated final chunk may be treated as end. Preserve capture completeness as separate evidence; XXH64 is not exact image identity.
- [ps2-port-engine liftverify.py](https://github.com/danielgomesvieira2000/ps2-port-engine/blob/65c46e975a0c7f2c2eef67d283c97fe856a8040e/ps2decomp/liftverify.py), blob `d5c820e52e81f363ebe2b496ab51c582c82043ec`, lines 14–53, 56–103: distinct whole-state and ABI projections, eight planned cases and minimum five completions, deterministic bounded input search. A completion-biased set cannot prove universal semantics. [lifted.h](https://github.com/danielgomesvieira2000/ps2-port-engine/blob/65c46e975a0c7f2c2eef67d283c97fe856a8040e/runtime/include/ps2rt/lifted.h), blob `6a493cda2ac8bad0db0afcab88f04cd5f19380b6`, lines 13–14, 25–67, 74–92: interpreter-relative semantics, explicit whole context, tail-call/return and loop-budget boundaries. Not an independent hardware oracle.

## J6.1 — Original bounded trace contract

Additive `replay_contract.hpp` verifies byte-level reads against explicit initial bytes and preceding writes in caller-normalized memory spaces; reports unknown reads and conflicting initial bytes without substituting zero. Ordered external calls compare exact kind, target, arguments and result and require explicit effect completeness; extra, missing and unknown records fail. Entry/exit/trace completeness must be asserted by the caller. External memory effects must be present in the ordered trace; the checker does not independently infer missing effects or actual coverage. It does not execute guest code, map aliases, validate the reference identity or compare final registers; existing checkpoint comparison is separate. Bounds: 65536 aggregate records/known bytes, 1 MiB aggregate input-byte work. Tests include partial overwrite, cross-space alias rejection, read mismatch, missing/extra calls, unknown results/effects, conflicting initial bytes, overflow, budget and known-empty arguments/results. Integrated and sanitizer passed. Next: actual synthetic peer replay with original input, capture parser and effect-order negative controls.

### J6.1 bounded acceptance

[c011b3c](https://github.com/twist84/EmotionEngine-Reference/commit/c011b3c09eb43dc52595f3f6f17d21ab6cdb4e52) passed [Linux 48033134100](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033134100) 140/140 CTest, 816/816 historical rows, both consumers; [ASan/UBSan 48033134067](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033134067) 140/140 and consumers. New contract test passed in both. Latest integrated 48033249999 also passed. This is an original consistency-checking API; source review does not establish either peer's actual replay equivalence. Caller assertions about complete entry/exit, trace and external effects are preconditions, not independently verified by the API. No actual guest execution or final register comparison in this contract.

## J6.2 — Actual isolated capture parser controls

The exact Bozo capture.cpp, capture.h and hash.h are fetched and Git-blob checked, compiled without modification. Original PS2XCAP1 fixtures exercise full-width call index, entry/exit register values, call arguments, context mask and memory effects, raw/compressed chunks, missing or partial END marker, malformed extents, unknown kind, excess/reserved mask bits and byte-count inconsistencies. The gate validates known positive and bounded reject controls; ambiguous acceptance cases remain explicit observations, not approved validity. A decoded sample or valid chunk prefix is not a complete capture or replay; no generated guest function is executed. Fresh CI passed; scope below.

### J6.2 scoped parser acceptance

[48034672110](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48034672110) at 1f4bbb0 passed 16/16 controls (11 explicit positive/negative expectations, five observation-only malformed conditions). Artifact 16155179856 (12055 bytes), SHA-256 `0321292a662fbb1ce7ab1f6f480a210acd5fe3e5904943447af89a58a82ae247`: downloaded, CRC/digest checked, all 16 input hashes and raw stdout/report identities verified. Valid sample's 64-bit call index and raw entry state independently read from bytes; raw and zlib-compressed complete files independently walked and decompressed, chunk tag and size compared. Reported executable SHA-256 `61aca801ddf739752972291b841bf40bc119cf0a1e41bc596841a9c502bf4b3f` (binary not archived).

| Control | Exact reader observation |
| --- | --- |
| Valid sample | Parses context words, one ordered call, one entry/exit run and one call effect run |
| Short sample, out-of-range run, zero-length run, too few context-mask bits | Rejected with diagnostic (four) |
| Extra ordinary mask bit, reserved mask bit, unknown call kind, extra declared exit bytes | Parsed without diagnostic (four observation-only cases) |
| Complete raw and compressed capture | SAMP 2840 bytes, END 20 bytes |
| Missing END, partial END | Readable SAMP prefix, no END and no diagnostic |
| Uncompressed raw-size mismatch | Both chunks read without diagnostic (observation-only) |
| Compressed raw-size mismatch, incompatible context header | Diagnostic; no complete stream |

The five malformed observations are not accepted as valid captures. [capture.cpp](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/tools/replay/capture.cpp), exact blob `b07e7e2624edc4e2f27cc188047352cede069c6c`, lines 141–165, 196–277, establishes the relevant reader boundaries; [capture format specification](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/docs/specs/capture.md), blob `eb73384c9b620cd383e2294b5785a3b0d3fa1ccf`, sections 6–7 defines END and mask/count rules. Prefix recovery is intentional; no implication that the complete replay driver accepts all parsed samples. No guest code executed, no capture completeness or replay equivalence proved.
