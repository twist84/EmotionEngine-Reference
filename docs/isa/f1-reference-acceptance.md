# EE/COP0/COP1 scoped reference audit (F1)

Historical F1 acceptance baseline: its 60-pattern scalar inventory has since been expanded to 267/267 in the [accepted R1 follow-up](../validation/r1-scalar-acceptance.md). The original scope and test evidence below remain unchanged; remaining hardware and numeric questions are not closed by the encoding audit.

Scoped acceptance at c1e33b3a6f70d79ebffcc281d484920147829cf2. [Integrated CI 47700582800](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47700582800), Linux job 146243480587 passed; Windows job 146243480701 subsequently passed. Prior encoding CI 47700337262 passed both platforms. No new physical execution or local compilation claimed.

| Domain | Validated baseline and scope | Residual evidence |
| --- | --- | --- |
| Scalar encodings | 267 decoder leaves with explicit selector, operand, source support, primary and peer bit accounting; 60 independent primary pattern rows and specialized transfer fields; integrated Linux CI passed | Independent primary review of remaining leaves, context-dependent operand restrictions, actual reserved-word exception behavior |
| COP0 | Specified bounded translation and fault entry, TLB table validity, reset/NMI/ERET and explicit event/counter gating; transfer/debug/register side effects CI 47698334391/47698612036/47698755028 both platforms | Actual MMU/cache state, unmodeled writes, event generation, simultaneous clock/write timing, BED conflict and asynchronous breakpoint delivery |
| COP1 | Integer-only arithmetic and flag candidate, comparisons, explicit raw transfer/branch/memory boundaries, raw maximum and optional ACC overflow candidates; CI 47699445566/47699641720 both platforms | Silicon rounding, hidden ACC representation, RSQRT mismatch, negative-zero and flag discrepancies, timing and exception delivery |
| Integration | Existing version-1 decoder and API unchanged, package test composes COP0 Count/Compare and COP1 arithmetic/comparison/branch | No EE scheduler or mandatory production dependency |

See [scalar encoding audit](ee-encoding-audit.md), [COP0 notes](cop0.md), [COP1 notes](cop1.md), [primary audit](primary-manual-audit.md) and [discrepancies](../discrepancies.md). Historical corpus counts remain separate: no synthetic case, platform repeat or source-described sequence is new hardware evidence.

Residual probes: record raw reserved/alias encodings and actual register/fault effects independently, noncanonical sign-extension operands and branch-delay conditions; test BED=0/1 with explicit BPC fields and normalized access values, clock/Compare coincidence and counter overflow; record raw COP1 mantissa/denormal/signed-zero inputs, operation sequences, ACC history, FCR writes and raw result/flags. Keep mathematical and source-observed candidates separate, including the retained historical RSQRT disagreement. No physical evidence inferred from passing CI.
