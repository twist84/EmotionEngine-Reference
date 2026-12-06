# VU numerical reference acceptance (F2.14)

Implementation baseline a4e10b611f0548c639e2896a984ef6ccae4b68af, [CI 47687082981](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47687082981), Linux and Windows 62/62 CTest and installed/embedded consumers passed. Job logs 146200935806 and 146200936018 report identical counts. This is scoped reference acceptance, not a claim of complete physical numerical precision.

## Historical evidence

Pinned unknownbrackets/ps2autotests 97469ffbed8631277b94e28d01dabd702aa97ef3. Preserve original expected results and exact Git blob identities in verification tools. No new console runs.

| Corpus | Mathematical candidate | Source-observed candidate | Scope |
|---|---:|---:|---|
| TriAce arithmetic | 7/8 | 8/8 | Four unchanged input words separately match; VF3.x differs 42546665 vs 42546666 |
| EFU | 141/208 | 208/208 | Same 208 historical words used by separate and integrated replay; not double counted |
| FDIV timing | 1284/1284 | Not separately replayed | 27 prepared sequences, 321 vectors, register words, not measured cycles |

Conversion oracle and power-of-two FDIV fixtures cover the stated synthetic boundaries, not arbitrary mantissas or new console measurements.

## Deterministic model differences

Run `ctest --test-dir build -C Release -V -R "^reference_vu_numeric_differential$"`. Fixed xorshift32 seed 0x6e2d94a1; 4096 arbitrary raw triples and 256 edge pairs. Outer products compare three lanes. Counts are disagreements, not hardware error rates.

| Operation | Word comparisons | Unequal words | Unequal selected flags |
|---|---:|---:|---:|
| ADD | 4352 | 1891 | 0 |
| SUB | 4352 | 1813 | 0 |
| MUL | 4352 | 14 | 0 |
| MADD | 4352 | 1597 | 528 |
| MSUB | 4352 | 1713 | 534 |
| DIV | 4352 | 1240 | 0 |
| SQRT | 4352 | 1049 | 42 |
| RSQRT | 4352 | 1947 | 34 |
| OPMULA | 13056 | 37 | Not compared |
| OPMSUB | 13056 | 3846 | Not compared |
| Total | 60928 | 15147 | 1138 (selected flags only) |

Mathematical and source-observed models are deliberately separate. No tolerated error threshold, adjusted expected output or inferred physical ACC representation.

## Residual evidence and minimal hardware probes

These are proposed experiments, not new observations. Record console revision, unit, raw inputs, all raw outputs, current/sticky flags and exact instruction ordering. Compare against both candidates without choosing the expected answer beforehand.

| Question | Minimal operand or sequence | Model contrast / required evidence |
|---|---|---|
| Guard alignment | ADD 00800000, bf800000 | bf7fffff vs bf800000 |
| Asymmetric multiplication | MUL 00800000, 7fffffff; swap operands | 40ffffff vs 40fffffe in original order; record both orders |
| Quotient rounding | DIV 00800000, 00800001 | 3f7ffffe vs 3f7fffff |
| Root rounding | SQRT d65e62c7 | 4aee9a0a vs 4aee9a09; record invalid |
| RSQRT staging | RSQRT 00800000, 3f7fffff | 00800000 vs 00800001 |
| Signed zero / denormal | SQRT 80000000; RSQRT 3f800000,80000000; repeat exponent-zero fractions | Capture Q and I/D/IS/DS separately, including simultaneous flags |
| Hidden ACC precision | MADD with ACC bf800000, Fs 3f800001, Ft 3f7ffffe; then repeat via MULA and subsequent MAC | Both rounded candidates b3800000; exact fused arithmetic a8800000; measure rather than select |
| ACC overflow history | Reach identical 7fffffff ACC words by ordinary value and overflow paths; MAC with canceling product | Source model distinguishes latch; need sequence and physical outcomes, not just saturated input |
| Conversion boundaries | All fractional widths, saturation, truncation, masks and flags | Integer oracle is a mathematical check; direct VU-specific hardware corpus missing at pin |
| EFU nanocode | 67 mathematical residuals and untested arguments | Source-observed 208/208 only on pinned corpus; full internal rounding and out-of-domain outcomes unresolved |
| Flag conflicts | [F2.15 flag timing audit](vu-flag-audit.md): same/adjacent retirement and read visibility | Numerical final/product flags are not a timing oracle |

No new production dependency or emulator scope. Future hardware data can refine these residuals without reopening unrelated reference acceptance.
