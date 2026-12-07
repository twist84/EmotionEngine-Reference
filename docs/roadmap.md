# Research roadmap

This roadmap is independent of the runtime migration. Do not replace production logic merely because another implementation differs.

| Stage | Work | Acceptance |
| --- | --- | --- |
| R0 | Source catalogue and evidence schema | Pinned source references, explicit rights and claim status |
| R1 | R5900 ISA and COP0/1/2 inventories | Encoding maps, operand types, reserved encodings, exhaustive selector tests |
| R2 | VU0/VU1 micro-mode ISA | Upper/lower decode, control bits, branch and address units, VU-specific availability |
| R3 | ELF/IRX/ERX and DVP formats | Field layouts, GP, relocations, synthetic valid/malformed samples |
| R4 | EE hardware interfaces | Register maps, masks, access widths, DMA/VIF/GIF/IPU/SIF/IRQ semantics |
| R5 | Behavioural evidence | Existing hardware tests indexed, independent differential fixtures, limitations |
| R6 | Static analysis | CFG, jump tables, function pointers, shared ownership and VU upload discovery |
| R7 | Consumer interfaces | Versioned data and optional generated C++/JSON/IDA adapters; no mandatory IDA dependency |

## Initial priority

Start with COP2 encoding metadata and MIPS ELF format facts, then use the existing VIF parser and VU execution evidence to design static microprogram discovery.

For VU discovery, compare DVP sections (if present), VIF MPG packets, DMA chain traversal, runtime upload records and code hashes. Keep VU0/VU1 address spaces distinct; model writes, overwrite order, wrap and program identity. File offsets and micro-memory addresses are not interchangeable. Dynamic uploads remain supported and static candidates require validation.

For function discovery, index the [existing overhaul](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/blob/62b273f900c841460d09d9957284ef0d2cf19728/docs/ee-discovery-overhaul.md). Preserve ownership, delay slots, real runtime targets and fallback. Record accepted and rejected patterns without publishing retail executable contents.

## Non-goals for the foundation

No source copying, emulator rewrite, production dependency, licence selection, game-specific patch catalogue or upstream submission. No claim of complete hardware accuracy.

## Consolidation checkpoint (2026-12-06)

R0 foundation and provenance established. R1/R2 source-observation selector inventories are present; primary-spec verification and semantics remain open. R3 Sony type constants and format audit recorded, exact module layouts/relocation corpus incomplete. R4 MMIO address and VIF command inventories recorded; fields, access semantics and hardware validation open. R5 historical evidence indexed, not rerun. R6 initial discovery requirements consolidated; no production integration. R7 versioned observation data only; no consumer dependency or normative code generation. See the [discrepancy ledger](discrepancies.md).

## Operand and layout checkpoint

R1 now includes 120 COP2 operand descriptions with effect hints; R2 includes 27 VI/control index labels; R3 includes eight serialized structure layouts; R4 includes 19 bitfield layouts (113 fields). All remain source observations; the next independent step is primary-spec validation, not code generation. Automated structural validation is defined separately from hardware tests.

## Leaf selector checkpoint

R1/R2 now have 267 non-macro R5900 and 164 VU micro leaf descriptions, in addition to 120 COP2 macro leaves. Pairwise mask checks and directed synthetic selectors guard these observations. The first two structural CI runs passed (47639820502 and 47640142168). Primary specification verification, full semantics and hardware access rules remain open.

## Writeback and dependency checkpoint

Added 128 selected GPR writeback records, 61 packed lane descriptions, ten offline EE timing categories and 13 VU model observations. HI/LO banks, complete operand dependencies, physical timing and primary-spec verification remain open. No production consumer changes.

## Device stream checkpoint

Added source-chain tags and channel identities, the VIF UNPACK selector/payload model, GIF packet formats and 29 MMIO write observations. Full hardware access semantics, stall/IRQ timing, VIF V3 fourth-component behaviour and remaining IPU/SIF/GS/timer coverage are outstanding. Standalone tools remain separate from production consumers.

## Standalone tooling checkpoint

The initial reference implementation now includes generated C++23 selectors
and operands, structured metadata, disassembly, ELF/IRX/ERX inspection,
device packet inspection, bounded flat DMA capture traversal and static
contiguous VIF MPG reconstruction. R7 has a relocatable CMake package,
independent consumer builds, versioned JSON disassembly, batch JSON Lines
and an optional read-only IDAPython bridge tested with synthetic byte
providers. These are reference tools, not production integrations.
R0–R7 research goals are not all complete: primary manuals and console
validation, reserved fields, VU timing/availability, ERX libraries and
DVP payloads, real module/stream verification, per-launch VU snapshots,
function ownership and dynamic discovery evidence remain open. No external
submissions or licence decisions have been made.

## Current implementation checkpoint

| Stage | Implemented and structurally tested | Outstanding evidence / work |
| --- | --- | --- |
| R0 | Pinned source catalogue, comparison datasets, discrepancy ledger | Primary-document rights and provenance audit |
| R1 | 267 R5900 and 120 COP2 leaves, typed operands, support rules, GPR/MMI/HI-LO metadata | Full semantics, reserved encodings, primary verification |
| R2 | 164 micro leaves, sparse MPG launch images, VUTR v3 reader, bounded VU flow | Runtime identity/launch confirmation, timing, unit-specific legality |
| R3 | ELF32, IRX library candidates, Sony chains, mdebug, DVP linked payloads and explicit placement | Real module/overlay corpus, ERX-specific formats and relocations |
| R4 | 194 SDK addresses, device packet/stream decoders, GS/IPU/SIF/timer metadata | Hardware access behaviour, ordering, timing, unresolved MMIO labels |
| R5 | Historical test evidence and synthetic parser/analysis tests | New independent hardware and semantic differential tests |
| R6 | ELF entry/symbol/call hints, CCC bundle, EE/VU bounded flow and GP candidates | Jump tables, dynamic evidence, shared ownership and complete CFG |
| R7 | Relocatable C++23 package, read-only IDA bridge, versioned disassembly/discovery JSON | Complete structured device/ELF interchange and live integration validation |

All implemented entries are scoped reference features, not completion
of the full stage or hardware correctness. Synthetic testing and
cross-platform CI are distinct from console measurements. Current
priority is structured hardware/ELF exchange and independently
reproducible discrepancy reports; no production dependency or external
submission is authorized by this checkpoint alone.

## Implementation priority queue

This queue expands the current implementation checkpoint into independently testable batches. Phase A is the immediate priority at the 2026-12-06 implementation baseline. Update the queue as work lands; live code and tests determine completion.

### Phase A — Structured hardware interchange

- [x] DMA tags and bounded chains; VIF commands and streams; GIF tags and streams (native serializers and CLI JSON/JSONL; Linux/Windows CI passed at 9ca21db8).
- [x] GS register fields; MMIO identities and observed access policies; IPU commands; SIF headers; timer modes; generic register layouts (Linux/Windows CI passed at 9ca21db8).
- [x] MPG launch observations and VUTR snapshot summaries (Linux/Windows CI passed at a9c6f1f9).

Use reusable native serializers, preserve existing human-readable commands, and document the versioned JSON in [interchange.md](interchange.md). Retain raw words, source offsets, units, evidence status and unknown values. Exchange 64/128-bit values losslessly (e.g. documented hexadecimal strings). Add tests parsing actual CLI JSON, checking exact values and malformed inputs. Avoid an unnecessary JSON dependency.

### Phase B — Structured ELF interchange

- [x] ELF header, program/section headers, symbols, relocations and REGINFO (Linux/Windows CI passed at e4327aeb).
- [x] Sony module metadata, IRX imports/exports and Sony relocation-chain observations (Linux/Windows CI passed at bfca2410).
- [x] MDEBUG records and DVP overlay descriptors/mappings (Linux/Windows CI passed at f241e5cd).

Preserve arbitrary name bytes losslessly; distinguish ordinary ELF relocation semantics from Sony raw fields. Keep bounded output and explicit unresolved states. Preserve existing discovery, GP and DVP JSON modes.

### Phase C — Jump-table discovery

- [x] Explicit absolute and signed-relative pointer tables; GP/LUI/LUI-ADDIU guarded indexed-load patterns and same-base relative dispatch; bounded automatic executable-section scanning.
- [x] Bounds-check, indexed load and JR/JALR evidence; scoped ordinary R_MIPS_32 correlations and separate raw observations of other nonzero relocation types, preserving RELA addends.
- [x] Independent code/data evidence: segment flags, target words and selector status, consistent/conflicting sections, file-backed non-executable targets and restricted path-like byte hints.

Implementation complete within the scoped reference acceptance boundary;
final cross-platform CI passed at 2b2b8c36 (47659911466).
Validate unique mappings and individual targets; preserve exact source
instructions and all independent evidence. Do not accept aligned pointers
as proven code, classify assets definitively, infer ownership, select GP,
apply relocations or integrate into production. Broader idioms and retail
validation remain research work, not requirements for this bounded phase.
See [discovery](analysis/discovery.md#phase-c-acceptance-boundary) and
[interchange](interchange.md).

### Phase D — Static discovery interchange

- [x] Consolidated entry, flow, GP, switch, DVP, MPG and VUTR observations in a separate version-1 evidence envelope; legacy interfaces preserved.
- [x] Exact input SHA-256, canonical sparse VU identities, explicit caller placement, independent source scopes and ordinary/delay observations.
- [x] Independent unresolved/conflicting evidence, recorded VUTR and normalized EE transfer input, shared-body graph-overlap observations and standalone envelope/reference validator.

Scoped implementation complete; final Linux/Windows CI passed at 8797bd16 (47661218579). No
runtime-image pairing or actual function ownership is inferred. Normalized
EE transfer input is not a production log adapter; live integration and
retail/hardware validation remain outside this phase. Original native
record semantics remain governed by their individual contracts.

### Phase E — Reproducible upstream discrepancy reports (local only)

- [x] Ghidra BC0TL mnemonic (EE-018), TLBR PageMask helper (EE-019), MMI mnemonic (EE-017, now primary-confirmed), VU register storage ordering (EE-022): [local reports](reports/ghidra-selectors-and-registers.md).
- [x] Conservative unaligned pairing criteria (EE-020), vutrace final-word boundary (EE-016), IDA SDK Sony type coverage (EE-002): [local reports and synthetic fixtures](reports/unaligned-and-formats.md). Other ledger entries retain their own open evidence requirements.

The seven named report packets and native fixture checks passed CI at 59463f6f (47661905201, 47661905296). Completion of the report-writing phase is not closure of individual discrepancies.

Each report: pinned revision, file and line references, minimal synthetic reproduction when possible, expected/observed behaviour, evidence strength, limitations and justified correction. Do not revive the withdrawn BC2 delay-slot ordering claim or present unverified findings as bugs. Do not submit externally without approval.

### Phase F — Reference completeness

Track completed **bounded** deliverables separately from residual research. A checked item confirms its stated scope only; it does not imply complete architectural or hardware accuracy. Evidence and limitations are in the [primary audit](isa/primary-manual-audit.md), [validation ledger](validation/index.md) and [discrepancy ledger](discrepancies.md).

#### F1 — EE encodings and COP0/COP1

- [x] 42 source-pinned fixed-field observations, 17 selected primary-manual patterns, signed IADDI/VIADDI immediate checks and mutation fixtures (validated through d47b30aa).
- [x] COP0 scoped direct-write observations, TLB field layouts, page-size/cache/global and scratchpad configuration queries (f8b20414).
- [x] COP0 interrupt gating, effective mode, EI/DI, exception vector classes, level-1 restart and ERET (bafc4271).
- [x] COP1 FCR access observations, specified readback, CVT.W.S saturation and DIV.S zero-divisor subset (d47b30aa).
- [x] COP0 recognized address-fault and NMI state projections (ea100ede, CI 47667347453).
- [x] **Extended EE/COP0/COP1 reference.** Scoped acceptance at c1e33b3; [F1 consolidated evidence and residual audit](isa/f1-reference-acceptance.md). Selected TLB, translation, recognized exceptions, COP0 transfers/register writes, breakpoint/counter projections, encoded COP1 numerical and flag candidates, ACC overflow-history candidate and 267-leaf scalar bit accounting (60 primary pattern rows plus specialized transfer fields). Integrated CI 47700582800 Linux passed; Windows pending at acceptance. Remaining physical timing, numerical accuracy and independent primary encoding coverage are explicitly unresolved.

#### F2 — COP2 and VU

Retain the original two top-level Phase F deliverables. F2.01 is the first;
F2.02–F2.17 subdivide the second. Substep completion measures scoped
acceptance, not engineering effort or hardware accuracy. Current count:
**17/17 (100%)**.

- [x] **F2.01 — Initial unit constraints and dependency observations.** Selected unit/context constraints, 18 dispatch observations, VF lane projections, interlock/write priority and FMAC/DIV spacing (cd3f9d04).
- [x] **F2 extended reference completeness (F2.02–F2.17).** Scoped acceptance complete; [consolidated evidence and residual audit](isa/vu-reference-acceptance.md). All 17 milestones accepted without a general silicon accuracy or production-runtime claim.
  - [x] **F2.02 — COP2 control-register and macro hazard projections.** Scoped E-delay/fixed fields, macro hazards, Q wait, EFU final-stage release, VU0 transfer gates, control access/read masks, FBRST and CMSAR address units (ff8a4a1e, abab621e, 14cee396; CI 47668155226/47668676975/47669166265). Full encoding and physical transfers remain separate.
  - [x] **F2.03 — Register, integer, RNG and flag primitives.** VI arithmetic, masked VF writes, flag projections, CLIP/R state, fixed conversions and 445 historical VU outcomes (2937a364, 0a60848f; CI 47674532590/47674688817/47674688799).
  - [x] **F2.04 — Shared VF/VI/Q/P pipeline and decoded dependencies.** Lane readiness, VI memory hazards, register priority, common T-stage clock, delayed VF/VI publication and transactional evaluator (6b0c5c3; CI 47677524254). Physical conflicts remain F2.12.
  - [x] **F2.05 — Bounded microinstruction execution and branch delays.** Raw-word local memory, IALU, transfer, branch/delay cursor and literal I composition with unsupported-context rejection (7a2054bd; CI 47677748171).
  - [x] **F2.06 — Integrated FMAC, ACC, conversions and flags.** Upper families, outer products, rounded ACC forwarding, conversions, delayed MAC/STATUS/CLIP and twelve lower flag operations (543e0dc; CI 47678461793). Numerical and flag-conflict accuracy remains open.
  - [x] **F2.07 — FDIV historical sequence validation.** Q scheduling and 27 reconstructed raw-pair scenarios, 321 vectors/1284 lane words exactly matching pinned historical results on Linux and Windows (10168389, 3e64c02; CI 47675199237/47678844272). Prepared setup values; not physical cycle measurements.
  - [x] **F2.08 — EFU arithmetic and P-pipeline validation.** Thirteen candidates, P overlap/WAITP and encoded early/late MFP. Standalone source-derived and integrated probes match the same 208/208 historical words on both platforms, zero nominal-latency differences (9ec63b22, 27f914d, 12877868; CI 47675410908/47677002854/47678967930). Retain mathematical baseline 141/208; no double counting.
  - [x] **F2.09 — Integrated RNG and VIF input instructions.** RINIT/RGET/RNEXT/RXOR, explicit TOP/ITOP snapshots, absent-input rejection and 17 additional fixed-field checks (943ab88; CI 47678631009).
  - [x] **F2.10 — Memory publication, wrapping and apertures.** Canonical regions, opt-in source-observed wrap, delayed masked store publication, ordered micro memory view, explicit stopped-unit aperture transfers, exhaustive 16-bit address and malformed queue/boundary fixtures (f5466fe, 0e81d22, 76bddae, c9d4fc4, 405d1ec; combined CI 47680808354 passed Linux/Windows). Physical LSU forwarding, VI0 predecrement differences, noncanonical aperture aliases, asynchronous aperture publication and control-write side effects remain documented model limits or F2.12/F2.16 evidence tasks.
  - [x] **F2.11 — XGKICK and PATH1 request integration.** Bounded exact packet capture, prior-store visibility, identity and explicit publication/cancellation implemented; primary p.52 successor hold modeled (a338daa, 2a2d3058, 93792391; CI 47681097437 passed Linux/Windows). Acceptance: VU1-only legality, conflicting requests, wrap/packet boundary and deferred publication fixtures. Global GIF arbitration remains F3.
  - [x] **F2.12 — Physical register writeback and COP2 transfers.** Forwarded/physical VI and rounded ACC, raw CFC2/CTC2/QMFC2/QMTC2, explicit completion/M-release, macro register-number hazards, control projections, nominal successor stalls and coincident S-stage priority (20bc0829, bff2989, aeeed99; combined CI 47681858187 passed Linux/Windows). Unestablished load/younger-write WAW and asynchronous collisions rejected; M polarity and hardware timing explicitly unresolved.
  - [x] **F2.13 — Complete macro/micro encoding audit.** All 288 tracked fixed patterns, disjoint bit accounting, VF/VI/mask/component/immediate fixtures, unit and control projections, [family matrix](isa/vu-encoding-audit.md) and explicit residuals (78d4efc; CI 47685108626 passed Linux/Windows). No general hardware legality claim.
  - [x] **F2.14 — FMAC, FDIV and hidden ACC numerical precision.** Scoped numerical reference acceptance: exact historical TriAce and EFU source-model matches, unchanged mathematical discrepancies, independent conversion/FDIV boundary oracles and 60,928 synthetic model comparisons with 15,147 unequal words (a4e10b6, CI 47687082981 both platforms). [Residual probe matrix](isa/vu-numerical-audit.md) preserves arbitrary-mantissa, signed-zero and hidden ACC uncertainty; not a complete physical arithmetic model.
  - [x] **F2.15 — Flag timing and simultaneous-write conflicts.** Scoped acceptance: historical CLIP/FCGET 28/28 (02dcb68); adjacent/same-cycle retirement, operand/resource stalls, product/final contributions and transactional FMAC/FSSET rejection in both APIs (304fc65; CI 47688470995 passed both platforms). [Flag timing audit](isa/vu-flag-audit.md) records provisional FDIV/FSSET order and minimal hardware probes. No physical precedence claim.
  - [x] **F2.16 — Remaining microprogram and debug controls.** Audit I/E/M/D/T, delay/branch placement, debug/interrupt gates, boundary behaviour and outstanding-operation retirement. Initial rendered manual review and independent debug gate/stop query, plus FDIV/EFU post-E retirement fixtures (76bfa1b; CI 47688799024 passed both platforms). Explicit bounded raw debug context and primary VU0 M release latch (c5008ee), boundary and delay-state validation, post-E store and M/COP2 integration fixtures, [control audit](isa/vu-control-audit.md); combined CI 47689549455 at c6c7217 passed Linux/Windows. Scoped acceptance: bounded context-aware projections, transactional rejection and explicit residual probes.
  - [x] **F2.17 — Integrated validation and residual evidence audit.** All 164 micro leaves exercised, 311 accepted/17 unit-rejected cases, MAX/MAXx correction, 64/64 CTest, pinned comparisons and installed/embedded consumers on both platforms (c2d5a05; CI 47689768941). Consolidated [acceptance audit](isa/vu-reference-acceptance.md) records unsupported and residual hardware evidence explicitly, without double counting historical results.

#### F3 — Formats and devices

- [x] ERX range correlation and DVP_27_S4 field projection; GS 13 page-local permutations and logical host payload sizing (60827c44).
- [x] IPU fixed-input/completion gate and SIF mailbox/reboot projections; INTC/DMAC latch and pending-line projections, deferred VIF1 publication (CI 47664128170/47664278470).
- [x] VIF V3 source-model W candidates and mask/mode lane projection (CI 47664888315).
- [x] **Extended formats and device reference.** Scoped acceptance complete at ad0ebbe; [F3 consolidated evidence and residual audit](hardware/f3-reference-acceptance.md). ERX ordinal candidates/MHI16, GS addressing and transfer models, VIF local commands/transport, DMA chain publication, GIF path candidates, IPU fixed stream/codec primitives and SIF RPC candidates. Integrated CI 47696336762 passed Linux and Windows, including installed/embedded package consumers. Full loader, physical device arbitration/timing and complete IPU codec accuracy remain explicitly unresolved, not claimed by this deliverable.

#### F4 — Evidence and closure

- [x] Complete pinned ps2autotests expected-file inventory: 78 source/executable/transcript identities, structural validation (21513597, CI 47667005652).
- [x] Independent historical differential spot checks: 320 MMI tuples, 21 explicit CVT.W.S pairs, 92 explicit COP1 comparisons and 336 VIF STMOD words; not new hardware tests.
- [x] Map corpus scope and limits: 47 relevant source scopes reviewed, 31 other cases deferred by domain; historical differential subsets expanded and independent offline checker retained; essential follow-up probe plan documented. Structural/checker CI 47672065596 passed; full hardware replays remain outside this deliverable.
- [x] **Consolidated completeness and residual evidence acceptance.** [Phase F audit](validation/phase-f-acceptance.md) consolidates F1/F2/F3 acceptance, reconciles all 78 historical transcript dispositions, retains exact known mismatches, and documents explicit residual probes. Historical inventory/234 object references and 1272/1273 independent values verified by Linux CI 47700978736; restored EE-001–029 ledger and stable-ID guard verified by Linux CI 47701222517 at 802e6a0. Phase F scoped acceptance: 16/16 original deliverables. Physical accuracy and the remaining research work are not closed by this milestone.

Prioritise useful, independently testable features over broad speculative implementation. R0–R7 remain research stages, not claims of full correctness.

## Deferred post-Phase-F discovery regression

Use the [private SDBZ USA retail regression baseline](analysis/sdbz-discovery-regression.md) after completing Phase F. Reproduce the empty-symbol/string-table parser defect and synthetic regression, then improve bounded function candidate and CFG discovery using call-return evidence, stack/leaf seeds, pointer and registration tables, embedded-data rejection, shared bodies/alternate entries and indirect/switch targets. Compare against the pinned archived production entry inventory without treating it as ground truth. Keep retail inputs private and reference logic independent; this is deferred work, not an additional Phase F acceptance item.


Post-F discovery checkpoint: empty table correction and stage 1 intraprocedural flow passed Linux and Windows (47701707605, 47701929648). Stage 2 initial opt-in frame/leaf patterns and synthetic negatives implemented, CI pending. Continue broader pattern validation, pointer/registration candidates, data discrimination, shared entries/thunks and indirect transfers; private staged metrics remain outstanding.

Stage 2 frame extension: bounded eight-word RA-save lookahead, distinct disjoint callee-saved stores and NOPs only. Synthetic positive and overlap/duplicate/arithmetic negatives; final validation pending.

Stage 2 Linux acceptance: 724ce06 and f2ea344 passed; extended Windows pending at inspection. Stage 3 initial pointer-slot/contiguous-run evidence implemented with provenance and bounds; structured registration rows, data discrimination and private metrics remain open. CI pending.

Stage 3 extension: fixed-stride registration-like pointer families (8–32 byte strides, at least three accepted slots and two distinct targets), distinct from contiguous arrays. Synthetic validation pending; no actual registration schema inferred. Stage 2 both platforms passed.

Stage 3 accepted cross-platform (47703343250, 47703500369). Combined stage 3/4 audit implementation merges independent source evidence and applies explicit non-destructive lexical/section data dispositions. CI pending. Historical reference-only classification and measured retail coverage remain stage 7 evidence tasks; next shared-body/alternate-entry/thunk evidence.

Stage 3 acceptance amended by owner: include explicit mixed WAX scan (SDBZ experiment reportedly 98.20% recovery, 8,123 unmatched additions). Mixed policy and audit modes implemented, CI pending. Stage 4 must assess credibility and preserve raw candidates; retail precision/coverage measurements remain staged private regression, not validated results.

Stage 4 refinement: bounded mixed pointer-only intraprocedural flow evidence with explicit return, unresolved, incomplete, node-limit and no-return classes; no automatic deletion or ownership claims. Synthetic validation pending. Actual precision and coverage against reported mixed-section experiment remain private regression tasks.

### Current post-F discovery acceptance

- [x] Stage 0 — empty linked symbol/string tables, cross-platform CI.
- [x] Stage 1 — opt-in intraprocedural continuation, cross-platform CI.
- [x] Stage 2 — bounded frame/leaf discovery, cross-platform CI.
- [x] Stage 3 — pointer/registration-like families including mixed WAX; cross-platform CI and owner-reported original SDBZ regression at c9afe5a.
- [x] Stage 4 — scoped non-destructive data/flow discrimination; 823 withheld and 2734 advisory review flags, no archived matches lost by either on pinned USA.
- [x] Stage 5 — scoped shared bodies, alternate entries and thunks; bounded ordinary/delay membership and unresolved object-dependent thunk preserved.
- [x] Stage 6 — bounded static object/table/assignment evidence and optional versioned runtime correlation implemented, cross-platform CI and exact-source pinned/cross-build validation accepted; authentic runtime targets and receiver identities remain unproven.
- [x] Stage 7 — pinned private seven-mode reproduction, full aggregate/residual metrics, consumer exporter and cross-build smoke checks.

**Scoped post-F discovery milestone accepted** at implementation baseline 884e46a. See [final discovery acceptance](validation/discovery-acceptance.md) and [retail regression history](analysis/sdbz-discovery-regression.md). Both latest CI runs passed Linux/Windows. Phase F remains 16/16. Further independent-image accuracy and runtime provenance are distinct research tasks, not a reason to force archived completeness. No production integration or proprietary uploads.

The subsequent notes are historical implementation checkpoints, not current pending tasks.

Stage 4 reason-specific diagnostics implemented; CI and private breakdown pending. No candidate-set change. Stage 5 follows.

Stage 5 initial implementation: independent bounded entry relationships, shared ordinary/delay coverage and structural short-jump thunk candidates. Native/CLI validation pending; no exclusive ownership or retail thunk reclassification yet.

Stage 4 diagnostic and Stage 5 initial CI passed both platforms. Stage 6 first batch adds static loaded-transfer observations and combines guarded absolute/relative switch evidence (CI pending). Correlation with entry/registration evidence and private metrics remain open; no runtime-value or function-boundary proof.

Stage 5/6 correlation implementation: linked-slot thunk evidence and unique indirect-target audit with exact absolute pointer-slot and array/family provenance. CI and retail regression pending. Additional mapped switch destinations are not presumed function entries.

Stage 5 scoped acceptance at fb285d8 (owner retail validation and cross-platform CI); stage 6 partial/deferred (7 zero linked slots, 8 absolute tables, 215 slots/81 destinations, no additional targets, object-dependent dispatch unresolved). Retained 23063/15320 matches unchanged. Proceed to stage 7 private comparison rather than expanding vtable recovery. Generic pinned regression runner and synthetic CI added; actual private run outstanding.

Stage 7 local reproduction achieved on pinned ELF/export and fb285d8 archive: all seven native modes successful, baseline exactly reproduced. Interleaved prologue extension recovers 124 more archived entries (98.99%, 157 missing), with 669 additional unmatched candidates and no previous retained loss. Native/CLI local tests passed; full CI pending. Continue residual analysis and candidate discrimination, avoiding arbitrary ground truth claims. Local regression at meaningful checkpoints per owner.

Full pinned Stage 7 runner locally reproduced the interleaved-frame checkpoint. Added independent selector-stop-only review profile (not an entry filter): 2412 candidates with zero archived matches, remaining hypothetical 21444/15444 (98.99% recovery, 72.02% agreement). Native retained 23856 unchanged. Continue generic residual investigation, not ground-truth-driven pruning.

Stage 7.3 local pinned regression: aligned argument-setup tail stubs recover 73 additional archived entries and six unmatched, 99.46% recovery (84 missing), no previous retained loss. Native/CLI and seven-mode local runner passed; full CI pending. No registration or ownership inference.

Stage 7.4 local regression: expanded bounded memory leaves at padded boundaries, 33 additional archived matches/165 unmatched, 99.67% recovery (51 missing), no earlier retained loss. Native/CLI and seven-mode local regression passed; cross-platform CI pending. Remaining precision and residuals open.

Stage 7.5 local regression: pre-allocation prefix and narrow saved-argument-base store recognition, 20 additional archived matches/120 unmatched, 99.80% recovery (31 missing), no earlier retained losses. Native/CLI and seven-mode local regression passed; full CI pending. No alias/ownership proof or automatic candidate pruning.

Stage 7.6 local regression: independently mapped bounded identifier-like lexical evidence, non-destructive incomplete pointer-only review. Combined selector/identifier profile flags 2556 candidates with no archived matches, alternative 21717/15570 (71.69% agreement at 99.80% recovery); native retained 24273 unchanged. Local native/CLI/runner tests passed; cross-platform CI pending. Residuals and review hypotheses remain explicit.

Stage 7.7 local pinned regression: mapped pointer-storage and structured-slot context, combined advisory review 2671/0 archived matches; remaining comparison 21602/15570 (72.08% agreement, 99.80% recovery). Native set unchanged. Independent-entry overlap reported separately (379 archived ordinary and one archived delay-entry observation); do not infer ownership or reject overlaps. Synthetic runner and seven-mode local regression passed; CI pending.

Stage 7.8 local pinned regression: stop reason subcounts and disjoint evidence categories; native candidates, coverage, review sets and all private residual addresses unchanged. 2059 unreviewed incomplete/5 archive matches; no additional filter. Local native/CLI and synthetic runner passed; CI pending. Prefer scoped acceptance and consumer-side policy/independent validation over forced full archive recovery.

Stage 7.9 local pinned regression: bounded small-scalar mapping observation and additional non-destructive review, 2734/0 combined; retained inventory and all original profiles/tiers unchanged. Local native/CLI/runner tests passed; CI pending. Prioritize archive-independent consumer integration and scoped acceptance, not increasingly speculative data heuristics.

Stage 7.10 consumer exporter now provides archive-independent, non-destructive review flags and tiers for all audit records. Local synthetic and pinned retail consumer/full regression passed, exact prior metrics and review address sets preserved. CI pending. Scoped retail acceptance reconciliation next; broader cross-image accuracy and runtime ownership remain unresolved.

Stage 6 dynamic continuation accepted at e714341 (2026-12-07); see [final discovery acceptance](validation/discovery-acceptance.md#stage-6-dynamic-continuation--final-acceptance-2026-12-07). Original and current seven-mode reports exactly equal except source revision, executable hash and timings; all twelve private residual sets equal. Stages 0–7 are now accepted within scope. Resume broader roadmap only at the next owner-authorized milestone; no production integration or proprietary uploads.

## Post-F residual architecture research — R3 ordinary relocation evidence

Owner authorized return to the roadmap after DOT acceptance (both CI platforms passed). Prior scoped milestones remain closed. Start independently testable ordinary ET_REL REL halfword association and modular field projection, then extend supported orphan/repeated-high conventions with pinned toolchain evidence, special _gp_disp and ordinary non-HI/LO relocations. Keep Sony chains separate; no general linker or loader, no production modifications. Initial adjacent-pair implementation and directed native/CLI tests added; CI pending. Other R1/R2/R4/R5 residual questions remain in their original acceptance audits.

R3 initial ordinary REL batch 3645fc3: exact tracked-source archive from CI 47785907933, ZIP commit comment verified, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests; native fixture, all 1,638,400 arithmetic comparisons, actual ELF inspection Python suite and eight selected ELF CTest checks passed locally. Tool SHA-256 6ecfef44bf5a83802835a4c28fe9a6d1d7be1a570bf709f378e77ea365c433ac. Linux CI 47785907933 passed; Windows pending at inspection. ET_REL only; adjacent same-symbol pairs, orphan/unmatched/invalid/GP-special observations. No retail regression needed for this isolated ET_REL-only mode; no existing discovery changes. Next investigate orphan/repeated-high conventions against primary and pinned toolchain source; do not infer general relocation application.

R3.1 CI 47785907933 passed both platforms. R3.2 opt-in extended ordinary REL observations implemented: historical GNU consecutive same-symbol distinct-site high runs, per-high AHL, shared-low ambiguity, conservative contiguous orphan context, independent low projection and strict report preservation. Mixed-symbol/duplicate/invalid/special runs refused. Pinned historical BFD source reviewed; ABI PDF access blocked on follow-up. Native and actual CLI directed fixtures added, CI pending. General nonconsecutive association, GP-specific projections and other relocation fields remain open. No production changes.

R3.2 implementation dab0933: exact tracked-source ZIP from CI 47788675793 verified, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests. All eight ELF CTest checks passed, including actual CLI interchange, native repeated-high/ambiguity/duplicate fixtures, original 1,638,400 arithmetic cases and 65,536 independent low-field comparisons. Tool SHA-256 61f7219d5ac6d88ba7bab95f781a4fdd99bd5023952cb1e3ff823ad3cd06e4c3. Linux CI 47788675793 passed; Windows pending at inspection. Refined strict CLI to avoid extended scan allocations and invalidated duplicate orphan sites; directed gap and duplicate-orphan fixtures added. Refined CI pending. Nonconsecutive same-symbol matching remains deliberately unsupported; next GP-specific field arithmetic after this checkpoint. No linked retail changes or hardware claims.

R3.2 refined f710217 exact tracked-source archive (CI 47789090760) verified by ZIP commit SHA, GCC 14.2/Ninja Release build and all eight ELF CTest tests passed locally, including CLI strict/extended parity, gap and duplicate-orphan negative fixtures. Tool SHA-256 f0cd634ed0fa671d3edd499bf85f298c85054b02b0df90e2d5a0286644d47754. Initial CI 47788675793: library (windows-latest): in_progress; library (ubuntu-latest): success. Refined CI 47789090760: library (windows-latest): in_progress; library (ubuntu-latest): in_progress. Recheck unfinished platform runs. Conservative consecutive high/orphan observation scope implemented; arbitrary interleaved matching and actual linker behavior remain unproven. Next R3.3 special GP-relative projections using explicit caller-supplied placement/GP and independent evidence. No production changes or linked retail regression required for this ET_REL-only addition.

R3.3 GP-relative initial implementation: primary ABI mirror rendered pp.4-18–4-20; _gp_disp strict consecutive relocation/placed-word association, explicit target section base and GP, modular projection with unknown/unmatched preservation. Independent GPREL16 candidates retain printed external +GP vs pinned linker -GP discrepancy; local GPREL32 helper. Native 786432 GPREL16 and 262144 GP displacement arithmetic comparisons, directed CLI/native placement, boundary and unresolved tests added. CI pending. R3.2 initial CI 47788675793 both passed, refined Linux 47789090760 passed, Windows pending at observation. No general linker or production change.

R3.3 checkpoint: initial implementation 7472276 exact tracked-source archive verified by ZIP SHA comment, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests. Initial library CI 47790007123 failed both platforms on ELF test fixture; arithmetic loops passed locally, corrected stale synthetic symbol record in e9ef725 and added duplicate-site negative. Local build used exact 7472276 native implementation plus two corrected test files verified against committed blobs e903f6144d26060518b1a50eb33cd441b5a4d744 and ac01915aed8a8b8f93eb42875b36b5f9e75dbe28. All eight ELF CTest checks passed, including actual CLI. 786432 GPREL16 and 262144 GP displacement arithmetic comparisons passed, alongside previous regression tests. Native ee-elf SHA-256 d470e4e50f50ba7e40990ac2100733bb7a65474deca6b3b7668eb0ebea4b5aab. Corrected CI 47790351675: library (windows-latest): in_progress; library (ubuntu-latest): in_progress. Prior refined R3.2 both platforms passed. Reference ledger validation 47790006978 passed. Next check corrected CI, implement remaining ordinary relocation field projections; preserve printed external GPREL16 discrepancy and explicit GP provenance. No linker application or retail test needed for these ET_REL-only additions.

R3.4 ordinary single-field projections implemented (NONE/16/32/REL32/26/LITERAL/external GOT16/CALL16/GOTHI/LO/CALLHI/LO, explicit PC16 models). Caller terms only, no generic linker, local GOT16 placement/association deferred. Native 786432 arithmetic comparisons and actual CLI fixtures added. R3.3 corrected CI 47790351675 Linux passed, Windows pending at inspection. New CI pending. Next validate this batch, then inspect ERX provider/version evidence and integrated formats acceptance. Prior discovery/retail unchanged.

R3.4 implementation defe2f8 exact tracked-source archive from CI 47791135274 verified by embedded commit comment, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests. All eight ELF CTest checks passed, including 786432 native half16/scaled PC16/unscaled PC16 comparisons, prior arithmetic regression and actual CLI projections/refusals. Tool SHA-256 34d01411f3e93668093e110746464ef946e3cc259279f2dc20b1102138da1e9e. R3.3 corrected CI 47790351675 passed both platforms. R3.4 library CI 47791135274 Linux passed, Windows running at inspection; reference validation 47791135326 passed. All ordinary ABI relocation identifiers now have scoped arithmetic support except local GOT16 pairing/placement, which remains explicitly deferred; no dynamic-linker or whole-image relocation engine. Next verify final Windows CI, assess local GOT16 association and ERX provider/version evidence, then integrated formats validation. No production changes or linked retail regression necessary for pure field helpers.

R3.4 local GOT selected-pair projection implemented with explicit destination/GP/slot evidence and native 196608 arithmetic comparisons plus actual CLI fixtures. Historical BFD and rendered ABI p.4-20 inspected. Previous Windows CI 47791135274 failed test-only C4456 shadowed bytes; renamed branch_bytes in tests/elf.cpp. Linux previously passed. New CI pending; next R3.5 ERX version/provider evidence after validation. No allocation or inferred placement.

R3.4 local GOT c96c553: verified tracked-source ZIP from CI 47792324557, GCC 14.2/Ninja Release built ee-elf and ee_elf_tests; all eight ELF CTest checks passed (196608 new GOT arithmetic cases and directed CLI positive/negative tests). Native tool SHA-256 9adba71ff3673b5fc9ec2ab3ff9f5941354612b10e71cf383b0657ec7d6bca7c. Replacement Linux CI passed, Windows running at inspection; previous Windows C4456 fixture corrected. R3.5 initial native caller-policy projection implemented, preserving raw ERX observations and explicitly refusing ambiguous active/version-matching records. Pinned single-title peer cannot establish actual loader compatibility. Directed native fixtures added, CI pending. Next validate, then add bounded native interchange for caller provider policies if warranted; genuine ERX policy remains an evidence question. No private or production changes.

R3.4 final local GOT c96c553 exact-source build passed 8/8 ELF CTest checks, including 196608 carry/page comparisons and selected-pair CLI fixtures. Replacement CI 47792324557: library (windows-latest): success; library (ubuntu-latest): success. R3.5 native policy baseline b9f330b exact tracked-source archive from 47792885062 verified by ZIP SHA comment. GCC 14.2/Ninja Release built ee-elf, ee_elf_tests and ee_sony_relocation_tests; all nine selected ELF/Sony CTest checks passed, including explicit policy ambiguity, inactive/excluded records, exact raw/low comparison, incomplete/zero/missing export words, and invalid policy/duplicate active identity/limits. Sony test binary SHA-256 41cb75f21d5b921b182c6d94e7505e7861c1348a849b758def1ac2490161e0b0. CI 47792885062: library (ubuntu-latest): success; library (windows-latest): in_progress. Actual ERX loader version negotiation remains unproven; caller policy only, not automatic binding. Next finish native/CLI policy interchange with lossless provider IDs and explicit observations, then R3.6 integrated formats validation. No production changes.

R3.5 native policy CLI implemented with versioned whitespace-token request and JSON projection, 16 MiB/4096 providers/one million word bounds, raw stub marker and slot validation, lossless byte names and uint64 decimal string output. Actual CLI tests registered in CTest; CI/local validation pending. No authentic loader policy inferred. Next exact-source integrated validation and final scoped R3 acceptance.

R3 residual formats six-batch implementation complete. [Integrated scoped acceptance](validation/r3-formats-acceptance.md): full local build/tests, package consumers and exact pinned cross-build discovery comparisons passed. Corrected CI 47794363331: library (ubuntu-latest): success; library (windows-latest): in_progress. Remaining real loader compatibility, generalized linker behavior and physical/corpus evidence are explicit research boundaries; do not claim closure of all R3 questions.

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
