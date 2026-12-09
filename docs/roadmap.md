# Research roadmap

Independent architectural reference research; not a runtime migration or emulator implementation. Current status at the 2026-12-08 Phase J scoped acceptance; Phases I and J accepted. See [continuation](../CONTINUATION.md) for the immediate next action, [validation](validation/index.md) for evidence, and [history](history/README.md) for previous detailed plans and checkpoints.

## Current priorities and acceptance

| Stage | Current scoped status | Remaining evidence / acceptance boundary |
| --- | --- | --- |
| R0 — Sources and evidence | Foundation established | Maintain exact pins, provenance, rights and evidence classification |
| R1 — Scalar ISA and coprocessor fields | [Accepted](validation/r1-scalar-acceptance.md), 6/6 stages | 267/267 scalar patterns; selected contextual constraints. Full instruction legality, physical exceptions, COP0 event/cache behavior and COP1 numerical precision remain evidence-dependent |
| R2 — VU/COP2 | [Accepted](validation/r2-vu-acceptance.md), 4/4 batches; original F2 accepted | Primary contextual inventory accepted; physical timing, concurrency and numerical uncertainties remain evidence-dependent |
| R3 — Executable formats | [Accepted](validation/r3-formats-acceptance.md), 6/6 stages | Read-only projections; real loader negotiation, arbitrary interleaved relocation association and general linking remain outside scope |
| R4 — Hardware interfaces | [Accepted](validation/r4-hardware-acceptance.md), 6/6 stages | Documented register fields, access/transfer constraints, explicit event boundaries, independent tests and interchange; physical ordering/timing remains separate |
| R5 — Behavioural evidence | [Accepted](validation/r5-numerical-audit.md), 3/3 batches; original F4 accepted | Historical reports, pinned peer expectations and model disagreements preserved; physical numerical precision and timing remain evidence-dependent |
| R6 — Static analysis | [Discovery stages 0–7 accepted](validation/discovery-acceptance.md) | Runtime observations, confirmed function boundaries and receiver identity require distinct genuine evidence; no inferred exclusive ownership |
| R7 — Consumer interfaces | Standalone package and version-1 interchange accepted in original scope | Optional additive adapters and consumer validation; no mandatory dependency or assumed live IDA/Ghidra result |

R1–R5 are accepted within their recorded scopes; original Phase F (16/16) and discovery stages 0–7 remain accepted. The previous scoped roadmap is complete. Owner-authorised Phase G is [accepted within scope, 8/8](validation/phase-g-acceptance.md). [Phase H8 is accepted within the delivered scope](validation/phase-h-acceptance.md); residual research remains open. Phase I and J are accepted within their recorded scopes; retain explicit residuals.

## Phase G — Extended cross-project consolidation

[Source audit](analysis/phase-g-source-audit.md).

| Stage | Scope | Status |
| --- | --- | --- |
| G1 | Additional source pins, provenance and review map | Complete |
| G2 | Independent emulator comparisons | Scoped validated: [G2.1 COP1, G2.2 GIF and G2.3 DMA comparisons](analysis/phase-g-emulators.md); further physical behavior evidence-dependent |
| G3 | Modern toolchain, ABI and debugger | Scoped validated: [CodeWarrior](analysis/phase-g-mwcc.md), [PS2 GDB](analysis/phase-g-ps2gdb.md), [binutils](analysis/phase-g-binutils.md), [additional toolchains](analysis/phase-g-toolchains.md) |
| G4 | VU scheduling, assembly and simulation | Scoped validated: [G4.1–4 storage, object and simulator observations](analysis/phase-g-vcl.md); scoped actual simulator comparison accepted |
| G5 | GS rendering and hardware reports | Scoped validated: [G5.1 captures, G5.2 storage/address, G5.3 ordered dependencies](analysis/phase-g-gs.md); scoped peer swizzle comparison complete |
| G6 | Executable formats and static discovery | Scoped validated: [G6.1–3 MWo3/MDEBUG](analysis/phase-g-ps2kit.md), [G6.4 recompiler discovery](analysis/phase-g-recompilers.md) |
| G7 | Differential execution and validation methodology | Scoped validated: [G7.1 checkpoint comparison and G7.2 expected-result projections](analysis/phase-g-differential.md) |
| G8 | Integration, discrepancy disposition and acceptance | [Accepted](validation/phase-g-acceptance.md) — final Linux suite 102/102, extended consumers, 24 independent headers, five CLI tests and private ee-elf binary parity |

G1–G7 are scoped review and implementation milestones, not claims of exhaustive source, emulator or hardware coverage. G8 completed its final evidence/residual index, version-1 compatibility and both package consumers, active Linux CI, exact-source validation and private binary parity; see the acceptance report for limitations. Windows was deferred during earlier development; routine Windows validation resumed on 2026-12-07. Historical acceptance scopes remain unchanged. Reopen earlier batches only with new evidence; do not add an emulator/recompiler or mandatory third-party dependency.

## Phase H — Additional architecture, toolchain and analysis research

[Source inventory and initial review](analysis/phase-h-source-audit.md). Owner-authorised after Phase G acceptance.

| Stage | Scope | Status / acceptance target |
| --- | --- | --- |
| H1 | Additional primary specifications | Historical H1 partial evidence; subsequent [I1.2 rendered GS review](validation/phase-i1-acceptance.md) accepted within scope |
| H2 | Compiler and assembler consolidation | Scoped [LLVM actual objects and GCC source screen](analysis/phase-h-llvm.md) validated; useful-delay short-loop control, actual GCC/GAS, SN Systems and broader toolchain research remain open |
| H3 | Independent decoder validation | Scoped Rabbitizer H3.1–4 validated: [11981-word selector/context and 37019-word targeted operand differential](analysis/phase-h-decoders.md); broader multi-oracle/effect coverage under H7 |
| H4 | Advanced static analysis | Accepted within scope: [H4.1–3 ET_REL fingerprints, symbol ranges, MWo3 overlays and candidate matching](analysis/phase-h-static-analysis.md); H4.4 linked ELF/CLI accepted (112/112 Linux, exact-source 4/4, unchanged ee-elf); complete within scope; no inferred ownership |
| H5 | Kernel and MMU | Scoped [five pinned sources, ordinary TLB field/probe and sequence projections](analysis/phase-h-kernel-mmu.md) validated; mixed scratchpad probe and physical evidence remain open |
| H6 | Device and runtime observations | Accepted within scope: [H6.1 gsKit/ps2gl graphics submission](analysis/phase-h-device-runtime.md), local stream test 1/1 and Linux CI 47878929981 passed; H6.2 pinned runtime lineage, cache, SIF/IPU/worker source audit complete; H6.3 bounded transport and relation audit local 1/1, Linux CI 114/114 passed |
| H7 | Validation infrastructure | Accepted within bounded scope: [mutation corpora, scoped sanitizers and multi-oracle grouping](analysis/phase-h-validation.md), [21-pin evidence inventory](analysis/phase-h-evidence-coverage.md); integrated Linux 118/118 passed; actual emulator/hardware captures and broader sanitizer coverage remain open |
| H8 | Integrated acceptance | [Accepted within delivered scope](validation/phase-h-acceptance.md): CI and local Release 118/118, both consumers, 14 independent headers, version-1 contracts and exact legacy binary parity; Windows deferred |

Phase I is [accepted within its delivered scope](validation/phase-i-acceptance.md); H8 remains an accepted historical baseline. Owner has authorised Phase J; see the [current residual ledger](analysis/phase-i-residual-ledger.md). Preserve earlier accepted baselines and the explicit [residual evidence inventory](analysis/phase-h-evidence-coverage.md). No mandatory runtime dependencies, proprietary imports or production changes. Linux and Windows are the active ordinary CI gates; the owner temporarily deferred and then reinstated the Windows matrix on 2026-12-08, preserving its configuration and historical evidence. Fresh Windows validation of the post-Phase L corrections is pending. Limit expansion to reusable EE-facing reference evidence, not a full operating system, emulator or audio implementation.

## Phase I — Independent verification and residual research

[Initial audit](analysis/phase-i-residual-research.md). Work on independent accessible tasks while blocked on primary or physical evidence. Each stage requires exact provenance, bounded scope and appropriate tests; no hardware accuracy claim from source agreement.

| Stage | Scope | Status / acceptance target |
| --- | --- | --- |
| I1 | Primary specification audits | [Scoped accepted](validation/phase-i1-acceptance.md): rendered main/supplement recovery; mirror identity and physical residuals retained |
| I2 | Compiler/assembler differentials | [Scoped accepted](validation/phase-i2-acceptance.md): actual modern GCC/GAS, contributor/upstream LLVM and historical GCC; commercial identity, modern GCC distinguishing loops and physical residuals retained |
| I3 | Remaining pinned sources | I3.1–2 scoped complete: seven additional projects, 20 exact blobs; all 21 pins classified beyond candidate identity |
| I4 | Advanced static analysis | [Accepted within scope](validation/phase-i4-acceptance.md), 123/123 Linux; interval coverage, candidate dependencies, linked indirect provenance and optional interchange; runtime identity and completeness residual |
| I5 | Independent instruction execution | [Accepted within scope](validation/phase-i5-acceptance.md), 249,472 cases, 128/128 Linux; physical precision remains open; scoped external executions accepted separately in I6 |
| I6 | Multi-emulator validation | [Scoped acceptance](validation/phase-i6-acceptance.md): five actual peers, joint grouping validated, final Linux 132/132 and both consumers; no hardware inference |
| I7 | Robustness | [Scoped acceptance](validation/phase-i7-acceptance.md): Linux and Clang sanitizer 134/134 plus consumers, 350000 original plus 150000 regression fuzz executions without observed findings, final integrated Linux gate passed |
| I8 | Physical evidence reconciliation | [Accepted within scope](validation/phase-i8-acceptance.md): 816/816 historical integer results on both platforms; discrepancies retained; no new physical measurement required |
| I9 | Integration and acceptance | [Scoped accepted](validation/phase-i-acceptance.md): both platform gates and consumers, version-1 contracts, historical source/binary parity evidence, refreshed sanitizer/fuzz evidence, residual ledger |

## Phase J — Extended consolidation

Owner authorised and accepted within delivered scope 2026-12-08; see [J8/J9 acceptance](validation/phase-j-acceptance.md). Retain [Phase I acceptance](validation/phase-i-acceptance.md), version contracts and the [residual ledger](analysis/phase-i-residual-ledger.md). Prioritise J2 and J3; research and original synthetic tests only. No physical PS2, proprietary compiler or private game input required for scoped acceptance.

| Stage | Work and acceptance boundary | Status |
| --- | --- | --- |
| J1 | Exact additional source pins, lineage, access and rights screen; unresolved identities explicit | [11-pin inventory](analysis/phase-j-source-audit.md); scoped inventory accepted; hpsx64 identity unresolved |
| J2 | Function boundaries, fixed-stride computed transfers, symbol recovery, evidence/ground-truth scoring; original positive/negative controls; compare BozoEngine, ps2-port-engine and web-recomp | [J2.2 bounded eight-fixture comparison verified; J2.3 seven signature pairs/four name controls verified; J2.4 bounded start scoring validated; J2.5 fixed-stride projection and J2.6 five web-recomp controls validated; J2.7 exact captured-window/generation contract validated; full guard/runtime evidence remains](analysis/phase-j-discovery.md) |
| J3 | Oxide VCL/OpenVCL: lane dependencies, issue versus availability, upper/lower pairing, loop schedules and stalls; original VU inputs and bounded independently checked results | [J3.1 source screen and J3.2 bounded schedule checker](analysis/phase-j-vu-scheduling.md) validated; J3.3 six compiled arithmetic fragments and J3.4 periodic checker accepted in bounded scopes; finite unfolding validated; extended mask/Q arithmetic and E/delay structure accepted, same-pair Q timing unresolved; scalar P prior-wait/value-flow controls verified; 20 bounded actual loop evaluations verified; 12 strict read-window matches and eight extra-read observations; general transformed-loop evidence remains |
| J4 | orbum, ChonkyStation2, MAME and accessible hpsx64: scoped decoder, scalar/COP0/VU/device observations; actual execution where buildable | [J4 source screen and 2377 isolated MAME observations](analysis/phase-j-emulator-arm64.md); Chonky 52/52; orbum 324/324 source-policy controls, 180 differences from comparison policy; additional domains remain |
| J5 | ARMSX2 delta relative to PCSX2; ARM64 register/SIMD/lowering and fast memory assumptions; no new independent architectural vote | [J5 source screen and 9765 original AArch64/QEMU arithmetic controls](analysis/phase-j-emulator-arm64.md); 14350 original AArch64 memory/SIMD controls verified; scoped J5 accepted; further host research deferred following scope discussion |
| J6 | Symbolic lifting, isolated replay and external-call/memory completeness; BozoEngine, ps2-port-engine, web-recomp; unknown and incomplete captures never count as matches | [J6.1 bounded trace contract validated](analysis/phase-j-replay.md); 16 isolated capture-reader controls verified; seven actual generated-leaf replay verdicts verified; 16 actual sample executions verified; logged external effects and entry chaining scoped acceptance |
| J7 | ps2build/tools, accessible alternative assembler and format tools: DVP, ELF/ERX/IRX fixups, bounded object comparisons | [J7 24 matched VU assembler pairs verified](analysis/phase-j-assembler.md); native CLI and ten malformed observations verified; six SRX conversions and four malformed controls verified; 12 paired/chain conversions verified; total 18 SRX conversions; 21 unit-policy observations and 14 native primary checks verified |
| J8 | Run available pinned tools, actual raw output comparisons, malformed cases, Linux integrated validation and consumers; Windows validation deferred by owner; retain source-only limitations | [Scoped accepted](validation/phase-j-acceptance.md): 141/141 Linux and sanitizer; 816/816 historical; latest artifacts checked |
| J9 | Consolidated evidence and discrepancies, version contracts, legacy parity where changed, final acceptance and handover | [Scoped accepted](validation/phase-j-acceptance.md): version-1 contracts and legacy source parity retained |

Keep each source revision fixed during a review. New source evidence is not an instruction to copy implementation or modify production projects. Reuse exact compiler/cache policy, record fresh fixture outputs and compare matched contexts. No hardware accuracy inference from compiler or peer agreement.

## Phase K — Guest architectural evidence

Owner authorised 2026-12-08. Preserve [Phase J acceptance](validation/phase-j-acceptance.md) and all earlier residuals. No host-specific optimization, physical console or proprietary inputs required.

| Stage | Acceptance boundary | Status |
| --- | --- | --- |
| K1 | Exact hpsx64 archive identity and scoped source evidence | [Archive identity and bounded source-content screen accepted; deeper semantic review residual](analysis/phase-k-guest-evidence.md) |
| K2 | CFG guard, index preservation, alias and captured-image discriminators | [K2.1–K2.5 scoped accepted; 146-test gates passed](analysis/phase-k-guest-evidence.md) |
| K3 | Guest VU Q/P, VI and branch dependency evidence; bounded compiled loop controls | K3.1–K3.3 scoped accepted; 147-test gates and compiler comparison passed |
| K4 | EE COP0, DMA, VIF and GIF boundary controls | K4.1–K4.3 scoped accepted; 149-test gates passed |
| K5 | Sony relocation and loader-format boundary fixtures | K5.1–K5.2 scoped accepted; 151-test gates passed |
| K6 | Integrated scoped validation and documentation | [Scoped accepted](validation/phase-k-acceptance.md): final gates and artifacts verified |

## Phase L — Executable peer discriminators

Owner authorised continuation 2026-12-08. Preserve all scoped A–K acceptance and exact source pins.

| Stage | Acceptance boundary | Status |
| --- | --- | --- |
| L1 | hpsx64 isolated guest register/handler evidence beyond lexical coordinates | [Scoped accepted: exact INTC expressions, pending predicate and 600 ordered sequences](analysis/phase-l-peer-evidence.md) |
| L2 | Matched guest COP0 and VU numerical/dependency discriminators | Scoped accepted: 332 scalar/mode, 492 VU and 4032 ordinary/24 unjudged scratchpad TLBP observations |
| L3 | Bounded public loader and device implementation comparisons | Scoped accepted: SRXGEN/ERX, DMAC/GIF/VIF |
| L4 | Integrated evidence and residual disposition | [Accepted](validation/phase-l-acceptance.md); native contracts unchanged |

## Phase M — Zword PS2-specific consolidation

Owner authorised roadmap addition 2026-12-08. Source pin: [sai2fast/zword](https://github.com/sai2fast/zword/tree/13399e63690f8a15fdede1657a841b2aa420dcf6), revision 13399e63690f8a15fdede1657a841b2aa420dcf6. [M1–M9 scoped acceptance complete](validation/phase-m-acceptance.md), including actual pinned decoder, flow and discovery observations, native private parity and bounded independent boot provenance. Prioritise independently declared unwind ranges and executable classification; preserve existing discovery and comparison evidence. M1 scoped inventory is recorded in the [source audit](analysis/phase-m-zword-source-audit.md); later stages retain their own acceptance boundaries.

| Stage | Work and acceptance boundary | Status |
| --- | --- | --- |
| M1 | Verify archive/revision and exact relevant blobs; source inventory, lineage, licence and corpus rights; distinguish published benchmarks from executed results | Scoped inventory complete; 18/18 blobs verified; dependency and corpus rights residuals recorded |
| M2 | R5900 ELF classification, executable sections and EE versus VU classification; compare existing mapping policy with original positive/negative fixtures | Scoped Linux/sanitizer validation passed; private metadata inspected; Windows deferred |
| M3 | Independent bounded C++23 .eh_frame CIE/FDE range inspection; validate supported encoding/relocation forms against primary format specifications and directed malformed/boundary cases; additive evidence only, no inferred ownership or automatic discovery promotion | Scoped accepted at 2fbae70; Linux/sanitizer 160/160, 28/28 private legacy parity, 4/4 native missing-section; relocation application and broader encodings deferred |
| M4 | Independent decoder and operand comparison for scalar, MMI, COP0/COP1/COP2; retain unknown/unsupported forms and discrepancies | [Scoped accepted](validation/phase-m4-acceptance.md); 20866 words, 387/387 identities; M4.3 Linux/sanitizer 161/161 and M4.4 Linux 161/161, both consumers, historical 816/816, five parser-control groups; residuals explicit |
| M5 | Delay-slot and traversal comparison, including startup syscall continuation only where supported by explicit evidence; preserve default flow boundaries until justified | [Scoped accepted](validation/phase-m5-acceptance.md); 23 actual peer graphs, opt-in 23/23 entry-target projections, original 46 graph rows unchanged, graph-local startup evidence and tail provenance controls; Linux/sanitizer native 161/161; final test-only Linux and focused sanitizer passed |
| M6 | Scalar, MMI, COP1 and COP2 effect comparison, including width, register preservation, memory effects and unknowns; use matched contexts and synthetic controls | [Scoped accepted](validation/phase-m6-acceptance.md); 8697 common GPR hazard projections, native width/SA/HI/LO/memory controls and final Linux/sanitizer 161/161 |
| M7 | Optional pinned Zword build and differential discovery on rights-verified public PS2 homebrew corpus or original synthetic inputs; record exact toolchain, fixture hashes, raw observations and limits | [Scoped accepted](validation/phase-m7-acceptance.md); 24 original fixture observations, original 16 report reproduced, eight ELF scope/frame controls passed |
| M8 | Private four-build SDBZ comparison where inputs and metadata permit; record aggregate deltas, preserve baseline parity and separate declared ranges from inferred candidates | [Scoped accepted](validation/phase-m8-acceptance.md); four verified private inputs, 28/28 legacy JSON digests reproduced, four EABI64 missing_section results; no new private peer/production run |
| M9 | Review ISO9660/SYSTEM.CNF boot provenance as justified; consolidate evidence/discrepancies, version contracts, regression tests, Linux/Windows integrated gates, applicable sanitizer/peer gates and both consumers; scoped acceptance and handover | [Scoped accepted](validation/phase-m-acceptance.md); cooked primary-tree BOOT2 observer, all five resource budgets, native Linux/sanitizer 162/162, final test-only Linux and focused sanitizer passed; Windows deferred |

No Rust/Zword mandatory dependency, general-purpose decompiler port, imported third-party implementation, physical hardware requirement, upstream submission or production repository modification. Verify the exact source and benchmark corpus terms before using them. Compare published HOEPS2 unwind claims independently; do not assume the same metadata exists in SDBZ. Peer agreement does not establish architectural or semantic truth. Cross-build residual analysis remains an independent workstream.

## R4 — Hardware interface residual work

| Batch | Scope | Status |
| --- | --- | --- |
| R4.1 | INTC and timer register observations | Accepted ([47804964540](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47804964540)) |
| R4.2 | DMAC registers, source/destination chain constraints, MFIFO, stall and completion boundaries | Accepted (47807347011) |
| R4.3 | VIF register, command and transfer constraints | Accepted (47809352693) |
| R4.4 | GIF/GS register, path and packet constraints | Accepted (47811931467) |
| R4.5 | IPU/SIF documented fields and unresolved event boundaries | Accepted (47813550313) |
| R4.6 | Native inventory/CLI, integrated CI and private regression as applicable | Accepted (47814338148; exact-source local 6/6) |

Acceptance: separate primary documented fields from peer and support masks, report unknowns and conflicting evidence explicitly, preserve raw values and units, validate independent positive/negative/boundary fixtures and actual CLI output, maintain installed/embedded consumers and existing interchange. The original R4 acceptance verified both CI platforms; future work follows the current CI policy in AGENTS.md, exact-source local tests and pinned retail parity where shared inspection behavior could change. Keep primary transcription versus rendered-diagram evidence explicit. Do not convert candidate timing models into hardware facts.

## Accepted implementation programme

| Phase | Scope | Status |
| --- | --- | --- |
| A | Structured DMA/VIF/GIF, device fields and MPG/VUTR interchange | Accepted |
| B | ELF/IRX, Sony chains, MDEBUG and DVP inspection | Accepted |
| C | Jump-table and GP candidates | Accepted |
| D | Static discovery interchange and exact input evidence | Accepted |
| E | Reproducible local discrepancy reports | Accepted; no upstream submission |
| F1 | EE/COP0/COP1 reference completeness | 6/6 |
| F2 | COP2/VU reference completeness | 2/2 (17 implementation substeps) |
| F3 | Formats/device reference completeness | 4/4 |
| F4 | Historical evidence inventory and independent checks | 4/4 |

See [Phase F acceptance](validation/phase-f-acceptance.md), [discovery acceptance](validation/discovery-acceptance.md), [R3 acceptance](validation/r3-formats-acceptance.md), [R1 acceptance](validation/r1-scalar-acceptance.md) and [R4 acceptance](validation/r4-hardware-acceptance.md) for the controlling scope and evidence. The earlier detailed phase checklists, intermediate CI status and rationale are preserved in the [pre-review roadmap snapshot](https://github.com/twist84/EmotionEngine-Reference/blob/5c5440577d74da9d4f84d4e1a9e5f46e064f37a7/docs/roadmap.md).

## C++23 correctness and maintainability review — post-Phase L

Owner-authorised engineering review, separate from architectural research. See [audit ledger](analysis/code-audit.md).

| Batch | Scope | Status |
| --- | --- | --- |
| CA1 | Exact source, standalone public headers, compiler and CLI resource/error handling | Scoped complete; original 152/152 standalone headers and compiler findings recorded |
| CA2 | ELF/debug and discovery bounds, provenance and work budgets | Scoped complete; CA-006 covered, CA-005 corrected and integrated/fuzz gates passed |
| CA3 | ISA/VU and device state validation, arithmetic and publication boundaries | Scoped complete; CA-007/008/009 and STROW/STCOL validated |
| CA4 | Interchange, peer evidence harnesses, build and dependency hygiene | Scoped complete; SRXGEN provenance correction and optional peer gate passed |
| CA5 | Findings triage, directed regression fixes, integrated acceptance | [Accepted within scope](validation/code-review-acceptance.md); all nine findings addressed, Linux and sanitizer 155/155, standalone headers 152/152, strict CLI builds 9/9 and synthetic byte parity 10/10 |

Retain existing public contracts or justify/version changes; distinguish defects, policy inconsistencies, contract gaps and unresolved architectural observations. No physical prerequisite.

## Evidence and project boundaries

Follow [AGENTS.md](../AGENTS.md), [source catalogue](sources.md), [evidence policy](evidence.md) and [discrepancies](discrepancies.md). Synthetic cases and repeated platform runs are not new hardware observations. Source agreement is corroboration, not hardware proof. Do not select a licence, submit upstream reports, modify production repositories, redistribute proprietary data or introduce a mandatory consumer dependency. Do not equate a decoder match, physical legality and execution support.

Maintain this roadmap as a priority and acceptance index; detailed chronological findings belong in domain audits and the validation ledger, not copied into the roadmap after every commit.

## Cross-build discovered function comparison (owner-requested)

Native `ee-compare-functions` supports exact/normalised signatures, call context, linked text, modified-body similarity, extended walks, iterative anchors, neighbourhood/partial-region observations, structural and bounded linear graph-change matching, and opt-in diagnostic-only outgoing-call observations. [Detailed results and limitations](analysis/cross-build-function-comparison.md). Final validation 9aaa4c8: Linux/sanitizer 168/168, both consumers, historical 816/816; Windows deferred. 8991 provisional complete non-short groups, 680 separate short groups, 405 neighbourhood partial observations; 8529/15601 USA archived complete overlap, zero coordinate conflicts. Structural reverse 2884/2884 and linear reverse 11/11; retain earlier six structural and two neighbourhood subset misses, linear combined subsets 44/44. Outgoing-call investigation scoped accepted: four separate diagnostic candidates, each with only one distinct fixed callee anchor, 4/4 archived, reverse 4/4, subsets 16/16, no extras, six preceding reports byte-identical. Unresolved-slot diagnostic added zero groups. No assignment or promotion, no relaxation of unknown-slot, distance or body criteria. Remaining eligible archived residuals after complete and separate partial observations: 6521. Historical pre-linear bracket triage is not a current matching verdict. Stop this workstream; no arbitrary coverage target or further investigation without independently justified scope.


## Phase N — upstream revision refresh

Owner-authorised review of changed pinned sources, retain historical evidence revisions. [Phase N audit](analysis/phase-n-upstream-refresh.md).

| Stage | Scope | Status |
| --- | --- | --- |
| N1 | ps2-web-recomp VU, ELF/overlay, DMA/VIF, executable transitions and feedback | N1.2 accepted (110/110 modeled observations, 21 old/new differences, primary timing retained); N1.3 accepted (16 peer ELF runs and six native overlay controls); N1.4 accepted (156 peer cases, 160/160 independently verified rows); N1.5.1 actual isolated loader 10/10, Release/sanitizer parity and authenticated report; ordinary Linux passed; N1.5.2 288/288 scoped lookup observations; N1 accepted, historical pins retained |
| N2 | ps2-fortran VU1 kernels and compiler evidence | N2.1 scoped accepted: 38 complete native arithmetic runs, ten expected copy refusals, 256 verified rows across builds; N2.2 executed 54/54 rows and N2.3 evidence reconciled; scoped N2 accepted |
| N3 | parallel-ps2 GS rendering and shuffle tests | N3 accepted: 120000 upstream draws and exhaustive bounded projection checks, no native changes |
| N4 | LLVM MIPS and delay-slot changes | N4 accepted: corrected two-revision actual compiler comparison, 26 verified fixture results |
| N5 | ps2n 0.10 execution and compilation model | N5 accepted: coordinator/provider/publication controls, no guest execution |
| N6 | BozoEngine R3000A/shared lifting, PS1 scope separated | N6 accepted: helper, generated-code and same-lineage parity, scoped limitations retained |
| N7 | Play! and own projects, ELF handling and other changed sources | N7.2 passed, N7.3 inventory screened; N7.4 scoped accepted (12928 isolated observations, archive verified; native unchanged); N7.5 Zword and N7.6 acceptance pending |
| N8 | Separate consolidation-wide reconciliation | Skipped by owner, 2026-12-09; N7.6 is the terminal checkpoint |

Acceptance: exact old/new identities, source-versus-execution evidence, original directed controls for relevant deltas; preserve historical pins and contracts. No blanket upgrades or physical claims.

## Optional native IDA 9.4 integration

IDA1–8 build-qualified; IDA9.3 build and package accepted; live IDA acceptance pending. See [qualification ledger](validation/ida-native.md) and [plugin documentation](../integrations/ida_native/README.md). Live smoke retest and mutation qualification require a licensed IDA installation and disposable IDB. Function-boundary reconstruction is not included; no automatic splitting or deletion.

IDA10 (owner-authorised extension): 10.1 read-only existing-owner grouping and selected walk ownership inspection; 10.2 bounded proposed ranges and coverage; 10.3 shared chunks, overlapping code and unresolved boundaries; 10.4 explicit reviewed reconstruction plan; 10.5 regression and live qualification. No implicit splitting/deletion. IDA10.1 SDK and library CI accepted. IDA10.2 entry-chunk planner, gap classification and chooser implemented; initial test-local declaration collision corrected; IDA10.2 SDK/library gates accepted. IDA10.3.1 all-chunk/referer inventory and coverage accepted in SDK/library scope. IDA10.3.2 all-parent candidate grouping and competing-entry controls accepted in SDK/library scope. IDA10.3.3 bounded owner metadata/xref inventory accepted in SDK/library scope. IDA10.3.4 scoped exact snapshot comparisons accepted in SDK/library scope. IDA10.3.5 Linux/library accepted, Windows test shadowing corrected; IDA10.4.1 callback application core accepted on corrected SDK/library gates. IDA10.4.2 experimental native application accepted in SDK/library scope. IDA10.4.3 scoped preservation and unrelated entry verification accepted in SDK/library scope. IDA10.4.4 detailed refusal and application verification implemented; duplicate test-local corrected. IDA10.5.1 multi-range regression and packaged live acceptance checklist implemented; corrected SDK/library CI and platform package provenance accepted at 77597ff. Licensed live qualification pending.

IDA11 (owner-authorised practical reconstruction): 11.1 exact overlap diagnostics; 11.2 shared epilogue and alternate entry evidence; 11.3 non-contiguous chunk planning; 11.4 embedded data preservation; 11.5 frame metadata handling; 11.6 reviewed multi-chunk application and qualification. IDA11.1 SDK/library accepted. IDA11.2 SDK/library accepted. IDA11.3.1 SDK/library accepted. IDA11.3.2 Linux SDK/library passed; Windows test-local shadowing corrected. IDA11.3.3 SDK/library accepted. IDA11.3.4 and IDA11.4.1 corrected SDK/library accepted. IDA11.4.2 SDK/library accepted. IDA11.4.3 SDK/library accepted. IDA11.5.1 SDK/library accepted. IDA11.5.2 SDK/library accepted. IDA11.5.3 SDK/library accepted. IDA11.6.1–11.6.2 corrected SDK/library accepted. IDA11.6.3.1 SDK/library accepted. IDA11 implementation and SDK/library/package qualification complete at 980f22b08fae95b2089fea9ddd5f57da7f28d398. Licensed live mutation, settled analysis and reopen qualification remain outstanding, not blockers to owner-approved read-only IDA12.1. No automatic mutation on plugin load. IDA10 live inspection/refusal observed; live mutation still unqualified.

IDA12 — Initial auto-analysis assistance (owner approved; IDA12.1 next): 12.1 early plugin loading and read-only event tracing; 12.2 per-IDB verified reference cache; 12.3 opt-in corroborated entry seeding; 12.4 reviewed boundary assistance; 12.5 chunk/shared-tail assistance; 12.6 jump-table and embedded-data evidence; 12.7 comparative fresh-IDB qualification. Verify live SDK callback ordering and contracts before activation. No automatic mutation on plugin load; explicitly opt in on fresh PS2 databases. Preserve original IDA analysis outside supported cases. Begin read-only lifecycle/event tracing; no assistance activation without evidence.
