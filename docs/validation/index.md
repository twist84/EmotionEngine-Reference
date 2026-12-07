# Validation ledger

## Current acceptance index (2026-12-07)

| Milestone | Controlling evidence |
| --- | --- |
| Original Phase F — 16/16 | [Acceptance report](phase-f-acceptance.md) |
| Discovery stages 0–7 | [Acceptance report](discovery-acceptance.md) |
| R3 — 6/6 | [Formats acceptance](r3-formats-acceptance.md) |
| R1 — 6/6 | [Scalar acceptance](r1-scalar-acceptance.md) |
| R4 — 6/6 | [Hardware acceptance](r4-hardware-acceptance.md) |
| R2 — 4/4 | [VU/COP2 acceptance](r2-vu-acceptance.md) |
| R5 — 3/3 | [Historical numerical acceptance](r5-numerical-audit.md) |
| Phase G1–G7 — scoped validated | [Domain evidence index](../analysis/phase-g-source-audit.md); corrected [Linux CI 47851132254](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47851132254) 102/102, interchange and both consumer modes |
| Phase G — 8/8 scoped acceptance | [Acceptance report](phase-g-acceptance.md); final [Linux CI 47853876465](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47853876465) 102/102 plus extended consumers; exact-source parity, Windows deferred |

The following ledger retains chronological reported observations, including historical hardware transcripts, synthetic tests, independent local runs and cross-platform CI. Earlier pending states describe their original observation time; the current acceptance reports and live CI supersede them.

## Original historical results

Historical reported results from related projects, not newly run by this repository.

| Evidence | Result | Limitation |
| --- | --- | --- |
| PR #156 final pre-merge | 54/55 exact original transcripts, 174/174 CTest | Seven EFU word differences; termination separate |
| PR #170 head e2870d8 | 55/55 exact original transcripts, 174/174 CTest | Candidate revision only |
| PR #170 direct EFU | 208/208 words, 13 operations × 16 vectors | Model latency not measured hardware time |
| Early COP2 model tests | 256 and 384 pairs compared | Test-side model, not live PCSX2/hardware |
| Timing benchmark | 27 straight-line bodies; planned 297 counter samples | No new physical-console results |

[Original suite report](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/PS2AUTOTESTS.md), [EFU research](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/VU_EFU_ACCURACY.md), [COP2 history](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/COP2_RESEARCH.md), [timing procedure](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/R5900_HARDWARE_TIMING.md), [PR #170 transcript CI](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/actions/runs/45676297801), [CTest](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/actions/runs/45676297753), [upstream corpus](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3).

Keep original expected words and actual outputs separate; do not rewrite reference transcripts to match an implementation. Exact output, clean guest exit and calibrated timing are independent. Preserve revision and scope; no game binaries or BIOS included.

## Consolidation arithmetic cross-check

2026-12-06: a separate BigInt arithmetic evaluation of the pinned [recorded MMI vector tuples](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/tests/smoke/mmi_hardware_vectors.py) matched 320/320 tuples (32 each for PMADDW, PMSUBW, PMADDUW, PMULTW, PMULTUW, PMADDH, PMSUBH, PMULTH, PHMADH, PHMSBH). Each comparison included rd and LO0/HI0/LO1/HI1. Evidence class: differential against existing hardware-recorded expected values; not new console execution. No raw vector files copied. Arithmetic model was independently expressed from the source-inspected bank descriptions; shared specification assumptions remain possible.

## Pinned ps2autotests corpus inventory

The complete non-truncated Git tree for [97469ffb](https://github.com/unknownbrackets/ps2autotests/tree/97469ffbed8631277b94e28d01dabd702aa97ef3) was inspected on 2026-12-06. [Machine-readable index](../../data/validation/ps2autotests-index.json) covers all 78 .expected files, with corresponding source and executable Git blob SHA-1 identities. The upstream README describes running test programs on PS2 via ps2link and capturing stdout; individual hardware revisions and run setup are not established by tree inspection. No transcript, source or executable content is vendored. All cases are indexed, not newly executed; the historical 55-case replay scope is not the whole corpus.

| Group | Entries |
| --- | ---: |
| cpu/ee | 6 |
| cpu/ee_cop0 | 1 |
| cpu/ee_fpu | 9 |
| cpu/ee_simd | 6 |
| cpu/iop | 7 |
| cpu/vu0_macro | 2 |
| dma/dmac | 2 |
| dma/spr | 3 |
| dma/vif | 6 |
| gs | 2 |
| kernel/ee/interrupt | 2 |
| kernel/ee/thread | 8 |
| kernel/iop/eventflag | 2 |
| kernel/iop/interrupt | 2 |
| kernel/iop/libc | 2 |
| kernel/iop/messagebox | 3 |
| kernel/iop/thread | 5 |
| kernel/iop/vpool | 2 |
| memory/ee | 1 |
| vu/games | 1 |
| vu/lower | 5 |
| vu/upper | 1 |

### COP1 historical differential spot check

Independently evaluated all 21 explicit hexadecimal CVT.W.S input/result pairs in [convert.expected](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/convert.expected) with a separate BigInt sign/exponent/significand model (21/21 match). Symbolic input labels were excluded; CVT.S.W was not evaluated. This is a differential comparison with historical expected outputs, not execution of the C++ library or new console validation. No original output text stored. The pinned [fcr.expected](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/fcr.expected) also records index aliasing and the revision value 0x30 for the observed setup; these are not specification legality or universal revision claims.

### COP1 comparison cross-check

All 92 explicit hexadecimal input pairs in pinned [compare.expected](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_fpu/compare.expected) matched an independent exact scaled BigInt value comparison (23 each for EQ/F/LE/LT). Exponent-zero inputs map to zero; normal values, including exponent 255, are signed integer significands scaled to a shared exponent. Symbolic inputs excluded. This is an independent evaluation of historical output, not execution of the C++ implementation or new console measurements.

## Selected test-to-claim coverage map

The following source bodies were inspected at the same pinned revision on 2026-12-06. Source scope and expected-file identity are distinct from a successful replay. No corpus execution is implied. These are bounded coverage mappings, not assertions that every instruction or device behaviour in the group is tested.

| Test source | Observed scope | Limit / next evidence |
| --- | --- | --- |
| [VIF UNPACK](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/dma/vif/unpack.cpp#L9-L129) | Both VIF units; one-vector S/V2/V3/V4 sign/zero extension cases; COL fill and missing-data status | EE-011: the single-vector V3 source is padded with zeros. Vary nonzero trailing components, source offset, CL/WL and packet boundaries before generalizing W. |
| [VIF STMOD](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/dma/vif/stmod.cpp#L10-L83) | Both units; normal, offset, difference and mode 3 with and without a diagonal mask; memory and ROW readback | Compare exact per-lane outputs with independent mask/mode projection; not a complete UNPACK context test. |
| [VU FDIV delay](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/fdivdelay.cpp#L21-L309) | VU0 DIV/SQRT/RSQRT, WAITQ, delayed reads, multiple operations, stalls and a stalled branch | Does not establish VU1 timing or general pipeline arbitration; compare original sequences and raw VF outcomes. |
| [VU branch](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/vu/lower/branch.cpp#L9-L44) | VU0 JALR with distinct and aliased target/link VI registers | Not proof of VU1 wrap, all branch/E-delay restrictions or full VI hazard timing. |
| [COP0 performance](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/cpu/ee_cop0/performance.cpp#L85-L184) | PCR/PCCR access aliases and processor-cycle event gating with selected mode masks | Not calibrated instruction timing or all event selectors; preserve register-alias observations separately from specified operands. |
| [DMAC handler ordering](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/kernel/ee/interrupt/dmac_order.cpp#L89-L174) | Kernel handler insertion, removal, cancellation and return-value cases | Kernel dispatch order does not prove device IRQ arbitration or EE exception recognition. |
| [INTC handler ordering](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/kernel/ee/interrupt/intc_order.cpp#L93-L190) | Kernel handler ordering and parameterized-handler return values | Same distinction; not a direct interrupt controller latch/line timing probe. |

The pinned [UNPACK transcript](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/dma/vif/unpack.expected#L13-L44) has ten V3 lines (five per unit); all report W=0 for the listed packet construction. This corroborates only that padded one-vector configuration, not the general zero-W policy in EE-011. No upstream output is stored. The seven detailed examples are supplemented by the complete disposition map below.

### VIF STMOD historical differential

The pinned [STMOD source](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/dma/vif/stmod.cpp) initializes ROW to 4096, selects CL=WL=4, sends four V4-32 vectors containing sequential words 0–15, and tests each mode with and without the diagonal ROW mask. On 2026-12-06 an independent per-component history model matched all 336 recorded hexadecimal values (256 destination words, 64 final ROW words and 16 MODE readbacks) in the [historical expected output](https://github.com/unknownbrackets/ps2autotests/blob/97469ffbed8631277b94e28d01dabd702aa97ef3/tests/dma/vif/stmod.expected). Both units and all 16 configurations matched. MODE readback is compared to the selected input mode, not simulated register access. Added a native regression that compares the existing lane projection against independently calculated prior-row and destination values for the eight distinct mode/mask configurations (160 words); no copied transcript. This corroborates only data/ROW mask selections without fill, protection, COL, packed expansion or source alignment changes. No new hardware execution.

## Phase F test disposition and reproducible evidence

[Machine-readable coverage map](../../data/validation/ps2autotests-coverage.json) pairs every one of the 78 test identities with its pinned source blob, scope, disposition and limit. 47 EE architectural/device/VU, memory and interrupt scopes were reviewed from source definitions/test invocations, including the seven detailed examples above. Of those, three have independently evaluated historical subsets and 44 are source-scope-only. 23 IOP and eight EE thread-service tests are explicitly deferred by domain, not falsely marked inspected or executed. The structural validator checks every identity and disposition. An offline checker now retains the independent integer models for 21 explicit CVT.W.S, 92 COP1 comparison and 336 STMOD values; exact Git blob identities are mandatory. The checker has original synthetic self-tests in the standard validator. Historical results previously evaluated through the connector are separate from execution of the retained checker on a local checkout; no new console run is claimed.

```sh
python tools/verify_historical.py --self-test
python tools/verify_historical.py /path/to/ps2autotests
```

Use the pinned revision above. The following essential follow-up probes address gaps not settled by the existing corpus:

| Priority | Probe | Required observation |
| --- | --- | --- |
| P0 | EE-011 V3 UNPACK | Distinct nonzero trailing lanes, widths 32/16/8, source offsets, terminal/fill cycles, split DMA; record full VU memory and ROW/COL |
| P0 | COP0 mixed TLB and exceptions | Non-overlapping ordinary/SPR pairs, ASID/global, invalid/clean, EXL/ERL, masked IRQs; log fault state and return PC; do not intentionally rely on undefined multiple-match behavior |
| P0 | COP1 arithmetic | Raw result and FCR31 for normal/subnormal/overflow boundaries, cancellation, fused/ACC rounding and all sign combinations |
| P1 | VU dependencies | VF lane vs macro register conflicts, Q/P consumers, WAITQ/WAITP, E-delay and VI producers; record unit, program identity and exact outputs plus counter context |
| P1 | GS transfers | Odd/zero widths only where allowed, page boundaries, high-byte/nibble preservation, depth bases, overlap directions; read back destination and untouched bits |
| P1 | VIF/DMAC/GIF | Pending masked IRQs, tag IRQ, interrupt stall/resume with split payload, PATH3/worker publication boundaries; compare event sequence and state, not only final memory |
| P2 | IPU/SIF and ERX | IPU FIFO/completion and SIF mailbox sequences; separate lawful user-supplied module metadata for ERX records/relocation groups and loader observations |

These are planned evidence requirements; do not run unsafe undefined configurations or require retail binaries for ordinary structural checks. A future full hardware replay should retain unit/revision, setup, raw input identity, output and clean termination separately.

### COP1 arithmetic differential expansion

The offline checker now evaluates 379 additional explicit raw result words from arithmetic, muldiv, sqrt and convert at the existing pin, with 378 matches and one explicitly retained RSQRT mismatch. Combined with the existing 449 checks this is 827/828 matched; do not count MMI tuples here or treat symbolic inputs, accumulator preservation and flag readback as checked by this numerical result subset. The checker rejects identity changes and unexpected mismatches; the candidate's known RSQRT mismatch is checked by exact words, not an error tolerance. Historical comparisons were evaluated via independent integer arithmetic through the connector, not a new hardware replay. The retained Python checker has synthetic self-tests in CI.

### VU integer and CLIP historical cross-check

Independent evaluation of the pinned micro integer transcript (144 arithmetic rows and seven VI0 cases) and macro integer transcript (101 arithmetic rows and five VI0 cases) matched all 257 outcomes. For micro numeric register inputs only, the upstream TestRunner::WrSetIntegerRegister helper in tests/vu/test_runner.cpp constructs high-bit values other than 0x8000 with ISUBIU from the low 15 bits. For example label 65535 therefore loads 0x8001, not 0xffff. Symbolic memory loads and immediate fields must not undergo that transformation; the macro transcript also must not. The apparent discrepancy is fixture construction, not evidence of anomalous VI arithmetic. The CLIP source/transcript's fourteen basic and fourteen delayed-history reads also matched an independent four-pair visibility projection (28/28). This does not prove all flag pipeline hazards or arbitrary programs.

The pinned VU1 random transcript matches all 160 explicit output words for RINIT, cumulative RXOR and four RNEXT steps per seed. The stated polynomial supports the chosen tap pair; the short sample alone does not uniquely identify it. The retained offline checker now additionally covers 257 VI, 160 random and 28 CLIP outcomes (445 more). Total: 1272/1273 historical values match, retaining EE-029 exactly. The independent evaluations above are not new console runs. The Python checker enforces pinned transcript hashes and counts.

### VU outer product and Q publication fixtures

Directed native tests cover cyclic operand mapping, fixed xyz masks, VF0 suppression, flags, DIV/SQRT/RSQRT simple exact values, signed zero divisors, Q reads before/after publication, WAITQ and back-to-back FDIV with intervening flags. CI pending at submission. No new historical arithmetic matches or physical hardware evidence claimed. The pinned R5900 EFU research reports 208/208 recorded words using asymmetric multiply, guard-bit addition and manual nanocode ordering; this is evidence for that model only, not validation of the reference candidate. See [research](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/VU_EFU_ACCURACY.md).

EFU batch: all thirteen operations and documented nominal latencies covered by native directed fixtures, including VU0 rejection, component bounds, exact simple arithmetic, concurrent Q/P elapsed time, early EFU issue, WAITP release and delayed P publication. The pinned production probe and parser (tools/probe_vu_efu.py, src/tools/ee_vu1_efu_probe.cpp at 5493a60a04d8483de0f90c64d47806e4b40bc755) were inspected; the existing 208 cases are not new reference matches. Exact reference differential execution remains open; CI pending.

### Independent EFU candidate comparison (2026-12-06)

A separate BigInt implementation of the current staged integer model was evaluated against the pinned 16 source vectors and 208 raw expected words (source blob 76e0d9c56a8e08c95f8d837fbe8c98386329e820; transcript 51bc7235260d18aa6963991f8ff9f154ac4a3a2b; revision 97469ffbed8631277b94e28d01dabd702aa97ef3). Results below are independent evaluation, not native probe execution or new console tests. All out-of-domain cases remain in the denominator; no tolerance or waivers applied.

| Operation | Exact words |
| --- | ---: |
| EATAN | 8/16 |
| EATANxy | 1/16 |
| EATANxz | 0/16 |
| EEXP | 9/16 |
| ELENG | 15/16 |
| ERCPR | 12/16 |
| ERLENG | 14/16 |
| ERSADD | 13/16 |
| ERSQRT | 14/16 |
| ESADD | 16/16 |
| ESIN | 8/16 |
| ESQRT | 15/16 |
| ESUM | 16/16 |
| Total | 141/208 |

Retained native probe and offline exact comparator: build target `ee_vu_efu_probe`, then `python tools/verify_efu_candidate.py --probe build/ee_vu_efu_probe --reference-root /path/to/pinned/ps2autotests --report-only` (use the actual config-specific executable path on Windows). Default exits nonzero on any numerical difference; report-only preserves and prints all mismatches, but still fails on malformed input or nominal latency differences. CI synthetic interchange only, no upstream fixture redistribution. Keep these 208 comparisons distinct from the existing 1273-value offline checker. Next investigate asymmetric FMAC, guard bits, signed-zero and intermediate saturation; do not fit individual outputs.

### Source-observed EFU model (2026-12-06)

A separate integer transcription of the pinned R5900-LLVM-IR model (5493a60a04d8483de0f90c64d47806e4b40bc755, src/runtime/ee_vu_fmac_fp.h, ee_vu_scalar_fp.h, ee_vu1.cpp) matched 208/208 historical words in a connector-side JavaScript/BigInt evaluation. This uses one alignment guard bit, asymmetric radix-four low-product compressor correction, signed-digit root/quotient recurrence and the generic EEXP grouping observed in the pinned implementation. No input-specific overrides. The original independent mathematical baseline remains selectable and its 141/208 result is retained. New C++ interface `evaluate_vu_efu_observed_candidate` is a source-derived candidate, not independent hardware confirmation. `verify_efu_candidate.py --observed` selects it; new CI checks actual native results on both platforms against the pinned source/transcript blob identities (no corpus checked into this repository). CI pending. Model timing is nominal only. Directed synthetic checks include asymmetric multiplication order and EATAN cancellation, signed zero and simple quotient/root.

Bounded VU local execution fixtures cover all lane masks, signed offsets, pre/post update, upper-register conflict and VF0/VI0 handling, ILW single-lane legality, integer zero extension, full local-memory size and malformed access rejection. All 65536 VI input words tested against four signed branch conditions; two historical JALR shapes represented using synthetic operands and expected links from the pinned `tests/vu/lower/branch.cpp` and `branch.expected`. Tests do not execute the original ELF or delay pairs. CI pending. Remaining: integrated register scoreboard, flag timing, nonlocal apertures, wrap and physical hardware.

Native Linux CI [47676205851](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47676205851) at d90d4aab confirms 141/208 mathematical and 208/208 source-observed raw words, zero nominal latency mismatches in both comparisons and 55/55 CTest. Windows build failed C4702 under /WX in model selection and is being repaired with discarded constexpr branches; Windows native results remain pending.

Common pair clock fixtures cover same-pair reads, disjoint VF reads, suppressed lower write readiness, VI memory RAW, Q resource delay overlapping register hazards, issue cycle consumption, zero-register exclusion and invalid masks. Native CI pending. The clock models readiness only, not physical hardware or all instruction effects.

Combined pair-clock CI 47676668714: Linux passed; Windows 56/56 CTest passed, corpus comparison stopped before arithmetic at a working-tree byte hash mismatch. Comparator now authenticates HEAD and reads the Git object instead of checkout bytes; pinned blob checks remain mandatory. No Windows arithmetic result claimed before rerun.

Decoded dependency and control cursor fixtures use actual encoded ADDx/MOVE, literal I, ILW and EATANxy words; test VU0 EFU rejection, E-delay memory rejection and branch/E cursor transitions. Native CI pending. Ordinary dependency metadata remains a source projection; all special effects and unreviewed field legality are separate.

Timed value publication adds a four-slot ordered writeback queue and one-cycle IALU forwarding in the microinstruction-visible register view. Two-pass issue establishes shared hazard delay and Q/P visibility before invoking a pure T-stage evaluation callback; mismatch or unsupported result leaves state unchanged. Synthetic tests cover disjoint upper/lower collision, delayed VF/VI visibility, post-stall FDIV operand evaluation, rejected evaluation atomicity and IALU forwarding. No CFC2 physical writeback, ACC/flag pipeline, automatic memory mutation or full decoded execution is claimed. CI pending.

CI 47677002854 passed both platforms, including exact historical corpus checks (208/208 source-observed candidate). Decoded effects and timed-value batches passed Linux CI; the decoded cursor fixture's Windows unsigned optional comparison warning is corrected. An unresolved VI memory-load/younger IALU WAW is now explicitly rejected, with no state change, pending full forwarding/physical-write semantics. Combined CI pending.

Executable micro-pair integration tests use raw encoded IADDI/JALR aliased link with a real delay NOP, LQ then stalled ABS, delayed VF publication, literal I followed by MAXi and E-delay termination/rejection. Other handled lower operations reuse previously tested candidates and metadata but do not yet have full encoded integration coverage. Pending CI. Upper flag/ACC operations, special flag/R state, external memory and VIF/GIF, debug and M control remain unimplemented in this composition.

Integrated decoded effects, cursor and delayed-register timing baseline 6b0c5c3 passed both platforms in CI 47677524254; prior warning and unresolved VI WAW rejection fixtures included. Raw-word execution follow-up 7a2054bd CI 47677748171 running at handover. Initial raw-word build error was a lambda default argument referencing local NOP constant, repaired; no latest test pass claimed.

Integrated upper arithmetic/ACC, conversions, CLIP, MAC/STATUS queue and twelve lower flag operations added. Raw fixtures exercise consecutive MULA/MADD forwarding, early/late flag tests, sticky clear, consecutive CLIP and simultaneous FCSET priority. Prior math candidate precision is unchanged; no new hardware proof. CI pending.

Raw encoded RNG fixtures cover RINIT/RNEXT (discarded destination still advances), RGET publication, RXOR and malformed fixed fields. VIF fixtures cover absent snapshot rejection, VU0/VU1 ITOP truncation and VU1 TOP input. New manual fixed-field constraints preserve selector recognition. CI pending.

### Historical FDIV sequence execution (2026-12-06)

Pinned ps2autotests revision 97469ffbed8631277b94e28d01dabd702aa97ef3, tests/vu/lower/fdivdelay.cpp blob ff9350c5945df0dc757325b3169f996010156d5a and fdivdelay.expected blob b13a79d524dfc1def9c2137048d8212e12a3bd8c. Native `ee_vu_fdiv_probe` reconstructs the 27 operation sequences (DIV/SQRT/RSQRT, nine patterns each), initializing exact preprepared VF16/VF17 and Q values rather than executing setup literal pairs. Tests include actual raw-word WAITQ, repeated resource issue, ordinary VF stalls, not-taken branch and its CLIP delay pair. `verify_fdiv_sequences.py` authenticates both pinned blobs and compares 321 vector outputs (1284 lane words) with exact equality. CI pending; no new hardware, timing-counter, setup literal or flag comparison claim. Results are not yet included in the separate 1272/1273 corpus total.

Integrated EFU probe mode executes actual encoded VU1 EFU with prepared source VF, early MFP, WAITP, late MFP and VF drain. The early vector must retain old P and late vector must match published P; elapsed issue/stall counts must equal nominal latency. The same pinned 208 historical words are compared, not an additional independent corpus. Domain classification remains from the source-derived candidate. Both platforms enforce exact output and nominal timing in CI; pending.

CI checkpoints: FMAC/ACC/flags 543e0dc CI 47678461793 and RNG/VIF/fixed fields 943ab88 CI 47678631009 passed both platforms. FDIV probe 3e64c02 Linux CI 47678844272 passed 58/58 CTest and **1284/1284** exact historical lane words across 321 vectors/27 reconstructed sequences, including both earlier EFU comparisons; Windows still running. Structural 47678844284 passed. Integrated EFU 12877868 CI 47678967930 running both platforms; structural 47678967933 passed. Keep these corpus counts separate until overlap accounting and acceptance review.

Final cross-platform CI checkpoint: 47678844272 and 47678967930 passed Linux and Windows, with 58/58 native CTest, 1284/1284 FDIV lane words (321 vectors, 27 sequences), 141/208 mathematical EFU baseline and 208/208 source-derived EFU words both standalone and encoded through P/WAITP/MFP, zero nominal-latency differences. Structural 47678844284 and 47678967933 passed. Integrated and standalone EFU are the same corpus, not additive. F2 roadmap now tracks 9/17 bounded substeps; original Phase F denominator unchanged.

F2.10 address projection tests enumerate all 65536 raw VI values for both observed wrap policies, exercise VU1 predecrement wrap, canonical aperture VF/VI masks, stopped-state requirements, supplied control words and reserved/padding rejection. CI pending. Source-observed wrap is not hardware validation.

F2.10 raw-word store queue fixtures: masked SQ/ISW to same qword, subsequent LQ ordered view, external latency, rejected pair atomicity, resource-stall drain, explicit wrap and canonical rejection. Queue stores masks and data, not stale full destination words. CI pending; hardware LSU forwarding and external visibility edge remain candidate semantics.

Aperture transfer integration fixtures exercise LQI masked VF load and base update, ISWR low VI write, control snapshot LQ, padding/control store rejection and busy VU1 rejection without decrement/increment. No implicit aperture context or timing assumed. CI pending.

Additional F2.10 residual/malformed fixtures preserve source-observed VU0/VU1 VI0 predecrement address distinction, enumerate all 64 canonical aperture regions, and verify invalid pending address/unit/zero-cycle rejection or no-op and long-cycle store drain. CI pending. No hardware disposition inferred for differing VI0 address behavior.

F2.11 raw XGKICK fixtures cover VU0/missing context/busy rejection, wrapped EOP packet, exact payload identity and snapshot preservation, deferred permission, cancellation and duplicate identity rejection, early kick while prior store pending, drained-store payload, no EOP and oversized capture. Native CI pending.

F2.11 corrected primary p.52 successor hold: second XGKICK/ABS pair issues with no extra busy stall; following NOP rejected without advancing cursor while predecessor remains published. Explicit elapsed cycles retire ABS, matching predecessor consumption and successor grant release held pair. External-predecessor cancellation and replay protection tested. CI pending; initial busy-rejection statement superseded.

F2.10 combined CI 47680467109 passed Linux but Windows /WX C4456 shadowed a local fixture variable; repair 405d1ec CI 47680808354 passed Linux and Windows. F2.10 scoped acceptance complete; 10/17 F2 milestones. F2.11 initial build omitted shared devices namespace qualification; fixed in 93792391 after primary successor-hold follow-up. CI 47681097437 pending. No new hardware measurements.

F2.12 first batch: physical VI and rounded ACC publication distinct from forwarded micro values, ordered S-stage queue, initial snapshot compatibility and remaining physical delay. Tests inspect two consecutive writes before/between/after retirement without clobbering younger forwarded values. Existing unresolved VI load/IALU WAW rejection retained. CI pending.

F2.11 combined CI 47681097437 passed both platforms; bounded acceptance complete, 11/17. Live streaming/global arbitration remain F3 and E/FLUSH hazard F2.16.

F2.12 raw transfer fixtures cover physical old/new VI, interlock wait/release, cross-bank macro waits independent of I, full VF round trip, VI/VF/GPR zero, CCR masks and sign extension, supplied control snapshots, command projections, busy CMSAR1, flag timing and malformed words/wrong unit. CI pending.

F2.12 timing/priority fixtures cover nominal one/two-cycle documented successor stalls, nonhazard examples and unknown contexts, then explicit coincident S-stage COP2 VF/VI writes over retiring upper/IALU results. Physical VI/ACC batch 20bc0829 CI 47681448466 passed both platforms; raw transfer CI 47681739627 pending. Latest combined CI pending.

F2.12 combined CI 47681858187 passed Linux/Windows; bounded acceptance closed. F2.13 initial 16 upper fixed-field rows plus exhaustive inventory coverage projection for 284 leaves; tests pending. Primary rows include scalar ft=0 and CLIP.xyz; no hardware exception behavior claim.

F2.13 follow-up: all eight conversion leaves independently reviewed pp.77–84; 24/95 upper, 24/69 lower and 2/120 macro independently checked fixed patterns. Separate four transfer instructions verified pp.234–235,237–238 with 8192 register/I combinations and 81920 fixed-low-bit mutations. CI pending.

F2.13 conversion/transfer batch e71b251 CI 47682679904 passed both platforms. Remaining 71 upper leaves checked from rendered pp.85–125 and added, bringing fixed-field coverage to 95/95 upper, 24/69 lower, 2/120 macro plus 4/4 separate transfers (125/288). All 32 upper control patterns per leaf tested as fixed-field matches only; extra fixed-bit mutations preserve selector recognition while rejecting the documented pattern. CI pending.

F2.13 lower branch/EFU batch adds 16 fixed rows (B/BAL/DIV and all 13 EFU), corrects synthetic integrated EFU and dependency words to canonical vector masks; historical expected words unchanged. Explicit noncanonical pair rejection regression. Fixed-field coverage 95/95 upper, 40/69 lower, 2/120 macro, 4/4 transfer (141/288), CI pending.

F2.13 upper audit f2d1264 CI 47683092647 and canonical EFU batch 581b65f CI 47683205251 passed both platforms. Remaining lower 29 patterns reviewed, full 69/69 lower fixed-field coverage; directed operand subset tests and 65536 split Imm15 checks. Combined latest CI pending. Overall 170/288 fixed patterns (95 upper,69 lower,2 macro,4 transfers).

F2.13 macro first batch: 16 rows from pp.240–249, exhaustive contiguous VCALLMS Imm15 (32768 words). Macro 18/120, overall 186/288; lower completion CI 47683671732 running at inspection; latest CI pending.

F2.13 lower completion 981b89c CI 47683671732 and first macro batch a425a78 CI 47683772976 passed both platforms. All 102 remaining macro fixed patterns now added (288/288 overall); primary extracted diagrams and selected rendered pages, source-selector consistency checks, extra fixed-bit mutation fixtures. Combined latest CI pending. Operand/context review still open.

F2.13 macro completion b1af792 CI 47684400596 passed Linux/Windows. Operand/context batch adds five-bit VI range observation, macro unit and upper unit queries, independent audit result and named control field projection. All ordinary encoded VI operand fields exercise all 32 register values, 128 control/reserved combinations. No hardware legality claim. CI pending.

F2.13 per-family coverage matrix added at docs/isa/vu-encoding-audit.md. All 284 selector bit layouts account for every bit including separate ordinary VI fifth bits; implicit VI1 excluded. Exhaustive VF index, variable mask and scalar component field fixtures plus prior range, immediate, fixed and context tests. CI pending.

F2.13 final CI 47685108626 passed Linux/Windows; 13/17 F2 milestones. F2.14 first exact numerical replay uses pinned historical triace corpus (12 words incl. four unchanged inputs; eight arithmetic outputs) and raw encoded scalar MULi/ADDi plus literal writes. Source-observed model independently evaluated via existing integer add/multiply primitives, not integrated or flag validated. Report-only differences, strict corpus identities and protocol. CI pending.

F2.14 independent conversion oracle and exact FDIV power-of-two fixtures: 16384 FTOI, 1024 ITOF, 128 encoded masked conversions (no flag changes), 260100 DIV, 130560 RSQRT, 256 SQRT synthetic evaluations. Exact word comparisons; not a new physical corpus. CI pending.

F2.14 combined CI 47685940324 passed both platforms (61/61 CTest and both package consumers). Historical TriAce: mathematical 7/8 arithmetic words, VF3.x 42546665 vs 42546666; observed 8/8, unchanged input 4/4 each. Gate observed arithmetic exactness; preserve mathematical mismatch report. Separate source-observed MAC lane and FDIV candidate added, no change to integrated default arithmetic. Synthetic overflow-latch/product precedence and raw negative-zero FDIV I/D contrast; pending CI. Not new hardware measurements.

F2.14 observed ACC/FDIV candidate fbb4817, library CI 47686589522 and structural CI 47686589567 passed. Deterministic model differential uses xorshift32 seed 0x6e2d94a1, 4096 arbitrary raw triples plus 256 edge pairs, comparing ADD/SUB/MUL/MADD/MSUB and DIV/SQRT/RSQRT, then OPMULA/OPMSUB on three lanes. 60928 raw-word comparisons (4352 each for eight scalar operations, 13056 each outer operation). Report first differing raw tuple, exact mismatch counts and selected FMAC U/O or FDIV I/D mismatch counts; outer flags not compared. Synthetic, not hardware pass rates. Exact algebraic fused-vs-staged discriminator (1+2^-23)*(1-2^-23)-1 separates -2^-46 from the staged -2^-24 result. CI pending.

F2.14 final CI 47687082981 passed both platforms (62/62 CTest, package consumers and pinned checks); identical deterministic model comparisons 60928, 15147 unequal words, 1138 unequal selected-flag outcomes (outer flags not compared). Full per-op counts and scope in docs/isa/vu-numerical-audit.md. Both rounded candidates b3800000 versus exact algebraic a8800000. Scoped acceptance, no physical accuracy inference. F2.15 first batch adds pinned encoded CLIP/FCGET replay, 28 existing recorded VI words (not additional hardware cases). CI 47687745148 passed both platforms, 63/63 CTest and 28/28 exact replay words (14 basic, 10 consecutive, 4 alternating).

F2.15 second batch adds directed synthetic encoded FMAC/FSSET and CLIP/FCSET adjacent retirement, negative product/positive final MADD, FDIV/FSSET S-stage offsets -1/0/+1, flag visibility through VF RAW and WAITQ stalls, and same-pair FMAC/FSSET transactional rejection via raw and value APIs. The coincident FDIV-before-FSSET model is explicitly provisional, with a query for pending coincidence. Combined CI 47688470995 passed Linux/Windows (63/63 CTest, pinned historical checks, installed/embedded consumers). F2.15 scoped acceptance complete; see docs/isa/vu-flag-audit.md. No new historical or physical measurements.

F2.16 independent first batch (while F2.15 CI runs): exhaustive 128 unit/enable/request debug gate projections with ordinary/branch stop TPC and VPU-STAT masks; malformed and conflicting controls rejected. Encoded E-delay tests continue pending FDIV/EFU after stopped cursor using explicit elapsed cycles; EFU word compared to same numerical candidate. CI 47688799024 passed both platforms; no autonomous debug interrupt delivery or new console measurement.

F2.16 second batch: encoded ordinary D, branch T with one delay pair, disabled and wrong-unit gating, post-stop flag retirement, transactional nested and simultaneous control rejection, and opt-in VU0 M-release history through E termination. Interrupt event is caller-visible only; no global delivery. CI 47689289419 passed Linux/Windows.

F2.16 boundary batch: both unit sizes, malformed pending branch and mixed control cursors, E-delay literal/forbidden memory and branch placement, delayed external store after E, invalid debug event cause/unit, PATH1/E refusal and explicit primary M-release to existing COP2 gate. Static wrap candidates are not executable branch wrap evidence. Combined CI 47689549455 passed both platforms (63/63 CTest and both package consumers); scoped F2.16 accepted.

F2.17 initial batch: representative canonical micro execution inventory (95 upper, 69 lower, both units; expected 311 accepted/17 VU0 rejections), explicit external inputs, zero initial stalls, nominal retirement. Also distinct MAX/MAXx encoded vector-result regression after correcting base mnemonic operand selection. CI 47689768941 passed both platforms (64/64 CTest including exact inventory counts, pinned comparisons and installed/embedded consumers). F2.17 and original extended F2 scoped acceptance complete. See docs/isa/vu-reference-acceptance.md; expanded public-header consumer fixture pending follow-up CI. No hardware claims.

F3 ERX binding candidate batch: pinned UFE3 source re-reviewed; synthetic exact name/ordinal, multiple providers, raw version and zero words, incomplete prefix vs out-of-range distinction, malformed slot/name/range and count cap. No real module loader or hardware test. CI pending.

F3 MHI16 source-model projection: pinned generator review, validated complete signed chain before projecting common carry-adjusted high halves, raw before/after addresses and words, 32-bit base wrap, cycle/limit rejection and 393216 synthetic halfword comparisons; no actual relocation application or inferred LO16 sites. CI pending.

Deferred retail evidence: [SDBZ USA discovery regression](../analysis/sdbz-discovery-regression.md) records earlier reported local baseline, verified input identities and empty symbol/string sections. Earlier local correction/regression and discovery measurements are not a current-main CI result; reproduce before treating them as validated on main. No retail input committed.

F3 ERX candidate and MHI16 combined CI 47691464281/47691575955 passed Linux/Windows; F2 expanded package consumer CI 47691357168 also passed. GS local-copy batch adds exact field accesses for all 13 formats, bit-level overlap and earlier-write classification, directed nominal-vs-snapshot candidate comparison, reversed traversal, disjoint high nibbles, wrapped aliases and repeated destination rejection. CI pending; synthetic only.

F3 GS host logical-byte fixture: all 13 formats, nine pixels per format across row boundaries, split pixel chunks, little-endian bit oracle, final nibble padding, explicit download snapshot, exact upload completion, 24-bit alpha and contiguous byte preservation, cancel/invalid/oversize rejection. No new hardware observations. CI pending.

F3 GS audit fixtures: four vertical traversal orders compared with pairwise interval oracle, colour/depth XOR physical alias across distinct bases, and move construction/assignment of staged upload. No physical observations. CI pending.

F3 VIF UNPACK context: 13 defined formats, three reserved selector refusals, signed/unsigned expansion, all 65025 nonzero cycle pairs with NUM=0 (16646400 destination steps), exact directed fill/mask/ROW and TOPS wrap, complete framed payload rejection. V3 zero-W is opt-in, IRQ/zero cycles not executable. Synthetic source-model tests, CI pending.

F3 local VIF command context fixtures: complete encoded state/UNPACK sequence, explicit TOPS/DBF acknowledgment, MPG unit-specific pair wrap and exact word ordering, no partial upload on truncation, VIF0 and IRQ/external refusals. No actual VU start or FIFO scheduling. CI pending.

Combined GS audit CI 47692888593 and VIF UNPACK/local command CI 47693189203/47693339179 passed Linux/Windows. Fragmented VIF transport fixture covers 41 byte split positions, complete local retirement, unchanged incomplete suffix, external acceptance and stale/rejected/cancelled receipts, unit and IRQ gating, resource cap. CI pending; no hardware observations.

F3 flat VIF1 source-chain tests: CALL/RET subroutine reuse under distinct return stack, tag/byte bounds, cycle/REFS rejection, exact high64/padded TTE payload candidates, TIE IRQ termination, terminal candidate register fields and pending/rejected/cancelled/completed publication against matching start snapshot. CI pending; no hardware timing or live DMA claim.

F3 GIF ordered batch fixture: partial REGLIST and odd padding, all four FLG values, PRE and descriptor cycling, tag vs EOP boundary, PATH3-mask refusal, explicit publication and stale snapshot rejection. Source-model/synthetic only; CI pending.

F3 IPU fixed-stream fixtures: 66 SETIQ byte split positions, BCLR ahead-of-input starvation, FDEC non-consuming peek and qword compaction, SETTH/SETVQ, exact CTRL/BP/TOP candidates, capacity and output drain refusal. CI pending; source-model/synthetic only.

DMA repair CI 47695058372 and GIF CI 47695235914 passed both platforms; IPU stream CI 47695416443 Linux passed. SIF RPC fixture covers exact SDK 64-byte records, all short lengths, raw signed fields, ambiguous opposite-side completion candidates and non-echoed RPC/packet IDs. CI pending. Linux immediate gate per owner; Windows status separately recorded.

IPU fixed stream CI 47695416443 both platforms; SIF RPC CI 47695867100 Linux passed. IPU codec synthetic 256 prefix bytes, 131071 DC differences, 4096 MPEG2 levels, 512 MPEG1 extension cases and directed CSC/RGB16. New CI pending; no new hardware evidence.

F3 consolidated evidence audit and package consumer: explicit flat VIF1 END-chain -> fragmented transport -> local retirement -> caller-selected completion projection, raw GIF packet-end, IPU CSC and SIF BIND. Installed/embedded consumer validation pending. SIF CI 47695867100 passed Linux/Windows. No additional hardware evidence.

F3 scoped acceptance: IPU codec CI 47696164794 and integrated package CI 47696336762 passed both platforms. The public package chain->VIF->explicit publication, GIF, CSC and SIF fixtures pass. See [F3 audit](../hardware/f3-reference-acceptance.md). No additional historical or physical observations counted.

F1 COP0 transfer classification: rendered EE-ISA pp.317–336; 131072 synthetic raw direction/rd/low field combinations and 80 recognized forms at fixed rt, sign-extended reads, low32 write request, zero-GPR suppression, active-counter undefined, unsupported usability. CI pending; no hardware measurements.

F1 COP0 transfers CI 47698334391 Linux passed, Windows pending. Breakpoint synthetic 768 mode/bit/access cases, virtual masks, missing-value and trigger/flag tests, both BED candidates, reserved write refusal. Primary manual conflict retained; new CI pending.

F1 selected COP0 register effects: synthetic one-hot Context/Config field writes, all eight K0 and 64 Wired encodings, Compare IP7 clear, 8192 repeated-step Count/Compare wrap comparisons and large-cycle boundary fixtures. Source-specification model only; CI pending.

F1 COP0 transfers, breakpoints and register effects CI 47698334391/47698612036/47698755028 passed both platforms. Encoded COP1 local retirement fixture: 24 arithmetic/compare leaves, 512 FCR31 flag combinations, 524288 branch cases, raw transfers, invalid fields/usability and memory boundary refusal. CI pending; existing historical results not counted again.

F1 ACC latch: source-inspected PCSX2 iFPUd.cpp distinguishes finite vs saturated maximum. Encoded sequence fixtures, all four accumulate selectors with product overflow and finite cancellation, FCR write independence, latch replacement and malformed context rejection. Synthetic source-model only; CI pending.

COP1 encoded execution and ACC latch CI 47699445566/47699641720 passed both platforms. F1 EE encoding audit synthetic 267 scalar leaves, 1024 PMFHL field, 32 SYNC, 1024 JALR and 2097152 SA setup cases. New CI pending.

F1 residual bit audit and integrated public consumer: 11 additional primary scalar patterns, specialized COP0/COP2 transfer fields, require zero unclassified metadata bits, 60 primary scalar rows, 267 scalar leaves. Package consumer covers COP0 Count/Compare acknowledgment and encoded COP1 arithmetic/compare/branch. CI pending.

F1 scoped acceptance: scalar audit CI 47700337262 both platforms; integrated F1 CI 47700582800 Linux passed (146243480587), Windows pending at acceptance. See [F1 audit](../isa/f1-reference-acceptance.md). No additional hardware observations.

F4 corpus reconciliation: update stale scope dispositions to 34 source-only, 13 historical-subset checked and 31 deferred (78 total). Distinct transcript identities remain separate from per-word comparisons. New Linux reference gate authenticates pinned HEAD, complete expected-file tree and 234 indexed source/expected/executable object references without executing upstream binaries, then reruns the independent offline checker on exact Git object bytes. Requires 1272/1273 with exact known RSQRT discrepancy. CI pending; native EFU/FDIV/TriAce/CLIP separate existing library gates.

F4 CI 47700978736 (Linux job 146244748929) passed: 78 transcript identities, 234 object references, 1272/1273 independent historical comparisons with the exact known RSQRT discrepancy. Integrated F1 CI 47700582800 now passed both platforms; Linux log confirms 64/64 CTest and installed/relocated and embedded consumers, EFU 141/208 mathematical and 208/208 observed, FDIV 1284/1284, TriAce 7/8 mathematical and 8/8 observed with four unchanged inputs, CLIP 28/28. Final audit detected discrepancy ledger truncation at 304fc65; restore EE-001–029 and all earlier notes verbatim from 02dcb68, preserve every later addition, add stable-ID validation. New structural CI pending.

Phase F final scoped acceptance: Linux structural CI 47701222517 at 802e6a0 passed after full ledger restoration and stable-ID guard. Integrated library baseline c1e33b3, CI 47700582800 passed 64/64 CTest on both platforms, with both external consumer modes and exact historical native comparison results. [Final audit](phase-f-acceptance.md) records 16/16 original deliverables, no new physical hardware observations, and residual dispositions.

## Post-Phase-F discovery regression

Combined audit 2340254, mixed WAX 428c1e6 and pointer-flow c9afe5a passed both platforms in CI 47704244202, 47704408762 and 47704557321 respectively. The [owner-reported original SDBZ regression](../analysis/sdbz-discovery-regression.md#owner-reported-original-retail-regression-at-c9afe5a--2026-12-06) records 3 selected tests passing, 98.20% archived recovery and zero archived matches among 823 withheld candidates; distinct from CI and independent reproduction. Stage 3 accepted, stage 4 refinements remain open.

Stage 5/6 owner-reported original retail validation at fb285d8: all three selected tests passed, 8 absolute switch sites/215 slots/81 destinations, 7 zero linked slots and unchanged entry overlap. CI 47706050097/47706243377 independently passed both platforms. Stage 7 generic pinned runner synthetic integration CI pending; private results not yet reproduced by agent.

Stage 7 runner Linux CI 47706879894 passed, Windows pending at inspection. Independently reproduced seven native modes on pinned private ELF/export using fb285d8 source ZIP, GCC 14.2/Ninja; local interleaved-frame variant also passed reference_discovery and native CLI interchange. See [regression details](../analysis/sdbz-discovery-regression.md). Full extension CI pending. No proprietary data in repository.

Pinned private full runner at ad41854 locally passed (exact committed runner and native changed blobs); 98.99% archived recovery. Non-destructive selector-only review profile locally exercised; synthetic review tests and CI pending. Stage 7 original runner 47706879894 passed Linux and Windows.

Stage 7.3 local GCC 14.2 native discovery and CLI interchange tests passed; seven-mode pinned retail runner passed on original inputs (99.46% archived recovery, 84 missing). Review profile Linux CI 47708021652 passed; Windows pending at inspection. Tail-stub cross-platform CI pending.

Stage 7.4 local native discovery/CLI tests and seven-mode pinned retail runner passed (99.67% recovery, 51 missing). Full CI pending; earlier selector review CI 47708021652 passed both platforms.

Stage 7.5 local native discovery and CLI interchange passed, seven-mode pinned private regression passed (99.80% recovery, 31 missing). Stage 7.4 Linux CI 47708986111 passed, Windows pending at inspection; new cross-platform CI pending.

Stage 7.6 local native discovery, CLI interchange, synthetic private runner and seven-mode pinned retail regression passed; combined review 2556/0 archived matches, native inventory unchanged. Stage 7.5 Linux CI 47709448181 passed; new full CI pending.

Stage 7.7 private runner synthetic and full seven-mode pinned retail regression passed. Native inventory/relationship metrics unchanged; mapped-storage review and combined profile 2671/0 archived matches. Stage 7.6 Linux CI 47710119487 passed, Windows pending at initial inspection; new CI pending.

Stage 7.8 local native discovery, CLI interchange, synthetic runner and full seven-mode pinned retail regression passed. Exact prior residual sets and coverage unchanged. Stage 7.7 Linux CI 47710658753 passed; new CI pending.

Stage 7.9 native discovery, CLI interchange, synthetic runner and seven-mode pinned private retail regression passed locally. All earlier residual sets and coverage equal; extended review 2734/0 archived matches. Stage 7.8 Linux CI 47711207880 passed; new full CI pending.

Stage 7.10 local synthetic regression including archive-independent consumer CLI and bad-pin rejection passed. Pinned SDBZ consumer and seven-mode regression passed with exact tier/review/residual equality and 25096 preserved audit records. CI pending. No private report committed.

## Scoped post-F discovery acceptance

[Final discovery acceptance](discovery-acceptance.md), implementation baseline 884e46a. CI 47711761263 (scalar) and 47712010713 (consumer) passed Linux and Windows. Final local pinned USA runner and synthetic private regression passed; exact previous metrics/residual sets reproduced. Four related SDBZ build consumer smoke tests passed; only USA has archived overlap metrics. 99.80% archived recovery, not ground-truth precision/recall; no new hardware validation. Dynamic indirect residual remains deferred.

Stage 6.1 dynamic continuation: object dependency and independent budget commits 86ec860/9d375a0 passed Linux and Windows (47714739910/47714920597). Stage 6.2 lexical installation/offset-compatible evidence native and CLI fixtures added; validation pending. No runtime edge or candidate disposition changes.

Stage 6.2 initial CI 47778005823 failed both builds on a duplicate native fixture local identifier; corrected in the refinement. Private header-only probe on pinned USA and verified header blobs found no exact contiguous store/run matches, leading to bounded interleaved store and mapped zero-prefix observations. Refined tests and CI pending.

Stage 6.2 refined native header-only probe passed locally on all four pinned SDBZ executables. See [private regression](../analysis/sdbz-discovery-regression.md#stage-62-dynamic-continuation--private-table-installation-probe) for aggregate counts and exact header identities. CI 47778748732 Linux build failed on test-local name collision; isolated new fixtures in their own scope. New CI pending; not a full HEAD build or seven-mode acceptance rerun.

Stage 6.2 7539840 Linux CI 47779030436 passed; Windows failed C4456 due to a shadowing fixture variable, renamed in family extension. Independent native family probe compiled with warnings-as-errors and passed all four pinned SDBZ images. See private regression aggregate evidence. New full CI pending.

Stage 6.2 family CI 47780011486 passed Linux and Windows. Stage 6.3 initial e890bfa Linux CI 47780731065 passed, Windows pending; verified-header native probe on all four pinned retail images passed. See private regression for aggregate evidence. Bounded consumer extension tests/CI pending.

Stage 6.3 initial CI 47780731065 passed Linux and Windows. Refined exact-header native probe passed all four pinned retail executables, with two additional writable indirect-load consumers and one additional unknown-valued assignment per build. See private regression aggregate evidence. Refined CI 47781370944 pending at observation.

Stage 6.3 refined CI 47781370944 passed both platforms. Stage 6.4 optional runtime transfer adapter correlation and malformed-input fixtures added; CI/local validation pending. Synthetic observations are not retail runtime execution evidence.

Stage 6.4 ccf5f08 Linux CI 47782478684 passed, Windows pending at inspection. Exact-source local build remains pending; opt-in CI tracked-source archive added for disconnected validation. No retail runtime captures or private inputs used in CI.

## Stage 6 dynamic continuation acceptance (2026-12-07)

[Final acceptance](discovery-acceptance.md), exact-source implementation baseline e714341. CI 47782478684 and 47782757531 both passed Linux/Windows. Verified CI source ZIP commit identity, GCC 14.2/Ninja Release local build, native fixture and CLI interchange/evidence/regression synthetic tests passed. Rebuilt original 4eda22a CLI from exact verified blob and unchanged dependencies; both pinned seven-mode reports identical except revision/tool hash/timings, all twelve private residual sets equal. Four pinned retail consumer exports, sixteen static scans and four synthetic null-target correlation bundles passed. No authentic retail runtime observations claimed.

Post-Stage-6 DOT exporter added with synthetic and actual native-report CLI fixtures; Linux/Windows CI and optional local Graphviz syntax validation pending. No private report upload or new Graphviz build dependency.

DOT initial 28d2a72 exact tracked ZIP from CI 47784496465 verified by embedded commit SHA, local `test_discovery_dot.py` passed using unchanged native binary from exact e714341 build. Graphviz 2.42.4 rendered eight focused/selected USA graphs: object dispatch 5 nodes/4 edges; intraprocedural flow 6/5; entry relationship 3/2; table slots 453/828; method families across all receiver offsets 21/26; assignments 706/512; indirect evidence 327/452; synthetic runtime 3/2. The unfiltered receiver slot view includes 26 differing pairs, 23 when both receiver offsets include zero (18 bases, 17 distinct targets). Added independent signed receiver-offset filter and explicit runtime static comparison nodes, directed tests for both plus slot/assignment fixtures. Final refined CI and rendering pending. No private graphs uploaded.

Graphviz DOT checkpoint: refined implementation 712ffb4 exact tracked-source ZIP from CI 47784865004 verified by embedded SHA. Local directed/actual-native DOT test suite passed with unchanged e714341 native binary; four pinned SDBZ family views with receiver offset 0, slot 0x2c and differing-only each rendered 18 table nodes/23 relationships (17 distinct linked targets). All four synthetic runtime correlation graphs rendered 4 nodes/3 edges; actual native synthetic VU0/VU1 flow views rendered. Full unfiltered USA object dispatch 29490 nodes/23592 edges, vtable evidence 8943/26910, vtable families 788/3611 and assignments 706/512 all accepted by Graphviz nop parser. Full object-dispatch layout exceeded local time limit; focused SVG views succeeded. Initial CI 47784496465 passed Linux/Windows; refined CI 47784865004 Linux passed, Windows pending at inspection. Native algorithms and interchange unchanged. No private DOT/SVG output published. Stop at DOT milestone before broader roadmap; recheck final Windows result at resumption.

Post-F roadmap R3 first batch: ordinary ET_REL REL halfword association and field projection; primary MIPS ABI pp. 4-17–4-19 directly rendered and reviewed. Directed native and CLI synthetic fixtures added, CI pending. No real module relocation or hardware measurement claimed.

R3 initial ordinary REL batch 3645fc3: exact tracked-source archive from CI 47785907933, ZIP commit comment verified, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests; native fixture, all 1,638,400 arithmetic comparisons, actual ELF inspection Python suite and eight selected ELF CTest checks passed locally. Tool SHA-256 6ecfef44bf5a83802835a4c28fe9a6d1d7be1a570bf709f378e77ea365c433ac. Linux CI 47785907933 passed; Windows pending at inspection. ET_REL only; adjacent same-symbol pairs, orphan/unmatched/invalid/GP-special observations. No retail regression needed for this isolated ET_REL-only mode; no existing discovery changes. Next investigate orphan/repeated-high conventions against primary and pinned toolchain source; do not infer general relocation application.

R3.1 CI 47785907933 passed both platforms. R3.2 opt-in extended ordinary REL observations implemented: historical GNU consecutive same-symbol distinct-site high runs, per-high AHL, shared-low ambiguity, conservative contiguous orphan context, independent low projection and strict report preservation. Mixed-symbol/duplicate/invalid/special runs refused. Pinned historical BFD source reviewed; ABI PDF access blocked on follow-up. Native and actual CLI directed fixtures added, CI pending. General nonconsecutive association, GP-specific projections and other relocation fields remain open. No production changes.

R3.2 implementation dab0933: exact tracked-source ZIP from CI 47788675793 verified, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests. All eight ELF CTest checks passed, including actual CLI interchange, native repeated-high/ambiguity/duplicate fixtures, original 1,638,400 arithmetic cases and 65,536 independent low-field comparisons. Tool SHA-256 61f7219d5ac6d88ba7bab95f781a4fdd99bd5023952cb1e3ff823ad3cd06e4c3. Linux CI 47788675793 passed; Windows pending at inspection. Refined strict CLI to avoid extended scan allocations and invalidated duplicate orphan sites; directed gap and duplicate-orphan fixtures added. Refined CI pending. Nonconsecutive same-symbol matching remains deliberately unsupported; next GP-specific field arithmetic after this checkpoint. No linked retail changes or hardware claims.

R3.2 refined f710217 exact tracked-source archive (CI 47789090760) verified by ZIP commit SHA, GCC 14.2/Ninja Release build and all eight ELF CTest tests passed locally, including CLI strict/extended parity, gap and duplicate-orphan negative fixtures. Tool SHA-256 f0cd634ed0fa671d3edd499bf85f298c85054b02b0df90e2d5a0286644d47754. Initial CI 47788675793: library (windows-latest): in_progress; library (ubuntu-latest): success. Refined CI 47789090760: library (windows-latest): in_progress; library (ubuntu-latest): in_progress. Recheck unfinished platform runs. Conservative consecutive high/orphan observation scope implemented; arbitrary interleaved matching and actual linker behavior remain unproven. Next R3.3 special GP-relative projections using explicit caller-supplied placement/GP and independent evidence. No production changes or linked retail regression required for this ET_REL-only addition.

R3.3 GP-relative initial implementation: primary ABI mirror rendered pp.4-18–4-20; _gp_disp strict consecutive relocation/placed-word association, explicit target section base and GP, modular projection with unknown/unmatched preservation. Independent GPREL16 candidates retain printed external +GP vs pinned linker -GP discrepancy; local GPREL32 helper. Native 786432 GPREL16 and 262144 GP displacement arithmetic comparisons, directed CLI/native placement, boundary and unresolved tests added. CI pending. R3.2 initial CI 47788675793 both passed, refined Linux 47789090760 passed, Windows pending at observation. No general linker or production change.

R3.3 initial exact-source local build 7472276 compiled GCC 14.2/Ninja Release, but native ELF fixture returned 39 due to stale RELA bytes in moved synthetic symbol record (SHN_XINDEX). Arithmetic loops passed before this failure. Explicitly zero remaining symbol fields and add duplicate GP site CLI negative fixture. R3.2 refined CI 47789090760 passed both platforms. R3.3 CI reference validation 47790006978 passed; library CI 47790007123 not yet closed at observation. Rebuild corrected revision and rerun eight ELF tests.

R3.3 checkpoint: initial implementation 7472276 exact tracked-source archive verified by ZIP SHA comment, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests. Initial library CI 47790007123 failed both platforms on ELF test fixture; arithmetic loops passed locally, corrected stale synthetic symbol record in e9ef725 and added duplicate-site negative. Local build used exact 7472276 native implementation plus two corrected test files verified against committed blobs e903f6144d26060518b1a50eb33cd441b5a4d744 and ac01915aed8a8b8f93eb42875b36b5f9e75dbe28. All eight ELF CTest checks passed, including actual CLI. 786432 GPREL16 and 262144 GP displacement arithmetic comparisons passed, alongside previous regression tests. Native ee-elf SHA-256 d470e4e50f50ba7e40990ac2100733bb7a65474deca6b3b7668eb0ebea4b5aab. Corrected CI 47790351675: library (windows-latest): in_progress; library (ubuntu-latest): in_progress. Prior refined R3.2 both platforms passed. Reference ledger validation 47790006978 passed. Next check corrected CI, implement remaining ordinary relocation field projections; preserve printed external GPREL16 discrepancy and explicit GP provenance. No linker application or retail test needed for these ET_REL-only additions.

R3.4 ordinary single-field projections implemented (NONE/16/32/REL32/26/LITERAL/external GOT16/CALL16/GOTHI/LO/CALLHI/LO, explicit PC16 models). Caller terms only, no generic linker, local GOT16 placement/association deferred. Native 786432 arithmetic comparisons and actual CLI fixtures added. R3.3 corrected CI 47790351675 Linux passed, Windows pending at inspection. New CI pending. Next validate this batch, then inspect ERX provider/version evidence and integrated formats acceptance. Prior discovery/retail unchanged.

R3.4 implementation defe2f8 exact tracked-source archive from CI 47791135274 verified by embedded commit comment, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests. All eight ELF CTest checks passed, including 786432 native half16/scaled PC16/unscaled PC16 comparisons, prior arithmetic regression and actual CLI projections/refusals. Tool SHA-256 34d01411f3e93668093e110746464ef946e3cc259279f2dc20b1102138da1e9e. R3.3 corrected CI 47790351675 passed both platforms. R3.4 library CI 47791135274 Linux passed, Windows running at inspection; reference validation 47791135326 passed. All ordinary ABI relocation identifiers now have scoped arithmetic support except local GOT16 pairing/placement, which remains explicitly deferred; no dynamic-linker or whole-image relocation engine. Next verify final Windows CI, assess local GOT16 association and ERX provider/version evidence, then integrated formats validation. No production changes or linked retail regression necessary for pure field helpers.

R3.4 local GOT selected-pair projection implemented with explicit destination/GP/slot evidence and native 196608 arithmetic comparisons plus actual CLI fixtures. Historical BFD and rendered ABI p.4-20 inspected. Previous Windows CI 47791135274 failed test-only C4456 shadowed bytes; renamed branch_bytes in tests/elf.cpp. Linux previously passed. New CI pending; next R3.5 ERX version/provider evidence after validation. No allocation or inferred placement.

R3.4 local GOT c96c553: verified tracked-source ZIP from CI 47792324557, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests; all eight ELF CTest checks passed (196608 new GOT arithmetic cases and directed CLI positive/negative tests). Native tool SHA-256 9adba71ff3673b5fc9ec2ab3ff9f5941354612b10e71cf383b0657ec7d6bca7c. Replacement Linux CI passed, Windows running at inspection; previous Windows C4456 fixture corrected. R3.5 initial native caller-policy projection implemented, preserving raw ERX observations and explicitly refusing ambiguous active/version-matching records. Pinned single-title peer cannot establish actual loader compatibility. Directed native fixtures added, CI pending. Next validate, then add bounded native interchange for caller provider policies if warranted; genuine ERX policy remains an evidence question. No private or production changes.

R3.4 final local GOT c96c553 exact-source build passed 8/8 ELF CTest checks, including 196608 carry/page comparisons and selected-pair CLI fixtures. Replacement CI 47792324557: library (windows-latest): success; library (ubuntu-latest): success. R3.5 native policy baseline b9f330b exact tracked-source archive from 47792885062 verified by ZIP SHA comment. GCC 14.2/Ninja Release built ee-elf, ee_elf_tests and ee_sony_relocation_tests; all nine selected ELF/Sony CTest checks passed, including explicit policy ambiguity, inactive/excluded records, exact raw/low comparison, incomplete/zero/missing export words, and invalid policy/duplicate active identity/limits. Sony test binary SHA-256 41cb75f21d5b921b182c6d94e7505e7861c1348a849b758def1ac2490161e0b0. CI 47792885062: library (ubuntu-latest): success; library (windows-latest): in_progress. Actual ERX loader version negotiation remains unproven; caller policy only, not automatic binding. Next finish native/CLI policy interchange with lossless provider IDs and explicit observations, then R3.6 integrated formats validation. No production changes.

R3.5 native policy CLI implemented with versioned whitespace-token request and JSON projection, 16 MiB/4096 providers/one million word bounds, raw stub marker and slot validation, lossless byte names and uint64 decimal string output. Actual CLI tests registered in CTest; CI/local validation pending. No authentic loader policy inferred. Next exact-source integrated validation and final scoped R3 acceptance.

Integrated local GCC 14.2/Ninja Release build of exact source b225700 exposed preexisting DVP test -Waddress (constant relocation lookup); convert the two constexpr relocation lookup assertions to static_assert, preserve runtime DVP symbol checks with null guard. Initial CTest 64/65 passed; new ERX negative fixture accidentally shortened a valid number instead of removing the final word. Corrected by removing the complete token. Full local build and all 65 CTest checks passed with these two test corrections. Native implementation unchanged, ee-elf SHA256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. Corrected source-archive CI pending. R3.5 native CI 47792885062 passed both platforms.

[R3 residual formats acceptance](r3-formats-acceptance.md): full local 65/65 CTest and 2/2 consumers, eight additional integration suites, original pinned seven-mode and four-build exact discovery parity. Corrected CI 47794363331: library (ubuntu-latest): success; library (windows-latest): in_progress.

Corrected R3 CI 47794363331 at 17c740a3de91bece30dc5a4f9995aad2da5ac820 completed successfully on Linux and Windows. No repair required; R3.1–R3.6 cross-platform scoped acceptance complete.

R1.1 initial ordinary scalar batch: ten independently reviewed primary patterns (ADD, ADDI, ADDIU, ADDU, AND, ANDI, DADD, DADDI, DADDIU, DADDU); EE-ISA v6.0 printed pp.24–29,47–50,396–397 directly rendered. ADDI uses appendix p.396 selector (opcode 8), not the inconsistent p.25 opcode diagram (0); remaining operand positions agree. No decoder or execution change. 70/267 scalar leaves now have primary rows, including the explicitly corroborated ADDI interpretation. Native tests enumerate 163840 register-field combinations (each also checked with a fixed-zero bit set), 327680 immediate patterns and existing all-bit mutation tests. CI pending. Remaining logical, comparison, subtraction and shift diagrams are next.

R1.1 second batch: nine additional primary patterns (DSLL, DSLL32, DSRA, DSRAV, DSRL, DSRL32, DSRLV, DSUB, DSUBU), rendered EE-ISA v6.0 pp.54–55,57,59–64. Existing DSLLV/DSRA32 rows retained. Constant versus register shift forms independently distinguish fixed RS from fixed SA. Scalar primary inventory 79/267. Native fixtures add 294912 complete field combinations, each also tested with a forbidden bit set; cumulative 458752 register/shift combinations and 327680 immediate patterns. No execution, selector or interface version change. First batch reference CI 47795711312 passed; library CI 47795711056 pending on both platforms at inspection. New CI pending. Direct container Git access failed DNS; source archive requested, no local or retail run claimed. Next finish remaining 32-bit shifts, logic, compare, subtraction and HI/LO ordinary forms before R1.2.

R1.1 third batch: 21 additional primary scalar rows; EE-ISA v6.0 rendered printed pp.85–86,89–90,93–95,104–115,135–136. HI/LO transfers, NOR/OR/ORI/XOR/XORI, 32-bit shifts, comparisons and subtraction. Primary inventory 100/267. New native fixtures enumerate 425984 register/shift combinations, 128 HI/LO fields and 262144 immediate patterns; cumulative R1.1 1,474,688 operand patterns, with fixed-bit negatives and all-row mutation tests separately. ORI prose sign-extension conflicts with its zero-extension operation; SLTI/SLTIU descriptions/pseudocode refer to RD although the encoded destination is RT. Preserve these as manual discrepancies; no semantic/decoder change. Prior R1.1 CI 47795711056 and 47795908810 passed both platforms; new CI pending. Next review EE-specific scalar MADD/MADDU, MULT1/MULTU1 and MFSA before closing R1.1.

R1.1 final scoped ordinary encoding batch: seven additional primary scalar patterns MADD/MADD1/MADDU/MADDU1/MFSA/MULT1/MULTU1, directly rendered EE-ISA pp.142–145,148,155,157. 107/267 scalar primary rows. Added 196608 register triples and 32 MFSA destination patterns, each with fixed-zero negative; cumulative 1671328 new R1.1 operand patterns. MADD1 p.143 prose names HI0/LO0 for writeback despite HI1/LO1 in its operation, heading and bit slices; no semantic change. MFSA is a raw SA save, not an assumed arithmetic shift count. R1.1 implementation scope complete, CI acceptance pending. Third batch reference validation 47797238452 passed; library 47797238350 pending at inspection. Next R1.2 control-transfer, traps and memory encodings; do not reopen discovery. No local execution claimed.

R1.2 conditional branch batch: 16 independent primary fixed patterns, directly rendered EE-ISA v6.0 printed pp.30–45; scalar inventory 123/267. Added separate specified_branch_link_source query for BGEZAL/BGEZALL/BLTZAL/BLTZALL (GPR31 source explicitly undefined), without altering decoder, CFG, or link semantics. Native tests enumerate 1048576 raw displacement patterns, 512 RS/offset patterns, 4096 two-register patterns and 4096 zero-RT constraint checks, plus existing all-bit mutations. Third R1.1 Linux CI 47797238350 passed; Windows pending at inspection. Final R1.1 reference CI 47797368406 passed; library 47797368405 pending. New CI pending. Next direct jumps, traps and memory forms. No new local or retail run claimed.

R1.2 second batch: 16 additional primary patterns J/JAL, BREAK/SYSCALL and all 12 ordinary trap forms, directly rendered EE-ISA v6.0 pp.46,65–66,122–134. Scalar inventory 139/267. Software code fields remain variable (20 bits BREAK/SYSCALL, 10 bits register traps), not reserved zeros. TGEIU/TLTIU use sign-extended immediate bits before unsigned comparison; no numerical execution or exception-delivery implementation change. J/JAL use 26-bit index, existing target semantics remain unchanged. Native fixtures enumerate 2097152 software code patterns, 6144 register-trap codes, 393216 immediate-trap patterns and eight jump boundary index cases, plus existing all-bit mutations. Both third and fourth R1.1 Linux jobs passed (47797238350/47797368405), Windows still running at inspection. Initial R1.2 CI 47797817311 pending; new CI pending. Next memory and remaining conditional forms; no local or retail run claimed.

R1.2 memory batch: 22 primary scalar rows (11 ordinary loads, 8 ordinary stores, LQ/SQ, PREF), directly rendered EE-ISA v6.0 printed pp.69–72,74,76–77,79–80,82,84,96–99,101,103,116–117,119,141,287. 161/267 scalar primary rows. Independent integer virtual-address projection preserves signed offset, GPR0, 32-bit wrap, natural alignment checks, original translation address for merge transfers, and pre-translation low-four-bit masking for LQ/SQ. PREF hint remains variable and is excluded from ordinary address helper; no cache/exception execution, coprocessor access or memory fusion. Native fixtures add 1441792 immediate patterns and 22528 register pairs; separate alignment/address checks and all-row bit mutations. LW p.79 says halfword despite two-bit test; SW p.116 says both bits nonzero despite two-bit nonzero test. LWR p.82 tests byte=4 despite two-bit byte index and prose sign-bit rule; no merge data semantics added. R1.1 all four batches passed Linux/Windows; R1.2 first two Linux jobs passed, Windows pending at inspection. New CI pending. R1.2 ordinary scope implemented; next R1.3 MMI, leaving coprocessor memory forms to R1.4.

R1.3 initial packed arithmetic batch: 19 primary scalar rows PABSH/PABSW, nine PADD variants, PADSBH, PAND, six PCEQ/PCGT comparisons. Directly rendered EE-ISA v6.0 printed pp.158–162,164,166,168,170,172,174–177,179,181,183,185,187 on 2026-12-07. Unary absolute forms fix RS=0; binary forms allow all register triples. Native fixtures enumerate 559104 legal register-field combinations (17*32768 + 2*1024), plus 2048 unary nonzero-RS negative tests and existing all-bit mutations. Scalar primary inventory 180/267. PADDSW p.166 underflow predicate has reversed/impossible bounds in its printed operation; retain documented signed saturation range separately, do not introduce new arithmetic semantics. R1.2 branch and trap CI passed both platforms; final memory reference validation 47798708234 passed, library CI 47798708226 pending at inspection. New CI pending. Next packed copy/permute, multiply/divide/accumulator and remaining subtraction/shift groups. No local execution claimed.

R1.3 second batch: 14 additional primary patterns (PCPYH/LD/UD, PEXCH/CW/EH/EW, PEXT5 and all six upper/lower PEXT interleave forms). Directly rendered EE-ISA v6.0 printed pp.189–191,198–208 on 2026-12-07. Six unary forms fix RS=0; eight binary forms permit all register triples. Native fixtures add 268288 register-field combinations and 6144 unary fixed-field negatives, plus existing all-bit mutations. Scalar primary inventory 194/267. No new lane execution or hardware claims. Final R1.2 memory CI 47798708226: library (ubuntu-latest): success; library (windows-latest): in_progress. First R1.3 CI: Standalone reference library 47798967636: in_progress; Reference validation 47798967600: success. New CI pending. Next packed divide/multiply/accumulator, remaining permutations, shifts and subtraction. No local execution claimed.

R1.3 third batch: 18 additional primary scalar rows for packed division, multiply-add/subtract, min/max, interleave, PLZCW and HI/LO reads. EE-ISA v6.0 printed pp.192,194,196,209,213–216,218,220,222,224,226,234–235,237,239,241 directly rendered and inspected 2026-12-07. Native fixtures enumerate 397376 variable register combinations (12 triples, 4 pairs, 2 single-register forms), 4224 fixed-register negative checks, plus existing all-bit mutations. Scalar primary inventory 212/267. PDIVBW p.192 prose zero-extends remainders while bit operations replicate sign bit; retain conflict without changing arithmetic. Packed signed/unsigned word multiply-add and divide restrictions refer to sign-extended words in each 64-bit half, not reserved encoding bits; no new execution behavior. At inspection R1.2 final memory Linux passed, Windows pending (47798708226); R1.3 first and second library CI pending (47798967636/47799098736); new CI pending. Next packed accumulator writes/multiply, pack/rotate, shift/subtraction and PMFHL aggregate constraint. No local or retail execution claimed.

R1.3 fourth batch: 13 further primary patterns for PMTHI/PMTLO, PMULTH/PMULTUW/PMULTW, PNOR/POR, four PPAC forms, PREVH and PROT3W. EE-ISA v6.0 printed pp.243,245–246,248,250,252–254,256–260 directly rendered and inspected 2026-12-07. Native fixtures add 265280 register combinations and 3200 fixed-register negatives, plus existing all-bit mutations. Scalar primary inventory 225/267. No new numerical or lane execution behavior. Prior CI at inspection: 47798708226 library (ubuntu-latest): success; library (windows-latest): success; 47798967636 library (windows-latest): in_progress; library (ubuntu-latest): success; 47799098736 library (windows-latest): in_progress; library (ubuntu-latest): success. Third MMI batch CI: 47799392012 Reference validation: success; 47799392016 Standalone reference library: in_progress. New CI pending. Next packed shift and subtraction forms plus the aggregate PMFHL selector/format distinction. No local or retail execution claimed.

R1.3 final implementation batch: 21 additional primary scalar rows (six immediate shifts, three variable shifts, nine subtraction forms, PXOR, QFSRV and aggregate PMFHL). EE-ISA v6.0 printed pp.227–229,231,233,261–272,274,276,278,280,282,284–286 directly rendered and inspected 2026-12-07. PMFHL row records common fixed bits only; the existing separate format classifier distinguishes five specified formats from 27 unestablished formats. New specified_packed_shift_range query reports explicit PSRAH/PSRLH 0–15 restriction independently of full five-bit encoded SA; PSLLH describes low-four-bit sampling but lacks that explicit restriction. Native fixtures add 655360 operand patterns (14 binary and six immediate shift sets), 196608 nonzero-RS shift negatives, 196608 contextual range observations, and extend the existing 1024 PMFHL format/destination tests with common-fixed-bit checks. Scalar primary inventory 246/267; all MMI leaves now have common fixed pattern evidence. PSUBSH p.274 prose describes truncation despite saturation operation; PSRLW p.269 introductory description says arithmetic while operation zero-fills. No numerical implementation change. Four earlier MMI library runs 47798967636,47799098736,47799392016,47799564747 passed Linux and Windows. R1.3 implementation complete, final CI pending. Remaining 21 scalar leaves: CACHE, four coprocessor memory forms, COP0 transfers/branches/TLB and COP2 transfers/branches. Next R1.4; no local/retail execution claimed.

R1.4 implementation: final 21 scalar common fixed-pattern rows, independently assessed from EE-ISA v6.0 printed pp.290–292,294,318,325,328,336–340,358,379 and EE-VU pp.230–239 rendered on 2026-12-07; specialized COP0 forms retain prior pp.317–336 classifier. Inventory 267/267. CACHE row covers common opcode, not all operation values; MFC0/MTC0 common mask allows encoded performance register field and debug subfields, with existing classifier separately recognizing supported canonical forms. COP2 transfer bits 10:1 fixed zero, bit 0 interlock variable. Coprocessor address projection requires word alignment for LWC1/SWC1 and quadword alignment for LQC2/SQC2 (unlike integer LQ/SQ masking); no actual access or scheduling. Native fixtures enumerate 524288 COP0/COP2 branch displacement patterns, 131072 COP0 subfield cases, 8192 COP2 register/interlock patterns with 81920 fixed-bit negatives, 262144 coprocessor memory offsets plus GPR0 checks and existing all-row mutations. TLBWR p.340 description says Index despite Random in heading and operation; SWC1 p.379 uses LOAD in translation pseudocode despite storing data. No state semantics changed. Final R1.3 reference and library CI 47800627041/47800627113 passed; new R1.4 CI pending. Next R1.5 explicit aggregate and primary source/constraint API and opt-in CLI interchange, then full validation and retail parity. No new local execution claimed.

R1.5 first implementation: additive native ee_primary_evidence and audit_ee_word_encoding APIs and ee_word_encoding_audit_json writer. Explicit EE-ISA/EE-VU edition and representative printed page, primary mask/value, common-field aggregate scope, selector/support/peer/operand coverage, raw-word restrictions, PMFHL format, COP0 subfield classification, COP2 interlock. Unknown and COP2 macro words retain raw/domain/status and null scalar evidence. No inferred privilege, timing, exception or hardware legality. Opt-in ee-disasm --encoding-audit-json ee WORD returns separate version-1 kind, leaving existing text/JSON/JSONL untouched. Native coverage test visits every scalar leaf; Python CTest checks representative conflicts, aggregate and unknown cases, version and legacy isolation, malformed CLI arguments. R1.4 Linux and reference validation passed (47801463765/47801463830); Windows pending at inspection. New CI pending. Next integrated inventory and contextual evidence refinements; no local or retail validation claimed.

R1.5 second implementation: deterministic inventory export and native summary, with 267 unique scalar identities, 263 individual patterns, four aggregate common-field patterns, 257 EE-ISA and ten EE-VU source rows; ADDI appendix reconciliation explicitly marked. No orphan/duplicate primary rows or canonical selector mismatch expected; test enforces these. Peer conflicts remain separately reported, not suppressed. Add CFC1/CTC1 raw FCR index observation using existing primary constraints. Explicit caller-supplied context API and separate opt-in JSON mode report JR/JALR/SYNC delay placement, SYNC class and virtual address alignment projection only when inputs provided. No privilege, cache, TLB, exception delivery or hardware result inferred. Legacy modes unchanged. Tests enforce inventory counts, raw canonical identities, missing context, malformed arguments, zero/false context and integer versus coprocessor quadword address distinction. Initial R1.5 Linux library CI 47802368797 passed; Windows pending at inspection. New CI pending. Direct Git DNS resolution rechecked and failed. No local or retail run claimed. R1.5 implementation complete pending CI; next R1.6 exact-source build and pinned retail comparison.

R1.6 accepted: exact implementation 5539484941de802a87d07295ee82b86ff187a504; CI 47803138109 completed successfully on Linux and Windows, including full CTest and installed/embedded consumers. Exact tracked-source ZIP comment verified (artifact 16052496926); GCC 14.2/Ninja Release built ee-disasm, ee_encoding_observation_tests and ee-elf locally; five focused native/CLI CTest checks passed (full local suite not rerun, full suite passed CI). Actual inventory 267 unique leaves/267 patterns (263 individual, four aggregate; 257 EE-ISA, ten EE-VU; one ADDI appendix reconciliation), zero missing primary, selector/peer conflicts, unclassified leaves and canonical mismatches. Both R3 b225700 and R1 exact-source ee-elf binaries identical SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. All four private ELF pins and USA archived inventory pin verified; full USA seven-mode report and twelve private residual sets exactly equal except revision/tool hash/elapsed timings. Four static scans per variant (16 reports) equal and four consumer exports equal except revision/tool hash. Comparison completed and printed ALL PARITY PASSED; enclosing shell timed out afterward, so hashes verified separately. No proprietary data or private report uploaded. R1 complete within primary pattern/selected operand/context evidence scope; not exhaustive architectural legality, physical execution or timing. Next residual priority R4 hardware interfaces (confirm roadmap), with R2 VU/COP2 and R5 historical numerical evidence remaining.

R4.1 initial primary hardware batch: new primary_device_constraints.hpp provides scoped INTC documented 15-source latch/ack/toggle/pending projection; timer register identities, clock/gate observations, explicit SBUS hold capture and separate OVFF acknowledgement candidate. EE-HW v6.0 pp.28–31,34–39 HTML transcription reviewed (not page images). Timer OVFF ambiguity recorded. Existing source-observed models unchanged. Native exhaustive field fixtures added, CI pending; no local or physical hardware test claimed. R4 plan and evidence boundary in docs/hardware/r4-primary-audit.md. Next DMAC primary register/chain review after Linux CI.

R4.2 initial DMAC register batch: EE-HW v6.0 HTML transcription pp.63–80 reviewed, not rendered diagrams. Nine global and 44 channel register instances, documented masks/access directions, D_CTRL selectors/release cycles, D_STAT documented status clear/mask toggle with stall/MFIFO/bus-error causes, D_PCR CPCOND0 and channel-enable predicate, MFIFO power-of-two size and alignment, CHCR mode/stack and normal/interleave nonzero-QWC observations. Primary projection separate from source-observed helpers; no DMA execution/arbitration/exception delivery. Tests cover 1,048,576 CPCOND0 pairs, 2048 control words, 176 channel predicate cases, 77 channel register queries, 640 start-field combinations, 28 ring sizes and directed status/invalid cases. R4.1 reference CI 47804964557 and library 47804964540 passed both platforms. New CI pending. Next source/destination chain restrictions, suspend/restart, and event boundary audit. No local or hardware execution claimed.

R4.2 transfer batch: primary tag constraints, interleave geometry, targeted stall comparisons, explicit events and stop-sequence checkpoint validation. 30,720 tag, 65,280 interleave, 1,600 stall and 80 event combinations plus directed negatives added; CI pending. Prior register CI 47805890938 both passed. See [R4 audit](../hardware/r4-primary-audit.md#r42--chain-and-transfer-boundaries).

R4.3 command/status batch: 8192 selector/unit/alignment, 64 FQC, 12288 UNPACK count and 16 FBRST fixtures, plus directed boundaries. EE-HW pp.87–89,93–94,103–123,129,140–146 HTML transcription; primary conflicts remain explicit. R4.2 transfer CI 47807347011 Linux passed, Windows passed. New CI pending. See [R4 audit](../hardware/r4-primary-audit.md#r43--command-framing-and-status-fields).

R4.3 final register/context batch: 42 instances, access directions and stopped-state context, mask matrix, ERR warnings, MARK and launch projections. Command/status CI 47808135486 Linux passed, Windows in_progress; final CI pending. See [R4 audit](../hardware/r4-primary-audit.md#r43--register-access-mask-selection-and-explicit-launch-observations).

R4.3 portability repair: CI 47808797090 Linux passed, Windows Build failed on C4456 test-local shadowing. Rename inner launch fixture only; no implementation or expected result change. Reference 47808797267 and prior command/status CI 47808135486 both platforms passed. Corrected CI pending.

R4.4 initial GIF register/packet batch: primary field, pause, independent masks, boundary priority, XGKICK and tag/descriptor observations; 2097152 tag patterns and additional status/control fixtures. R4.3 corrected CI 47809352693 Linux passed, Windows in_progress. GIF CI pending. [R4 audit](../hardware/r4-primary-audit.md#r44--gif-register-and-packet-constraints).

R4.4 packed GIF projection: 2048 bit-routing, 256 Q/RGBA and 2048 A+D address/context cases plus malformed inputs. Corrected VIF CI 47809352693 passed both. Initial GIF CI 47809681367 Linux passed, Windows passed; reference 47809681518 passed. New CI pending. See [R4 audit](../hardware/r4-primary-audit.md#r44--packed-data-projection).

R4.4 GS primary transfer batch: independent 13-format inventory, active side restrictions, 86528 transfer cases, 8388608 coordinate comparisons, transfer register fields and explicit control/event request fixtures. Packed GIF CI 47810546683 Linux passed, Windows passed; GS CI pending. [R4 audit](../hardware/r4-primary-audit.md#r44--gs-transfer-and-event-request-fields).

R4.4 GS privileged fields and event observations: 16,384 width checks, five register queries, 512 CSR, 128 IMR and eight explicit event contexts; transcription GS-HW pp.95,101,144–146,154,156. Packed GIF both passed; initial GS CI 47811404626 pending at inspection, new CI pending. See [R4 audit](../hardware/r4-primary-audit.md#r44--privileged-gs-interface-and-event-observations).

R4.5 IPU register/command batch: rendered EE-HW pp.17,21,175,182–186,188–189,191–199, 5 register queries, 128 data-read, 8192 CTRL, 16384 BP/restart and 2048 selector/option fixtures, directed negatives. GS transfer both passed; privileged Linux passed, Windows pending. New CI pending. [Audit](../hardware/r4-primary-audit.md#r45--ipu-primary-register-and-command-constraints).

R4.5 IPU events and SIF EE interface: rendered EE-HW pp.17,23–24,28,30,42,61,74,175–182,185,197–198; 131072 conversion, 6 event, 2 FIFO, 16 SIF channel, 128 SIF DMA and 4 SBUS level fixtures. Initial IPU and GS privileged CI both passed. New CI pending. [Audit](../hardware/r4-primary-audit.md#r45--explicit-ipu-events-and-sif-ee-interface).

R4.6 primary hardware inventory: 137 register rows, distinct spaces, nullable masks/context, page provenance, native package consumer and actual opt-in version-1 CLI fixture. Final R4.5 Linux passed; Windows pending (47813550313). Integrated CI pending. See [R4 audit](../hardware/r4-primary-audit.md#r46--native-primary-register-inventory).

R4.6 scoped acceptance: implementation 77cf29b, final R4.5 CI 47813550313 and integrated CI 47814338148 Linux/Windows passed, including full CTest and installed/embedded consumers. Exact archive 16057581617 inner comment verified, GCC 14.2/Ninja Release ee-hw and five native hardware targets built, focused CTest 6/6 (1.04 s). Actual inventory 137 rows; JSON SHA-256 a7d4c64fec3a589d6e01d4552f46fc04c761d152b36eff6a54ca344c321f3f32. Exact-source ee-elf rebuilt, SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 identical to R1/R3; no fresh private ELF invocation. No physical evidence or new diagram review. [R4 acceptance](r4-hardware-acceptance.md). Next R2, then R5.

R2.1 primary VU control: rendered EE-VU pp.20–22,200–204,250; additive CCR metadata, 13 VPU-STAT fields and explicit Ready/Run/Stop lifecycle/launch contexts. 33 register, 65536 status, 60 transition and three malformed fixtures. Existing F2 execution and encoding unchanged. CI pending; no new local or physical run. [R2 audit](../isa/r2-primary-audit.md).

R2.2 primary VU placement/launch: rendered EE-VU pp.18–19,50–55,61,63–64,127–128,175–176,204,249–250; canonical aperture contexts, raw/normalized launch units, concurrent EE/VIF ambiguity, pair-level E-delay/literal constraints, unwrapped delay/target coordinates. 196608 aperture, 524288 launch, 5242880 target and 256 placement fixtures. R2.1 Linux passed; Windows pending. New CI pending. [R2 audit](../isa/r2-primary-audit.md#r22--placement-address-units-and-launch-contexts).

R2.3 dependency/publication/flag queries: rendered EE-VU pp.40–41,44–46,48–50,211. 1048576 VF dependency queries, 80 VI contexts, 8 priorities, 10 flag classes, 81 collision classes, 7 publication queries plus malformed inputs. R2.1 both passed, R2.2 Linux passed/Windows pending at inspection; new CI pending. Existing F2 models unchanged. [R2 audit](../isa/r2-primary-audit.md#r23--dependency-publication-and-flag-classes).

## R2 integrated acceptance (2026-12-07)

Implementation 2ca8282, fixture correction d61a1b9. CI 47819118779 Linux/Windows both 75/75 CTest, historical comparisons and installed/embedded consumers. Verified inner git archive SHA, GCC 14.2 Release focused 8/8; ee-elf SHA-256 identical to R1/R3/R4. [R2 acceptance](r2-vu-acceptance.md) records scope, archive identity, exact hashes and residual evidence. No fresh retail or physical hardware execution.

## R5.1 independent reported multiplier cases (2026-12-07)

Separately reported retail SCPH-90K results with inspected console-output image: two distinct raw operand/result pairs sufficiently specified, mathematical 1/2 and source-observed primitive 2/2, local GCC 14.2 Release standalone fixture against exact R2 headers. Full seven-case reporter results not independently replayed. New CTest pending. [R5 numerical audit](r5-numerical-audit.md) records provenance, identity and exact results; no new physical execution or duplicate corpus count.

## R5.2 preliminary pinned peer-source comparison (2026-12-07)

Native Release probe vs 77 PS2Float static expected rows obtained by pinned connector source, normalized local transfer: mathematical 66/77, source-observed 76/77. One source-observed ADD cancellation-underflow disagreement retained exactly. New script verifies exact peer Git source identity, normalized row hash, full difference set and malformed input; full CI comparison pending. Peer expectations are not counted as physical observations. See [R5 numerical audit](r5-numerical-audit.md).

## R5 scoped acceptance (2026-12-07)

R5.1 f35ef66 CI 47820488910 Linux/Windows passed. R5.2 8e7fe10 CI 47821176636 Linux job 146635780085 passed 77/77 CTest, exact pinned PS2Float source comparison 66/77 mathematical and 76/77 source-observed with twelve differing rows preserved, plus installed/relocated and embedded consumers; Windows still running at acceptance inspection. Rust ADD/SUB fixture source explicitly cites ps2autotests adaptation; not independent evidence. R5.3 [scoped acceptance](r5-numerical-audit.md) records residual dispositions for FMAC, FDIV, EFU, conversion, ACC, flags and COP1; no physical run, no changed reference implementation, no retail rerun, no historical double counting. R1–R5 accepted within their scopes.

Final R5.2 Windows CI verification (2026-12-07): job 146635779663 in run 47821176636 completed successfully; log confirms 77/77 CTest, the same 66/77 mathematical and 76/77 source-observed pinned peer expectations and exact cancellation-underflow difference, plus both package consumer modes. Both platforms now verified; no outstanding required validation. Documentation-only closeout, no new physical run or private retail execution.

## G4.1 VCL scheduling comparison (2026-12-07)

Independent local-storage overlap query, 18,432 synthetic known-coordinate/mask/read-write cases plus wrap, aperture, unknown and invalid boundaries. Integrated CI pending. Peer source identities and limitations in [G4 audit](../analysis/phase-g-vcl.md); no physical observations or execution change.

## G6.1 initial MWo3 reader (2026-12-07)

Source-observed independent exact-length profile, raw name/BSS words, widened placement and malformed/boundary synthetic tests. CI pending. [G6.1 audit](../analysis/phase-g-ps2kit.md). No retail bytes, fabricated ELF or existing inspection changes.

## G5.1 GS repeated-capture comparison (2026-12-07)

Reported historical libgpu2 hardware counts remain separate from new synthetic raw comparison fixtures (256 one-word cases, 4 MiB extent, membership, order and invalid input). CI pending. G4.1/G6.1 exact tracked-source archive 16062500169 inner SHA 1c7d61717113636534d03d5b288c1a44e56f6e4a verified; GCC 14.2/Ninja Release focused local 2/2 and ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 identical to accepted baseline. G4.1 Linux library CI 47823559873 and structural 47823559962 passed; Windows running at inspection. G6.1 structural 47823896297 passed; library CI 47823898782 running. No private or physical run.

Phase G local/CI checkpoint: exact tracked-source artifact 16060762731 inner Git SHA 8cd23b815679a9931febd3fdf78095634ca3e1d9 verified; GCC 14.2/Ninja Release focused CTest 3/3 (GS capture comparison, VU memory overlap, MWo3), 0.04 s. G4.1 library CI 47823559873 both passed; G6.1 47823898782 Windows passed, Linux passed; G5.1 47824523745 Linux in_progress, Windows in_progress; structural CI 47823559962/47823896297/47824523868 passed. G6.1 ee-elf binary parity already confirmed; no shared ELF changes or new hardware/private retail run. G4.2 initial VCL object source review added; actual object interoperability pending.

G5.1 final library CI 47824523745 both platforms passed. G6.1 additive standalone MWo3 CLI, native serializer and exact JSON synthetic fixture implemented; integrated CI pending. No existing ELF inspection path changed.

## G4.2 VCL object interoperability (2026-12-07)

Independent synthetic ELF32 .vutext profile, seven raw pairs and three named symbols, existing native ELF/disassembly JSON interfaces. Separate pinned Go peer assembly/round-trip workflow; CI pending. G6.1 MWo3 CLI exact archive 16062756912 inner SHA d8b64501e0e646114efa6d00b428f07ff74d17a1 verified, GCC 14.2/Ninja Release focused CTest 2/2. No private inputs, physical observations or shared ELF/disassembly source changes.

G6.1 CLI final validation: both platforms CI 47825761075 passed (Linux 81/81), exact local 2/2 and unchanged ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. G4.2 actual pinned Go 1.26.11 workflow 47826509695 passed 7/7 raw pairs, 3/3 named symbols and round-trip parity; exact local synthetic also passed. Standard library CI 47826509823 pending inspection. G6.2 independent FDR-relative association fixture added, CI pending. No proprietary input or execution changes.

Phase G checkpoint: G4.2 standard library CI 47826509823 both passed and dedicated Go peer CI already passed. G6.2 exact archive 16062873842 inner SHA eddc7e711c495a0d70b8420dc7a2fead5e0ac169 verified; local GCC 14.2/Ninja Release CTest MDEBUG 2/2 (0.01 s); structural CI 47827332065 passed, library CI 47827332071 Linux passed, Windows in_progress. Initial G5.2 paraLLEl-GS source review corroborates combined-address depth XOR and indexed page stride; no numeric sweep or renderer changes yet.

G3 metadata-only private inspection (2026-12-07): four pinned ELF SHA-256 identities reverified, matching documented MW linker marker and platform string in all four .comment sections; no named debug section or MWo3 evidence in these ELF files. No discovery execution, compiler invocation, private code/address publication or source implementation change. [G3 audit](../analysis/phase-g-mwcc.md). G6.2 library CI 47827332071 Linux passed, Windows passed.

G3.1 neutral MWo header and opt-in CLI; synthetic 256 version-byte sweep and boundary/extent tests, existing strict CLI equality retained; CI pending. Pinned public build recipes confirm mixed toolchains and per-file optimisation configurations, not original SDBZ settings.

G3.1 exact source artifact 16064496632 inner SHA dba42a94e920d0d9ed4f7635a0ef798d30467f6c verified, GCC 14.2/Ninja Release 3/3 MWo native/CLI tests passed. G3.2 compiler marker classifier and bounded separate CLI fixtures implemented, CI pending. No existing ELF inspection or discovery changed.

G3.1 final CI 47830697366 Linux/Windows 84/84, both package consumer modes; G3.2 exact source archive 16064534549 SHA f073b57536fca19acdd8a709904ed0ddfd731426 verified, local GCC 14.2/Ninja Release 5/5 (1.97 s), CI 47831280035 Linux passed, Windows in_progress (Linux 86/86 and both consumers). Private metadata-only CLI replay 4/4 accepted SDBZ ELF SHA-256 identities, same two complete MW/PS2 markers and one unnamed WAX, no named debug/mdebug/main. Shared ee-elf source/include byte comparison unchanged; no new private discovery run, no proprietary report published. G3.3 preliminary pinned historical BFD/CCC DWARF1 review added; primary reconciliation pending.

G3.2 final Windows CI 47831280035 passed. G3.3 primary format text reviewed, independent bounded DWARF1 native/CLI fixtures added; CI pending. No shared ELF inspection change.

G3.3 exact archive 16065268687, inner SHA 04c53bff4a250f6d59637394fab1d0e272e06f8d verified, GCC 14.2/Ninja Release focused 4/4 (2.06 s). G3.4 optional DWARF1 reference and range observation native API/CLI fixture implemented; CI pending. No shared ee-elf source/header changes.

G3.5 original compiler-comparison C/C++ probes and explicit-tool provenance collector added, synthetic contract test pending CI. No proprietary compiler execution or source import.

G3.3 Linux/Windows CI 47832793156 passed 88/88, structural 47832793031 passed; G3.4 archive 16065901417 SHA b1f9efbec26481cffcd06d9eb535a6f25a65b97e verified, GCC 14.2/Ninja Release 5/5 (2.66 s), CI 47833264251 both passed 89/89 plus consumers. G3.5 archive 16066107093 SHA 4e6136bd9a10adfaa0f2d792cd7036cb0296d724 verified; synthetic collector contract passed with accepted ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. Clang 17 generic little-endian MIPS32 C90/C++98 control O0/O3: 6/6 compiled and inspected, all R5900 flag false. Structural CI 47834423629 passed, library CI 47834423910 Windows in_progress, Linux in_progress. No MWCC or retail execution, no shared inspection modifications. See G3 audit for exact tool identity and aggregate object counts.

G3.5 library CI 47834423910 both passed. G5.2 sparse GS storage footprint and exact/conservative overlap fixture (169 ordered format pairs plus boundaries) added, CI pending. No shared address/transfer/ELF source changed.

G5.2 exact archive 16067500418 inner SHA 82d069609bd665d93e03f6d4fa9762f14a3c5373, GCC 14.2/Ninja Release GS focused CTest 3/3 (0.15 s). Separate pinned actual paraLLEl-GS header comparison driver and workflow added; CI pending. No hardware result or shared address code changes.

G3.5 final CI 47834423910 both 90/90 and consumer modes. G5.2 exact archive 16067675839 SHA 200c544e2f8c6b783d7e22393c20756d8f5537b3 verified; native driver local self-control 1,223,680 rows. Dedicated actual paraLLEl-GS CI 47836471050 job 146688624964 completed successfully, pinned source verified and 1,223,680/1,223,680 exact normalized bit coordinates/widths across all 13 formats, zero discrepancies. Storage library CI 47835927763 Linux passed, Windows passed (Linux 91/91 and consumers); library CI 47836471072 Linux in_progress, Windows in_progress. No hardware or private gameplay runs or shared inspection/address changes.

G6.3 bounded MWo3 entry observations, native and actual CLI tests added. PC+4 jump region crossing and raw data provenance retained. CI pending; no existing ee-elf source changes or retail tests.

G6.3 exact source artifact 16067401773 inner SHA 931b4c53ddb52a6edef1165602153ca8083ad5b8 verified; GCC 14.2/Ninja Release focused CTest 5/5 (1.97 s). G7.1 bounded three-way raw checkpoint comparator and directed fixture added; CI pending. No shared inspection or production changes.

Final G5.2 library CI 47836471072 both passed. G6.3 library CI 47837557133 both passed, including actual overlay entry CLI and both package consumers. G7.1 exact source artifact 16068206650 inner SHA c24fee517b7de1d4ab923248029d14c102a294ef verified; GCC 14.2/Ninja Release checkpoint comparison 1/1 (0.01 s). CI 47838192644 Windows in_progress, Linux in_progress. No shared ELF/discovery changes, no new private or physical execution evidence.

G7.1 final CI 47838192644: Linux and Windows completed successfully. Existing exact-source local result 1/1. G2.1 documentation-only COP1 source comparison of four pinned peers; no new executable test, peer execution, shared ELF change or hardware recording. No private regression warranted.

G3.6 PS2 GDB 90-slot read-only wire payload decoder and synthetic malformed-input fixture added; CI pending. No prior ABI/interchange or shared ELF changes. No actual peer session.

G3.6 exact archive 16067249213 inner SHA 93af7f9fb028b0ba34509d7cad6d2a2513532c30 verified; GCC 14.2/Ninja Release strict target, focused CTest 1/1 passed (0.01 s). Library CI 47840637837 Linux/Windows in_progress. No private regression required for this additive header and test.

G3.6 final CI 47840637837 passed Linux and Windows. G3.7 bounded short-loop shape query and G4.3 simulator source review added; focused synthetic fixture/CI pending. No physical, actual GAS or simulator execution evidence, no shared ELF changes.

G3.7 exact archive 16071080406 inner SHA 4a26527d0134be6dbbb564c810007ea7b71697a7 verified; corrected strict GCC 14.2/Ninja Release target, focused CTest 1/1 passed (0.00 s). Fixture correction: 0xffffffff is valid SD, use SYSCALL for explicit exception boundary. Structural CI 47842537797 passed; corrected library CI 47842692230 both platforms in progress. No shared ELF/discovery change or private regression.

G3.7 corrected Linux CI 47842692230 passed; Windows in progress. Original CI 47842538113 both failed with superseded fixture. Exact archive 16071080406 reverified, GCC 14.2/Ninja Release GDB and short-loop tests 2/2 (0.01 s). G4.4 actual VCL simulator workflow added; peer execution pending. No shared inspection changes.

G3.7 corrected Windows passed, CI 47842692230 both passed. G4.4 exact archive 16070971371 SHA d789a994484373ca14fdb38bfe4f382bceff655c verified, native GCC 14.2 strict probe/control passed locally. Actual pinned VCL CI 47843772596 passed 19/19 completed cases, 60/60 vector words, 30 expected raw field differences (12 MAC,12 FMAC STATUS,3 Q,3 FDIV STATUS); standard CI 47843772552 pending at inspection. G6.4 source review and optional wider pointer-family query/fixture added; CI pending. No shared ELF inspection changes or private regression.

G4.4 final standard CI 47843772552 passed Linux and Windows. G6.4 exact archive 16072030142 inner SHA 7931e1120885cd286a2a0d2543f50c5021f45f03 verified; GCC 14.2/Ninja Release strict target and focused CTest 1/1 passed (0.01 s). Library CI 47844495981 Linux in_progress, Windows in_progress. No shared inspection changes, actual peer discovery execution or private regression.

G6.4 final library CI 47844495981 both passed. Owner temporarily deferred Windows routine CI; Linux-only configuration 47845221327 passed. G3.8 source audit and additive DVP shadow fill observation/fixture added; Linux CI pending. No shared inspection changes, private or hardware execution.

G3.8 exact archive 16071514212 inner SHA 0f723314722a25b13a3977b17368b28f4ef8d792 verified; GCC 14.2/Ninja Release strict DVP and shadow fill tests 2/2 passed (0.01 s). Linux-only CI 47846387318 in progress. Windows deferred by owner. No shared ELF/discovery changes, private regression or external peer execution.

G3.8 Linux CI 47846387318 passed; Windows deferred. G2.2 GIF source audit and optional primary PRE event planner added; Linux CI pending. No shared ELF/discovery or physical execution changes.

G2.2 exact tracked archive 16071718719 inner SHA 0d0125c8d27e9c48e5d31c94bb855966bfb23284 verified; GCC 14.2/Ninja Release strict PRE and existing stream tests built, CTest 2/2 passed (0.01 s). Structural CI 47847786596 passed; Linux library CI 47847786701 in progress. Windows deferred. Existing legacy GIF candidate unchanged; no shared ELF/discovery or peer execution.

G2.2 final Linux library CI 47847786701 passed. G5.3 ordered dependency source audit and independent query/fixture added; Linux CI pending, Windows deferred. No shared ELF/discovery or physical execution changes.

G5.3 initial exact archive 16072354677 verified and standalone compilation caught missing <expected> include. Corrected archive 16073480485 inner SHA 98ae246e0581cd515c4e1fcae2ab224d5fdc6f3e verified; GCC 14.2/Ninja Release strict GS builds, focused CTest 5/5 (0.08 s). Structural CI 47848930146 passed; original library CI 47848930136 failure (superseded); corrected Linux CI 47849137508 in_progress. Windows deferred. No private regression or peer renderer execution.

G5.3 corrected Linux CI 47849137508 passed. G2.3 DMA terminal/IRQ source audit and independent pending-cause comparison/fixture added, Linux CI and exact-source local test pending. Windows deferred; no shared inspection changes.

G2.3 exact archive 16072898193 inner SHA 217bac4f5c7a9b4ede71fdaffd3c0684b72ea8d1 verified, GCC 14.2/Ninja Release focused CTest 1/1 passed (0.00 s), Linux CI 47850143855 passed. G7.2 five HardwareTests reports reviewed; three-domain projection fixture added, Linux CI/local validation pending. Windows deferred; no newly acquired console results or shared ELF changes.

G7.2 original exact archive 16073161985 verified, strict build exposed fixture field-name and redundant constexpr pointer check; corrected archive 16072792644 inner SHA 2c2d9ffd9476ff6d8affaec2b7be526ef1286df1 verified, GCC 14.2/Ninja Release strict hardware report and DMA comparison tests 2/2 passed (0.01 s). Structural CI 47850902705 passed; original library CI 47850902620 failure (superseded), corrected Linux CI 47851132254 in_progress. Windows deferred. No newly acquired physical results or shared inspection changes.

G7.2 final corrected Linux library CI 47851132254 passed 102/102 CTest, interchange and synthetic discovery checks, installed/relocated and embedded consumers. Exact focused local 2/2 remains valid for implementation 2c2d9ff. All scoped G1–G7 batches validated, G8 final acceptance pending. Documentation review only; no new code, physical runs or private input replay.

G8 final acceptance: implementation/consumer revision 75c73f2a4d9776bcd1499adb3450615ad666a908; Linux library CI 47853876465 job 146749468499 completed 102/102, all subsequent interchange/numerical/discovery checks and both extended consumer modes. Exact archives 16072792644 and 16075506851 verified; local GCC 14.2/Ninja Release ee-elf both SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. Local 24/24 standalone installed headers, 2/2 consumer modes and 5/5 new CLI interchange tests passed. No fresh private replay required; Windows deferred, no new physical evidence. [Phase G acceptance](phase-g-acceptance.md) records all eight scoped stages and residuals.

Phase H owner-authorised after G acceptance: 20 distinct GitHub source pins, initial H1 document identity and H3 Rabbitizer source screen. [Phase H index](../analysis/phase-h-source-audit.md). No new native implementation, actual peer execution, rendered primary PDF verification or private regression in this documentation/inventory batch.

H2.1 verified LLVM PR 176666 merged revision f4b593a792a61a53068f43b83854b39e304c03f9 and additional ps2max32/llvm pin (21 total Phase H projects); source-only soft-float, atomic lowering, short-loop and negative assembler test scope review. No actual toolchain execution, native model change, shared inspection change or private regression.

H3.2 actual pinned Rabbitizer CI 47857867489 job 146763650091 passed, 387/387 EE identities, 11981 unique words, 2648 retained differences. Exact archive 16077127209 inner SHA 36a49241f09ba3d4d2b03614dd9980b04506b1ee verified; local strict native generator and comparator reproduced CI native TSV/report byte-for-byte from peer output artifact 16076187280. No local peer build, hardware or private regression. Linux library CI 47857867890 success; Windows deferred. [Decoder audit](../analysis/phase-h-decoders.md) records raw counts, hashes, triage and missing contextual scope.

H3.3 implementation 172aae46cbbe4b8a3f051cfcf2f7eaa44188f9b7: [Rabbitizer CI 47859552434](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47859552434) passed original + contextual streams, 3/3 synthetic comparator tests; 387/387 identities, 11981 words, 2924 retained contextual observations; original counts unchanged. [Linux library CI 47859552398](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47859552398) passed. Exact archive 16078380303 inner SHA verified, local GCC 14.2 strict native compilation and 3/3 synthetic tests passed, both native streams and contextual report reproduced byte-for-byte using peer artifact 16077781411. [Decoder audit](../analysis/phase-h-decoders.md) records hashes and detailed findings. Windows deferred, no local peer build, shared inspection changes, private replay or new hardware evidence.

H2.2 source review of later c8583461439e7c1fcd32798b99a2d8c75a74b277: scoped lowering/ABI/scheduling review, exact file identities and fixture expectations recorded in [LLVM audit](../analysis/phase-h-llvm.md). Local clang 17 capability probe rejected r5900; no actual R5900 object fixture or hardware test. No reference model change.

H3.4 implementation d7eed199dfb785d893f38f49906dc38b3e8a0a92: [actual peer CI 47861212443](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47861212443) passed 37019 selected words; 12416/12416 matches within reviewed field subset, 24576 outside-VI differences, 27 invalid fixed-field controls. Original H3.2/H3.3 counts unchanged. Exact archive 16078321381 inner SHA verified; local GCC 14.2 strict C++23 native generator and Python comparator reproduced native TSV and report byte-for-byte against peer artifact 16078122777. [Library CI 47861212507](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47861212507) passed. [Decoder audit](../analysis/phase-h-decoders.md) records hashes and policy/field distinctions. Windows deferred; no new hardware/private evidence.

H2.3 implementation 03c582969a27ea56bb242e383e38c85acf3a1451: exact archive 16079076421 verified; local strict native object inspector build, generic MIPS N32 control and malformed-object rejection passed, Python compile/summary passed. Generic output is not R5900 evidence. [Optional pinned compiler CI 47862223464](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47862223464) and [library CI 47862223424](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47862223424) active at handover. [LLVM audit](../analysis/phase-h-llvm.md) records the independent fixture pipeline and release-target distinction. No actual pinned R5900 object results claimed yet.

H2.3 library CI 47862223424 passed. Optional toolchain CI 47862223464 failed before LLVM compilation at missing libc common utilities; sparse checkout corrected based on pinned CMake requirements. Actual compiler gate remains pending, not accepted.

H4.1 initial API 381fcbc335d4e5fc0a0180e6a1541cf606cb1f21: exact archive 16078759046 inner SHA verified; GCC 14.2 strict C++23 directed tests passed; [Linux CI 47864482229](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47864482229) passed. CLI and stricter range checks at afad7eb2ea0c913116aaafeba70d9a79a124c2cb: exact archive 16080071324 verified; native tests passed, standalone CLI compilation initially exposed missing iomanip include, locally corrected and both native + independent Python JSON tests passed. Correction committed with this documentation; corrected exact-source CI pending, not accepted yet. [H4 audit](../analysis/phase-h-static-analysis.md). Shared ee-elf code unchanged; no private replay required. Windows deferred. Optional corrected LLVM compiler build 47862982313 active at inspection.

H4.1 corrected Linux CI 47865281785 passed at bbeb039064a3d76b91a0e9bd2b6ffe4f7571504d. H4.2 symbol-range implementation 6fb151917e07686e3e2f0550833aaf19b33200ee: [Linux CI 47866642622](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47866642622) passed, exact archive 16081506833 verified and strict local symbol/CLI tests passed. H4.2 overlay implementation 73a0bed410264df0dbcafc97e1dd869cf6b0547d: exact archive 16080743243 verified, GCC 14.2 strict native focused 3/3 and independent JSON CLI 4/4 passed, including unchanged modes. [Combined Linux CI 47867147265](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47867147265) active at inspection. [H4 audit](../analysis/phase-h-static-analysis.md) records scope and limits. Optional LLVM R5900 compiler run 47862982313 still building. Windows deferred, shared ee-elf path unchanged, no private/hardware replay.
