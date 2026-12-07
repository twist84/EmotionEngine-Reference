# Phase I8 — Historical and physical evidence reconciliation

Owner direction 2026-12-07: no physical PS2 or new measurements required for Phase I acceptance. Use existing recorded results, specifications and source/peer/model evidence; missing measurements remain nonblocking residuals, never inferred hardware matches.

## I8.1 — Historical integer results

At the existing unknownbrackets/ps2autotests pin 97469ffbed8631277b94e28d01dabd702aa97ef3, README blob ac4d528cc60d5807e2e843fc5a53171e33496fe1 describes console-run tests and saved expected output. This supports historical/reported classification, not an authenticated new hardware run. Exact transcript/source identities are in the original corpus index and new test_historical_integer.py. Inspected scalar alu.cpp ad54c3ceabc9ccc8e684d8ca162c78fae9ce3811 and shared.h 0135e6df3c1136ce57599d95fd9ef1b597dd2d1b, packed arithmetic.cpp 7e3d8d03759b4df59b1cace24546521e7f6ec4d4, logic.cpp 83e92ad2c4e65b8701b8b9a1963bf573ef995906 and shared.h 74974ee6eb9457c3f9b3f308d909936ba8d50901. Scalar immediate initialization uses LUI/ORI without initializing upper64, named constants load full128, packed immediate helper explicitly duplicates low64. Scalar zero-register output is ORI readback into prior destination, only low64 comparable; packed zero-register readback is full128. Display order is high word to low word. Distinguish projected result, not exact compiler-chosen instruction encoding or unrelated architectural state.

Independent offline BigInt comparison of the connector-returned pinned transcript/header text: 10 scalar selectors each 7 low64, 12 full128 and 1 zero-readback; 18 packed arithmetic and 4 packed logic selectors each 27 full128 + 1 zero-readback. 70+120+594+32=816 rows, zero disagreements. Exact Git blob verification and native replay not yet executed for this new scope. Script reads only exact git show bytes, authenticates nine blob identities, parses selected rows and exact per-selector cardinalities, reconstructs input values, independently projects expected result and executes native integer probe, then uses native multi-oracle grouping with separate historical lineage and explicitly missing fresh physical stream. Linux and Windows standard gates add exact native replay and artifact report. No upstream executable run, no third-party transcript or source vendored. Prior F4 1272/1273 and 320 MMI tuples, R5 reported multiplier and prior EFU/FDIV/FMAC/CLIP remain separate; no aggregation into hardware accuracy.

The QEMU ADDU witnesses involve actual zero-source register encoding and specific non-sign-extended low64 input. The historical ALU test's source-level named operands and printed data are not a proven identical encoded instruction/state; do not claim direct witness reproduction from this transcript. The broader recorded ADDU scope corroborates word sign-extension, while exact I6-D2 physical resolution remains unavailable.

## Platform gate

Owner reinstated Windows. Matrix 47937471502 at 810a55a passed Linux and Windows 134/134 CTest, historical and interchange checks, installed and embedded consumers. I7 final Linux gate passed, no new physical or retail requirement.


## I8.2 — Reconcile the existing evidence, not the models

The controlling primary material is the previously rendered EE-ISA v6.0 April 2002 (ADDU p.27, R1.1 pp.24–29) and EE-VU v6.0 April 2002 (pp.27–29, 77–84 and the prior flag review pp.39–41). See [primary audit](../isa/primary-manual-audit.md), [numerical audit](../isa/vu-numerical-audit.md) and [flag audit](../isa/vu-flag-audit.md). This batch reconciles the existing audits, not a new rendering or transcription of those manuals.

| Evidence or discrepancy | Matched scope | Disposition |
| --- | --- | --- |
| Original F4 offline historical corpus | 78 indexed expected transcripts; 1272/1273 selected values across ten distinct transcript IDs | Preserve exact RSQRT difference; identities are not authentication of every console setup |
| Historical signed MAC and broader MMI corpus | 320/320 separate recorded tuples, including 64 signed MAC | Historical corroboration; no inference about untested hidden state or signed host arithmetic |
| Historical EFU | Same 208 raw words, mathematical 141/208, source-observed 208/208 | Preserve both projections, no double count, no inference of exact physical nanocode |
| Historical FDIV | 1284/1284 lane words, 27 reconstructed sequences | Register observations, not physical cycle measurements |
| Historical TriAce FMAC | Mathematical 7/8; source-observed 8/8 arithmetic words | Preserve 42546665 versus recorded 42546666; no general precision inference |
| Historical CLIP and FCGET | 28/28, included in original offline corpus | I6.8 peer CLIP results are a separate corpus; do not count as new console evidence |
| R5 independent reported multiplier | Two fully specified raw operand/result pairs; mathematical 1/2, source-observed 2/2 | Report/screenshot corroboration only, no new console reproduction; five remaining operand pairs unavailable |
| R5 PS2Float | 77 peer-source expected rows, mathematical 66/77, source-observed 76/77 | Not an independent historical hardware transcript |
| I6-D1 FTOI | 96 differing VF words; reference 7fffffff, Play! 80000000; all four fixed-point widths | Prior EE-VU audit supports truncation/saturation candidate. No directly matching VU-specific console transcript established. Do not substitute COP1 conversion observations or integer mathematical tests for VU hardware results |
| I6-D1 MUL | 16 VF differences across 12 programs, 7fffffff versus 7f7fffff; 24 raw excluded MAC/STATUS overflow differences | Primary range/flag observations and historical FMAC/EFU/FDIV subsets do not reproduce these exact overflowing inputs and guest flag coordinates. Preserve raw difference and narrower 8640/8640 supported projection, no choice of physical overflow/flag rule |
| I6-D2 ADDU | 00021821, two actual zero-register-source cases: R2 0000000080000000 -> ffffffff80000000 (reference) vs 0000000080000000 (QEMU), R2 8000000000000000 -> 0 (reference) vs 8000000000000000 (QEMU) | Prior primary word sign-extension audit, source-inspected QEMU shortcut, actual other peer agreement and broader historical ALU support reference within tested scope. Exact historical zero-source encoding/state not established. Retain discrepancy, no physical inference |
| QEMU packed selectors | 22 SIGILL/no-result observations | Capability unknown, not numeric mismatch; no inferred silicon illegal instruction |
| I8.1 historical integer | 816 projected rows in three distinct pinned transcripts; exact widths/readback distinguished | Offline comparison passed, native replay and grouping workflow 47939048347 pending |

Additional residual boundaries:

- COP0 BED prose/diagram polarity, mixed scratchpad TLB probe, cache/exception delivery and timing remain separate specified/disputed or synthetic questions. No new physical result.
- VU hidden ACC, FMAC+FSSET current flags, coincident FDIV retirement and FSSET, M/D/T event and PATH1 timing remain explicit model/context boundaries. No general rounding or forwarding correction from majority agreement.
- VIF V3 W, TTE packing, FIFO and GIF path arbitration, GS wrap/scanout, IPU/SIF timing and unresolved rendered GS primary material remain open. H6-D1 and H7-D1 are source-inspected comparator preconditions, not observed hardware failures; retain withdrawn EE-019 BC2FL/BC2TL claim.
- I2 residual toolchain distinguishing useful-delay loops and SN executable identity do not become hardware evidence through successful compilation. No licence inference, upstream submissions or production changes.

No new physical measurement, peer rerun or numerical model change is required to close this evidence review. Once the I8.1 software replay gates pass, record scoped I8 acceptance and proceed to I9 with these residuals explicitly nonblocking by owner direction.


## I8 final validation

Both jobs in 47939048347 passed 134/134 CTest, all existing checks and both consumers. Both historical integer artifacts independently downloaded and verified; each four-partition grouping has identical coordinates, protocol and native group hashes, 816/816 observations agree. Exact digests and scope recorded in [I8 acceptance](../validation/phase-i8-acceptance.md). I8 accepted; new physical measurements nonblocking. I9 next.
