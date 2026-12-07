# Static and runtime-assisted discovery

[Prior EE discovery overhaul](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/blob/62b273f900c841460d09d9957284ef0d2cf19728/docs/ee-discovery-overhaul.md) documents bounded absolute and indexed switch patterns, pointer-backed evidence and exact instruction ownership. Candidate targets are not proven function boundaries. Preserve shared bodies, alternate entries, delay slots, actual JR/JALR evaluation and mutable-table fallback. Track source identity, guard/def-use chain, alignment, executable mapping and owner sets.

VU extraction: follow validated ELF/DVP metadata and DMA/VIF streams, reconstruct MPG writes including partial updates, overwrites, address wrapping and hashes; distinguish file offsets from micro-memory addresses. Dynamic uploads and unknown targets remain supported. Compare [existing AOT builder](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/blob/62b273f900c841460d09d9957284ef0d2cf19728/tools_r5900/build_vu1_aot.py) with [Goatman13 VU plugin](https://github.com/Goatman13/ps2_ida_vu_micro/tree/c5f184bfdd3a762f59c65044f3cdcc7494aed9bc); do not import unlicensed source.

Optional IDA metadata exchange: image identity, segment mapping, entries, transfer targets, references and evidence status; import as validated hints, not authoritative CFG replacements. No retail code redistribution.

## Contiguous VIF upload candidate model

The pinned [VIF handler](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vif1.cpp#L429-L442)
expands zero NUM to 256, writes instruction pairs in memory order,
and wraps the pair-based destination at 4 KiB (VU0) or 16 KiB (VU1).
The standalone reconstruct_mpg model uses the same observed address
calculation, with bounded framing, sparse unknown slots, last writer
file offsets and overwrite counts. A static final image is not a
snapshot at a launch: MSCAL/MSCALF/MSCNT markers are counted separately.
No claim about execution, upload cancellation, program identities,
DMA ordering or exact hardware availability follows from this model.
Synthetic tests cover wrap, overwrite, zero count and truncation.

See [Ghidra comparison audit](ghidra-reloaded.md) for additional ABI,
symbol recovery, constant-reference and function-pattern research.

CCC's ECOFF procedure descriptors and STABS function metadata provide an
additional candidate source when present; the raw header/PDR reader does
not establish executable mapping, file ownership, or correct function size.
See [CCC and vutrace audit](ccc-vutrace.md).

The CCC v15 adapter now exposes candidate addresses and optional sizes
with unique executable file-backed PT_LOAD checks. Aliases are retained,
not merged; a caller-supplied ELF/JSON pair is not a verified identity
match. See [ABI and GP observations](abi.md).

The pinned [VIF launch handler](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vif1.cpp#L476-L505)
uses the low eleven immediate bits in pair units for MSCAL/MSCALF
and current TPC for MSCNT. Static launch observations expose a candidate
PC for MSCAL/MSCALF (the VU0 mask is the analogous selected-unit model),
and deliberately leave MSCNT unresolved. The observer provides the
sparse image at the marker before later overwrites. Tests cover a launch
before overwrite, wrapped candidate PC, MSCNT and identical content
fingerprints without new writes. These are static command-stream states,
not actual VU execution snapshots or a claim of supported VIF0 launch
behaviour.

## Unaligned access and address candidates

The pinned [Ghidra pre-analyzer](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/MipsR5900PreAnalyzer.java)
searches up to five instructions along selected flow and recognizes
register moves. Its pairing test uses mnemonic prefix and absolute
offset difference; it does not explicitly require complementary
left/right sides and directional little-endian offsets, or establish
absence of intervening clobbers. The independent reference takes a
narrower, read-only candidate approach using exact selectors,
directional offsets, and NOP-only gaps inside caller-established
straight-line blocks. Preserve the original accesses and ordering.

The address model tracks only low-word constants within such a block,
using optional explicitly supplied GP evidence. This is deliberately
not a global constant propagation or function-discovery pass.
Unknown instructions stop the scan, memory loads invalidate the
destination, and indirect control flow is not guessed.

## Linked ELF entry evidence

Entry-point and STT_FUNC observations require aligned, unique,
executable file-backed PT_LOAD mappings. Symbols also require a
consistent allocated executable PROGBITS owner. The optional JAL scan
is raw word evidence, not reachability: embedded data may resemble
instructions, and stripped sectionless binaries only yield the
ELF entry. Distinct evidence and aliases are retained. Explicit
limits bound symbol count, scanned words, candidates and mapping work.

## Static VU flow candidates

The pinned [VU1 interpreter](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/VU1microInterp.cpp#L41-L43)
sets a two-pair E counter; its [branch/end handling](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/VU1microInterp.cpp#L174-L190)
and [branch operations](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/VUops.cpp#L1573-L1610)
motivate a conservative worklist. I suppresses lower decode; direct
branches use the signed pair displacement with unit-specific wrap.
Conditional branches yield both possible post-delay destinations,
without evaluating VI values. E with an ordinary recognized delay
pair terminates; JR/JALR stay indirect. Nested branches, E combined
with a branch, D/T, unknown selectors or missing delay pairs stop
traversal rather than assuming a priority. A pair may be observed
as a delay and also independently queued as an ordinary entry.
This is source-inspected static analysis, not a hardware CFG.

## EE delay-slot flow observations

The linked-image worklist uses validated executable mappings and raw
recognized branch selectors, separately recording ordinary entry and
delay words. REGIMM likely selection follows the raw rt bit 1 within
the four branch/link selector pairs, not the provisional effect hint.
No return edge is assumed for a call. Indirect low-word hints are
computed from a bounded unique observed linear predecessor chain,
before the delay slot. They are not followed, and the graph is not
an exhaustive predecessor set. No automatic GP inference or memory
value recovery is performed.

## GP metadata candidates

PT_REGINFO and SHT_REGINFO provide raw gp_value observations;
defined _gp/_GP symbols are separate candidate sources (undefined
and common symbols excluded). No automatic agreement or conflict
resolution is attempted, even for equal observations. An explicit
GP seed can be supplied to the flow CLI. Mapping an indirect candidate
to executable bytes strengthens its range evidence only; neither
mapping nor a constant observed in a limited predecessor set proves
a runtime transfer.

## Explicit bounded table interpretations

The initial jump-table API accepts a caller-selected linked virtual
word range and explicit count. It supports raw absolute pointers and
signed 32-bit offsets relative to a separately supplied base. Neither
is auto-detected. Storage is mapped against all PT_LOAD memory ranges
using the same overlap logic as executable targets, with no requirement
that table bytes themselves are executable. Each slot retains its raw
word and exact file offset. Target validation is independent, and keeps
misaligned, ambiguous, overflowed and non-executable observations rather
than promoting them to CFG edges. A pointer to executable storage still
may be data or an unused value; the model does not classify the array
as a switch, infer length or ownership, or assume an actual JR/JALR
will consume it. Subsequent work must recover guarded indexed-load
patterns and explicit GP provenance without relaxing these checks.

### Guarded indexed tables

The standalone indexed-switch inspector recognizes an explicitly selected
contiguous SLTIU/BEQ/SLL/LUI-or-GP-ADDIU/ADDU/LW/JR-or-JALR idiom, with
scaling in the guard delay slot or after a NOP, and a NOP jump delay.
Its count and table address are derived from the exact words and optional
caller GP. It retains the fallback and exact source words, independently
maps each slot and target, and does not claim guard dominance or accepted
control-flow edges. The prior parent-project D4/D6 observations motivate
these limited forms; the standalone implementation does not import the
parent's ownership or runtime policies. Broader variants, relocation
evidence and data/asset discrimination remain separate work.

Table reports now retain raw segment flags, executable target words
and selector status as separate observations. Scoped ordinary linked
R_MIPS_32 records can corroborate a slot location where their explicit
allocated PROGBITS section agrees with the segment mapping. They do not
prove symbol resolution, code intent, immutable data or actual dispatch.
A malformed or exhausted scan explicitly withholds partial correlations.

Bounded automatic switch scanning now visits consistently mapped allocated
executable PROGBITS sections only, retaining raw source instructions and
independently mapped destinations. A narrow relative-offset variant requires
a final ADDU combining the loaded value with the original still-live base.
Neither scan nor recognition establishes dominance, ownership, or execution.

The guarded pattern also accepts symmetric BEQ register order and same-register
LUI/ADDIU base materialization, including the relative variant. The signed
immediate is applied to the high word before the separate LW displacement;
no guessed GP or modular overflow repair is used.

Scoped nonzero ordinary relocation types other than R_MIPS_32 are now
retained in a separate raw correlation list, including REL32 and GPREL32.
The linked raw slot is not recomputed from an addend. The type may not
represent a full-word data reference; unsupported types remain raw only.


### Phase C acceptance boundary

The scoped discovery implementation now covers explicit absolute and
signed-relative arrays; guarded GP, LUI and LUI/ADDIU indexed dispatch
(including relative-target addition); a bounded executable-section scan;
and independent selector, section, relocation and target-data evidence.
A restricted, NUL-terminated path-like byte prefix is a negative
code-intent hint only, including where its destination is executable.
The whole rounded range must map uniquely. Non-executable file-backed
target data is reported independently of the executable status.
Synthetic CLI cases include ambiguous mappings, wrong registers,
out-of-range targets, malformed relocations, conflicting sections,
and path-like data in executable and non-executable storage.

This is completion of the bounded Phase C implementation, subject to
cross-platform CI. It is not general switch recognition, asset
identification, dominance analysis, mutable-table safety or a complete
function-discovery solution. Sectionless images require explicit
inspection; dynamic observations and ownership belong to Phase D.
No production changes or retail/hardware validation were performed.

## Deferred private retail regression

See [SDBZ USA discovery regression](sdbz-discovery-regression.md) for the earlier reported local baseline, the empty symbol/string table compatibility issue and measured post-Phase-F improvement priorities. The original Phase C acceptance statement describes its historical scope; the later private run is separate evidence, not complete function discovery or hardware validation.

## Opt-in intraprocedural call continuation candidates

`inspect_ee_flow` and `inspect_ee_elf_flow` retain the existing direct-edge default. The explicit `intraprocedural_candidates` policy records direct call targets without traversing them, and follows possible PC+8 return continuations from JAL, nonaliased linking JALR and conditional links with ordinary delay slots. Conditional links retain the separate not-taken path (including likely annulment). Calls with missing/complex delays do not acquire continuations; undefined aliased JALR/REGIMM-RA links do not acquire a return candidate. Neither a possible continuation nor a bounded walk establishes actual return, exclusive ownership, or a complete CFG. No low-word constant or GP propagation across call edges. `--ee-intraprocedural-json` uses a distinct kind, leaving legacy JSON unchanged.

## Opt-in stack-frame and leaf entry patterns

`discover_entry_patterns` in `entry_patterns.hpp` scans only fully and uniquely mapped allocated executable PROGBITS sections. Stage 2 initial policy recognizes ADDIU/DADDIU SP,SP negative 16-byte-aligned allocation and in-frame aligned SW/SD/SQ RA save within eight subsequent words; only NOPs and distinct, nonoverlapping in-frame SW/SD/SQ saves of S0–S7 or FP may precede the RA save; a recognized preceding delay producer suppresses allocation candidates. Leaf candidates begin at the section start or directly after an exact JR RA with a recognized linear delay, then contain at most 16 whitelisted nontrapping integer ALU/NOP words followed by exact JR RA and a whitelisted delay. At least one non-NOP operation is required; writes are restricted to volatile integer registers. No padding skipping, callee-saved analysis, frame pairing with epilogues, branchy leaves, memory operations or ownership inference. Raw pattern matches may be embedded data; an asset-like negative synthetic fixture is not general data classification.

The distinct `--entry-patterns-json` mode emits `ee_entry_pattern_hints` (version 1), independent of legacy entry/JAL hints. Entry size remains unknown; source PC/word identifies the RA save or return. Word, result and mapping budgets are bounded; leaf lookahead is a fixed constant. Synthetic library/CLI fixtures cover positive forms, bad offsets, RA clobber, delay allocation, path-like bytes, truncation, mapping overlap and work limits. Retail metrics not yet rerun.

## Raw pointer entry evidence

`discover_pointer_entries` scans aligned 32-bit words in allocated, non-executable PROGBITS sections with full unique file-backed mappings and matching file offsets. The containing segment may itself be executable. A nonzero aligned value must independently map to executable bytes and have a recognized nonzero first word. Source section, program, virtual address, file offset, target mapping and raw target word are retained for each occurrence; duplicates remain distinct. Zero or unaligned values break runs without mapping; mapping failures and zero/unrecognized target words have separate counters. Contiguous accepted runs of at least three slots with at least two distinct targets retain run start and length, as possible pointer arrays only. Runs do not cross section boundaries or rejected slots. No registration semantics, relocation application, exclusive ownership or actual indirect transfer is inferred. The target may still be embedded data or an internal PC. Sectionless images are not scanned. Work is bounded by the existing word, mapping and result limits. `--pointer-entries-json` has its own version-1 kind.

### Fixed-stride pointer families

The same opt-in scan separately reports maximal chains of accepted source slots with a fixed 8–32-byte stride (four-byte increments), at least three slots and at least two distinct targets. Slots already classified in contiguous arrays are excluded. Chains are section-local; missing slots split chains, and overlapping stride interpretations remain independent. Seven linear passes over the ordered pointer evidence bound work and result count. The first slot is not a claimed row origin; skipped fields remain uninterpreted. This is registration-like structural evidence, not a recovered registration schema or proof of use.

## Combined entry evidence and embedded-data audit

`audit_entry_candidates` independently invokes existing ELF/symbol/JAL, frame/leaf and pointer scans, merges their observations by sorted virtual address and retains per-source occurrence counts (including contiguous array slots and fixed-stride family memberships). This is a union of evidence, not an ownership inventory. Original modes retain exact occurrence provenance. The audit checks target mapping, raw first word/selector, consistent executable and non-executable PROGBITS section membership and conflicting allocated section mappings. It reuses the bounded path-prefix recognizer and adds a narrow printable NUL-terminated ASCII prose hint (at least twelve bytes, eight letters and a space, maximum 128 bytes inspected). The complete rounded lexical range must map uniquely to the original executable program/file location. No text bytes are emitted.

The opt-in audit dispositions are `retain_candidate` (no selected data/conflict evidence), `withhold_data_hint` (lexical or consistent data-only section evidence without explicit ELF/symbol/frame/leaf corroboration), and `conflicting_evidence` (contradictory section mappings or both positive and negative evidence). JAL and pointer counts remain raw evidence and do not override data hints; explicit entry/symbol/frame/leaf conflicts remain visible. No candidate is deleted, no true false-positive claim, and no legacy behavior changes. Each source scan has its own caller limits; the unique union and audit mapping/section pass also have separate limits. The private eighteen reference-only entries still require a pinned local comparison.

### Opt-in mixed WAX sections

The owner-provided private experiment reports 98.20% archived inventory recovery and 8,123 additional unmatched pointer candidates when scanning mixed sections. These are reported experimental results, not reproduced here. `e_pointer_scan_policy::include_mixed_wax` extends the existing non-executable-section policy to allocated writable executable PROGBITS (WAX), while plain AX remains excluded. Full source mapping, independent target mapping, selector gates, word/entry/mapping limits and section-local family rules still apply. Source flags distinguish mixed observations; the audit counts mixed pointers and explicitly marks pointer-only entries (no ELF/symbol/JAL/frame/leaf corroboration). A retained pointer-only candidate is unconfirmed, not accepted as a function. Stage 4 must measure precision/coverage privately, not suppress candidates solely for lack of archived agreement. Default scans and existing JSON kinds unchanged.

### Bounded pointer-only flow evidence

The opt-in mixed audit additionally inspects retained pointer-only targets using the intraprocedural candidate policy, at most 64 ordinary nodes per target and a separate global mapping-work budget. It distinguishes return_candidate (exact JR RA with recognized ordinary delay, no observed incomplete or unresolved nonlink transfers), unresolved_transfer, incomplete_flow, node_limit and no_return; other entries are not_examined. Linking indirect calls may have provisional return continuations; undefined links without successors count incomplete. Returns reached after guessed call continuations, branches or entry into an internal return do not establish function boundaries. No classification changes the retain/withhold/conflict disposition. A short bounded walk cannot prove code intent, and failure cannot prove data. Separate counts support measuring a narrower candidate set without silently discarding weak or complex valid entries. Native and CLI tests cover returns, indirect jumps, stops and loops. Stage 5 still owns thunk and shared-entry classification.

The [owner-reported original SDBZ regression at c9afe5a](sdbz-discovery-regression.md#owner-reported-original-retail-regression-at-c9afe5a--2026-12-06) validates the mixed WAX scope against the retail input: 15320/15601 archived matches, 823 withheld without archived loss, Videl thunk retained unresolved. Incomplete-flow candidates are a high-priority evidence refinement (7 archived matches among 4732); do not discard the entire class. This is a comparison baseline, not independent ground truth or a claim of true precision.

Stage 4 boundary diagnostics preserve the aggregate mixed-audit class and disposition. Completed pointer-only walks report counts of exact return, unresolved nonlink, unknown selector, recognized stop (including reserved/unsupported context), missing ordinary mapping, missing/complex delay and undefined indirect link, plus lowest incomplete PC and its word when present. Reasons may co-occur. Node-limited/refused walks have no partial counts. No automatic exclusion.

## Stage 5 independent entry relationships

`inspect_entry_relationships` consumes retained audit candidates and runs bounded independent intraprocedural walks (default 256 nodes per entry). Mapped ordinary PCs and recognized delay-slot PCs are separately counted, including shared memberships and direct observations of another retained entry in either role. No exclusive ownership, automatic merging or call-target traversal. Node-limited walks contribute no partial memberships; global mapping, membership and relation limits reject the entire report. A narrow thunk shape consists of up to seven contiguous linear nodes followed by a nonlinking direct or register jump with ordinary delay. Direct targets must map; register targets may remain unresolved or retain a mapped local low-word hint. This is a structural hypothesis, not proven ABI or tail-call semantics. Short ordinary jumps can resemble thunks. CLI `--entry-relationships-json` consumes the mixed audit. Videl classification and retail coverage remain unverified at this implementation.

## Stage 6 linked indirect-transfer evidence

`inspect_loaded_transfer` recognizes an exact contiguous LUI, optional same-register ADDIU/ORI, LW, JR/JALR and ordinary delay sequence. The low-word address is recovered by the existing bounded address model; slot and destination are independently mapped, including invalid destinations. Aliased linking jumps, mismatched registers and JR RA reject. `scan_indirect_evidence` scans consistent executable allocated PROGBITS, deduplicates jump PCs, and combines these records with the existing guarded absolute/relative switch scan. Each scan has independent bounded work/site/slot limits. Default GP is absent. The linked slot value is provisional (especially in writable storage); no indirect edge, registration consumption, reachability or immutable data is asserted. No candidate promotions or deletions. Stage 5 initial walks and Stage 4 diagnostics passed both platforms.

Stage 5/6 correlation adds separate linked-slot thunk evidence (`thunk_slot`, `thunk_linked_raw`, optional mapped `thunk_linked_target`) only when the exact load stub starts at the candidate entry and ends at its observed indirect transfer. This does not populate the register-constant `thunk_target` field or traverse a linked value. `audit_indirect_targets` joins mapped loaded/switch destinations to the mixed entry audit and exact absolute source slot/address pairs, including contiguous array and registration-like family memberships. Relative slots never receive absolute-pointer corroboration. Counts are per table/load occurrence, not unique source slots; the destination union is unique and sorted. Unmatched mapped targets are additional control-flow observations, not automatically functions. No change to existing candidate dispositions. Global correlation budget and record limit are explicit.

### Interleaved prologue refinement (Stage 7 residual investigation)

The opt-in frame scan now permits sixteen post-allocation words and narrow nontrapping integer setup operations or non-stack loads between distinct, disjoint saves. Only volatile GPRs and already-saved callee-saved GPRs may be written. SP/RA changes, unsaved callee clobbers and unrelated stores still stop recognition. A normal nonlinking nonlikely conditional branch may be followed by a valid RA store in its delay slot within the bound; no path traversal or guessed branch condition. Earlier eight-word patterns remain included. Syntactic evidence only; no ABI or function ownership proof. Raw ELF/symbol/JAL modes unchanged. Independent local retail regression found 124 additional archived matches, with no previous retained candidate loss; 669 new unmatched observations remain unconfirmed.

### Aligned argument-setup tail stubs

A separate `tail_stub` entry observation recognizes an aligned seven-word LUI A0/LUI A1/ADDIU A0/ADDIU A1/ADDIU A2 from zero/J/ADDIU A3 from zero sequence. The entry is 16-byte aligned at the section start, after an exact return with ordinary delay, or after a NOP not in a conditional/call delay. Both the second address argument and the J destination must have independently unique executable mappings and recognized selectors; self jump refused. Mapping work is charged. This is a narrow syntactic hypothesis for a tail stub, not proof of registration semantics, function ownership or immutable callback use. The audit reports a separate tail_stubs count. Local pinned retail comparison recovered 73 additional archived entries and six unmatched candidates; all prior retained entries remain.

### Bounded memory and padded-boundary leaf extension

The original branch-free ALU leaf pattern is retained. An additional narrow instruction whitelist admits immediate comparisons, fixed shifts, selected integer loads into volatile GPRs and selected integer stores through volatile/GP bases (volatile or zero value), without explicit stack accesses, nonvolatile destination writes, calls or intervening branches. Memory may alias or fault at runtime; no safe-execution claim. Extended entries begin at the section start or an 8-byte aligned first nonzero instruction after an exact JR RA or direct J, a recognized linear delay, and at most three NOP words. A direct J may be an internal edge, so this remains provisional. At least one nonzero body instruction and a whitelisted return delay within the original 16-word bound are required. Evidence remains leaf_return; original candidates are not removed. Local full pinned retail regression recovered 33 archived entries with 165 additional unmatched candidates.

### Pre-allocation setup and saved argument-base stores

The bounded frame recognizer accepts immediate comparisons and fixed shifts into allowed destinations. It additionally admits a word store of a volatile register or zero through a saved callee register that has been explicitly copied from A0–A3 by a nontrapping register operation with zero; later writes invalidate that observation. This is syntactic evidence only, not proof that the argument is unchanged from entry, or that the store cannot alias the frame. A short (at most three nonzero volatile ALU words) prefix may also seed an aligned terminal/padded boundary before a validated allocation and RA save. Both prefix and allocation hypotheses are retained. Existing prohibitions on unrelated stores, unsaved callee clobbers and SP/RA writes remain. Native and CLI local tests passed; 20 additional archived matches and 120 unmatched retained observations on the pinned retail input.

### Identifier-like lexical review

Entry audit optionally records `identifier_bytes` for a NUL-terminated ASCII sequence with a leading letter, only letters/digits/underscore, at least eight characters and four letters, within 128 bytes. Existing path/prose evidence takes precedence. The complete rounded range must uniquely map to the same executable file location. This observation does not change any disposition. The private runner's `identifier_stop` review selects retained pointer-only incomplete walks with this evidence and neither observed returns nor unresolved transfers. `selector_or_identifier_stop` is the deduplicated union with selector-only review. No archive membership informs the selection. Lexical evidence is not proof of code/data identity; the profiles do not modify walk seeds or discovery defaults.

### Pointer storage and independent-entry context

The private runner correlates candidate addresses with accepted pointer source slots using exact program and file offsets, not pointer target values. Array and fixed-stride family memberships are separate; family correlation additionally matches section and storage identity, with a bounded work limit. A storage review selects only retained pointer-only incomplete walks without return or unresolved-transfer observations. A structured subset additionally requires array/family membership. Combined review is the union with the prior selector/identifier profiles. All sets are advisory, not native disposition changes. Ordinary/delay entry observations from independently seeded retained walks are reported separately; overlap does not establish ownership or invalidate an entry.

### Reason-specific stops and disjoint evidence tiers

The mixed audit preserves unknown_selector and recognized_stop aggregates while partitioning their node counts into unknown/outside-observed-support/literal selector results and recognized rejected transfer fields, system context (ERET, TLBWI/TLBWR, MTC0), exception/trap effect metadata (including SYSCALL/BREAK) and other stops. These are reasons for the current conservative analysis to stop, not architectural legality or actual exception observations. The private runner reports disjoint candidate evidence tiers with precedence explicit ELF/symbol/direct call, structural entry pattern, pointer-only return, unresolved, bounded/no-return, incomplete reviewed or incomplete other, then other retained. Review uses prior independent evidence, not archive membership. No filtering, calibration or ownership claims. Remaining incomplete reason counts overlap across walks.

### Small-scalar corroboration

The audit optionally reports eight consecutive zero-extended 16-bit words (at least four nonzero and three distinct) in a uniquely mapped 32-byte prefix. This fixed bounded shape can also match instruction bytes; it neither proves data nor changes a native disposition. Mapping work is charged separately. The private runner selects the scalar-stop review only for retained pointer-only incomplete flow without observed returns or unresolved transfers. The separate extended profile unions it with the original combined-stop review, preserving all original profiles and tiers. Exception metadata alone is not a reason to reject a candidate.

### Consumer-facing archive-independent review

`integrations/discovery_review.py` snapshots a pinned ELF, runs the five entry/pointer/audit/relationship modes and exports every audit candidate, including withheld and conflicting observations. The private runner and consumer exporter share `candidate_review_sets`; no archive is used for policy. Address, disposition, source counts, mapped location if known, pointer-flow class, advisory flags, storage and incoming context, and retained-only evidence tier are explicit. The original tier assignment uses the original combined profile; scalar flags additionally contribute to the extended review count. Neither profile deletes records. Consumers may schedule direct/explicit seeds first, then structural and returning pointer candidates, retain unresolved and bounded candidates for expansion, and defer flagged candidates for independent inspection. Those priorities are not proof of function identity or authorisation to prune. The report is address-bearing and should remain local for private images.

## Scoped discovery closure

See the [final post-F discovery acceptance report](../validation/discovery-acceptance.md). The original pinned SDBZ USA full regression and the archive-independent exporter are locally validated; three additional related SDBZ variants passed consumer consistency smoke checks. Stage 4 advisory discrimination and Stage 7 staged comparison are accepted within scope; Stage 6 dynamic resolution remains deferred. All native candidates and advisory flags remain available. Broader independent-image accuracy and runtime provenance are separate research tasks, not established by cross-build smoke testing.

## Stage 6 dynamic continuation — lexical object-dependent dispatch

The separate `scan_object_dispatch` pass scans consistent executable allocated PROGBITS and traces at most 16 preceding words from JR/JALR through exactly two dependent LW operations and zero-offset register copies. Only recognized, explicitly modeled intervening GPR writes may be skipped. Control transfers, unsupported effects, clobbers, ambiguous mappings and nonordinary delays prevent a match. Signed offsets, raw words, PCs, source and root registers and ordered dependency steps are preserved. The root is unresolved; two loads do not prove a receiver, vtable, reaching definition, memory value, dominance or actual edge. No candidate promotion or filtering. Independent word, site, dependency and mapping limits apply. Vtable correlation and runtime evidence remain outstanding.

The independent dispatch default permits 16,384 sites (the switch-table default of 4,096 is unchanged), 65,536 dependency records, four million scanned words and 16 million mapping-work units. The initial private USA probe exceeded the switch-site budget; an explicitly enlarged budget found 5,898 lexical sites, of which 5,681 are linking. These are candidate occurrences, not verified virtual calls.

### Stage 6.2 — table installation and offset compatibility

`scan_vtable_evidence` reuses mixed WAX pointer observations and independent lexical dispatch slices. It recognizes contiguous LUI, optional same-register ADDIU/ORI, SW into a distinct nonzero base register. The stored constant must be an exact slot in a contiguous run, including interior bases. Ambiguous section provenance is refused. Fixed-stride family counts remain separate; no family is presumed a vtable. Dispatch sites are grouped by signed receiver/table offsets. A store is correlated only with shapes sharing the receiver offset and a linked target slot in the same observed run. No Cartesian per-site expansion; explicit correlation-work and record bounds. Preserve source and table mappings, flags, raw store words and linked targets separately from unknown runtime targets. These are offset-compatible alternatives, not receiver aliasing, constructor/type proof, or accepted edges. No candidate-set changes.

Stage 6.2 refinement: bounded backward SW value slice (12 preceding words) permits explicitly modeled unrelated GPR writes and stores while refusing clobbers, unsupported instructions and control transfers. Retains all raw words from LUI through SW. A base exactly eight bytes before a run can be observed only if the two prefix words are both zero and map uniquely to the same program/section storage with contiguous file offsets. The prefix is preserved, not interpreted as RTTI, offset-to-top or any ABI field. The private exploratory USA scan found 1,336 occurrences of a two-zero-word prefix near a pointer run; this prompted the narrower mapped-prefix rule rather than guessing table starts. No runtime destination or object identity inferred.

### Stage 6.2 — structural table-family observations

`scan_vtable_families` deduplicates installed bases, retaining all store indices and receiver offsets, and reuses validated pointer runs for observed nonnegative table-relative slots. Compare distinct physical runs pairwise, requiring a shared receiver offset, at least two distinct shared linked targets at equal offsets, and at least as many shared as differing comparable slots. Missing slots are not differences. Equal targets may be common helpers or stubs; differing targets may be overrides, unrelated code, or different linked values. No transitive class grouping, inheritance direction, character identity, receiver alias, or runtime edge is established. Explicit independent mapping/comparison and result limits refuse exhaustion. The comparison helper expects sorted, unique method offsets as generated by the native scanner. No candidate dispositions change.

## Stage 6.3 — static pointer assignment observations

`scan_pointer_assignments` uses a bounded 16-word lexical backward slice for SW address and value registers. Supports LUI, ADDIU/DADDIU, ORI, zero-register copies and signed store displacements; refuses unmodeled effects, clobbers and control transfers. No inferred GP, actual execution, dominance, reaching definitions or memory alias proof. Exact destinations must have unique writable PT_LOAD memory mappings (all overlapping ranges checked), including zero-fill storage without fabricated file bytes. Retain every scanned constant-address SW to a known writable linked indirect-load slot, even with unknown or invalid values. Independently retain other writable slots only when at least one assignment value maps to executable bytes, including all scanned conflicting and unknown stores to those slots. Mapped code bytes are not verified functions. Multiple distinct values are explicitly conflicting observations, not an order or runtime value. Other stores, partial writes, dynamic addresses, register-derived values outside the slice and indirect aliases remain unobserved; no completeness or seed changes. Separate limits on scan, mapping and intermediate assignment storage.

Stage 6.3 bounded consumer extension: independent 16-word lexical LW-to-JR/JALR slice with supported interleaved writes and zero-register copies; resolve load base using independent bounded constant slice. Reject control transfers, unsupported effects, clobbers and complex delays. Require exact writable memory mapping, including BSS. Keep original linked load consumers as legacy observations; additional consumers do not change the original indirect evidence pass. Retain load/jump PCs and words, source register, copy PCs and base definition provenance. Join only exact slot addresses to all observed assignments. Unknown runtime state, alternative entries, unobserved stores and possible aliasing remain explicit.

## Stage 6.4 — optional runtime transfer correlation

Extend the existing normalized version-1 transfer adapter with optional receiver and memory-read observations. Correlation runs only when requested, on the same linked ELF bytes, and preserves all four native discovery reports. Gate static joins on exact linked source PC, instruction and register; compare receiver field address, loaded table base, second address and loaded target independently. A table match requires exact observed base/slot and dispatch shape; family counts are advisory structural observations. Absolute consumers join exact pointer-assignment slots. Preserve conflicting, unknown and duplicated events without accepting edges or assuming trace completeness. No emulator-specific dependency. Synthetic CLI tests include object and absolute BSS consumer observations, conflicting reads, source mismatch, duplicates, wrong identity and malformed fields.

### Stage 6 completion

The deferred dynamic implementation scope is accepted at e714341 following [final exact-source validation](../validation/discovery-acceptance.md). All original discovery dispositions, PC metrics and private residual sets remained identical in the original/current seven-mode comparison. Four related SDBZ executables passed the new static scans, consumer exporter and synthetic null-target runtime adapter validation. Real runtime target identities and object attribution remain separate evidence questions; no automatic promotion or candidate rejection.

### Graphviz views

Optional DOT export of native version-1 reports is available through `integrations/discovery_dot.py`. Use focused object dependency and table-family/slot views for the owner-requested method variation investigation, or EE/VU flow and entry relationship graphs. Edge styles distinguish provisional, unknown and caller-supplied observations from linked/structural evidence; none proves runtime reachability or ownership. Keep private graphs local. See library documentation for commands and filters.
