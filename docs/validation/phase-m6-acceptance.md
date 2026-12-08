# Phase M6 — Scoped architectural effects acceptance

Accepted 2026-12-08 within the bounded GPR hazard comparison and independently reviewed native effect projections. Detailed source locations, exact artifact digests, test scopes, manual discrepancies and limitations: [M6 effects audit](../analysis/phase-m6-zword-effects.md).

| Stage and implementation | Integrated Linux | ASan/UBSan | Reference validation |
| --- | --- | --- | --- |
| M6.2 [8d9b5f93](https://github.com/twist84/EmotionEngine-Reference/commit/8d9b5f93f2a21b86f3635614efb70c00ef506a49) | [48127708977](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48127708977) | no native change | 48127708953 |
| M6.3 [a075e257](https://github.com/twist84/EmotionEngine-Reference/commit/a075e2579437d98de6118726d86ce9d4a00a25a8) | [48129646531](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48129646531) | 48129646828 | 48129646556 |
| M6.4 [d36b412](https://github.com/twist84/EmotionEngine-Reference/commit/d36b4123aa73846095734e1d82edf5b95afd0461) | [48130718241](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48130718241) | 48130718175 | 48130718401 |
| M6.5 [93f2d38](https://github.com/twist84/EmotionEngine-Reference/commit/93f2d38a8fc9258d17e02e717f5d86901586a79b) | [48135847668](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48135847668) | 48135847787 | 48135847644 |
| M6.6 [9db6e0b](https://github.com/twist84/EmotionEngine-Reference/commit/9db6e0b962568df8218188b7146e14ac3b475b20) | [48137200565](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48137200565) | [48137200539](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48137200539) | 48137200624 |

All listed gates passed. Integrated and instrumented native runs 161/161, both consumers; Linux historical 816/816. Six additional offline hazard comparator controls passed in Linux. Windows deferred by owner; no current Windows claim.

## Accepted scope

- Reproducible comparison of corrected native and retained actual pinned Zword streams, 20866 words. 8541 explicit matches and 156 separately projected potential writes (146 implicit links, ten conditional destinations), all 8697 common reviewed fixed-field rows agree on GPR hazard masks. Retain 22 contextual-outside rows, 144 outside/unreviewed common fixed fields, 10629 native-only and 1396 neither. Mask equality is not complete architectural effects.
- 128 selected writeback, 19 packed HI/LO and 61 lane metadata descriptions checked against typed operands/inventory; 768 state-isolation cases for existing 32-operation integer candidate.
- New primary-reviewed pure SA semantic count and QFSRV projection, 4194304 setup checks, 256 independent byte-window cases, 257 count-validity controls. No opaque raw SA encoding or timing model.
- New scalar HI/LO projection: 12 selectors, 49152 defined/refusal evaluations and 50 controls. Selected logical bank, modular accumulation, sign extension and optional destination. Undefined zero divisor and noncanonical input refused.
- New integer memory projection: 21 forms, 2688 byte-coordinate cases, alignment, merge, high-half preservation, quadword masking and GPR0. Existing alias API unchanged.
- New coprocessor memory projection: four forms, 8192 cases, FPR0/VF0 distinction, natural alignment. Existing COP0/COP1/COP2 register access and execution regressions passed; preserve explicit bank, readiness and command distinctions.

All new native helpers additive. No production repository, decoder, discovery defaults or version-1 interchange changes. Native model tests do not establish full silicon behaviour. No new hardware or Rust execution in M6. Remaining raw SA save/restore, packed bank execution, undefined division, fault/transaction ordering, complete floating-point precision, hidden ACC, unmeasured non-GPR peer effects and concurrent arbitration/timing remain explicit. Continue to [M7](../analysis/phase-m7-zword-discovery.md).
