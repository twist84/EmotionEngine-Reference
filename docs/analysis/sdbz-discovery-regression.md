# Deferred retail discovery regression — SDBZ USA

## Status and provenance

Private local regression target: Super Dragon Ball Z (USA), serial SLUS_214.42 (game CRC label DE2DF62D). Keep the ELF and archived production exports outside the repository. No retail executable, extracted code, game data, or proprietary corpus is included here.

The earlier local investigation used the uploaded EmotionEngine-Reference main ZIP (archive comment commit 86d4788725b8ebecfdde82f094e05bac810b2baf). The archive SHA-256 is cbaad68ce83fc5f3f75e8439b72de9deff1df5b61b5d193762cbe0da171ee821. ELF size 4196528 bytes, SHA-256 1b213a85a2c305dc0f893c007a502c93e0851d1bb7db6164f9e0b72adb074a16. Whole-file CRC32 c9043a9f is distinct from the game CRC label. ELF32 little endian, MIPS machine 8, R5900 flags, entry 0x00100008. Archived comparison export ee_functions(4).json SHA-256 2f7864e3be4a919db38135169809e83396614ce8bda5e63b8292378b2c1a0714 contains 15601 unique discovered_entries, not 15601 independently verified function bodies (function_count is 1, scope function). File identities, entry, empty symbol/string sections and exported-entry count rechecked for this note; the reported discovery metrics below are from the earlier local session, not rerun against current main. Preserve this distinction until reproduced.

## Reported local baseline

GCC 14.2 and Ninja build reported successful. Entry discovery, direct JAL scanning and GP inspection initially rejected the ELF because .symtab and its linked .strtab both have zero size. A narrow local correction reportedly accepted that combination and ELF/discovery regression tests passed. The patch and test source are not committed here; recover or reproduce the change, review against current main, and commit a synthetic regression before retail testing. Preserve rejection of genuinely malformed linked nonempty tables, invalid bounds, entry sizes and section identities.

| Metric | Earlier local report |
|---|---:|
| Executable-section words scanned | 1048992 |
| Mapped direct JAL observations | 54913 |
| Rejected JAL targets | 205 |
| Unique entry candidates (including ELF entry) | 7881 |
| Guarded jump-table sites | 8 |
| Jump-table entries | 215 |
| Distinct jump-table targets | 81 |
| Shared candidate entries with archived production export | 7863 |
| Reference-only candidates | 18 |
| Production-export-only entries | 7738 |
| Raw JAL observations targeting reference-only entries | 126 |
| Candidate agreement | 99.77% |
| Archived inventory recovery | 50.40% |
| Completed bounded walks | 7881/7881 |
| Ordinary instruction PCs | 143711 |
| Delay-slot PCs | 27079 |
| Combined distinct PCs | 170789 |
| PCs shared across ordinary walks | 47004 |
| Walks reaching JR RA | 7279 |
| Direct call scan | approximately 40 ms |
| All walks | approximately 0.47 s |

Earlier walks were limited to 4096 nodes each. Overlapping walk graphs follow direct calls but omit assumed return continuations; these are not production ownership sets or complete function CFGs. The Videl thunk at 0x00230D10 was not automatically seeded; explicit inspection reportedly recovered its six instruction PCs. Reference-only entries are unconfirmed candidates; agreement and recovery are relative to an archived production inventory, not independently established precision/recall. Timing is indicative of the earlier machine/build only.

## After Phase F — discovery follow-up

Do not interrupt current Phase F or convert the reference into a production recompiler. Reproduce baseline on a pinned reference commit and archived production revision/export, saving aggregate metrics and input identities privately. First repair empty symbol/string table handling with a synthetic malformed/valid regression. Then improve the independent reference in measured stages:

1. Separate bounded intraprocedural CFGs from call edges; represent possible call-return continuation explicitly, without asserting that every call returns.
2. Add stack-frame and leaf-function seeds, with negative tests for embedded data.
3. Add pointer-backed and registration-table candidate evidence, preserving range/mapping provenance.
4. Expand embedded-data rejection and classify the 18 reference-only candidates; do not declare a false positive solely because the archived inventory lacks it.
5. Preserve shared-body, alternate-entry and thunk evidence without inferring exclusive ownership.
6. Expand indirect-jump and guarded switch-table coverage, including known pointer-backed residuals and relative tables.
7. Compare per-stage candidate overlap, ordinary/delay-slot PC coverage, shared bodies, invalid/data candidates, unresolved transfers and timing; retain explicit evidence classifications.

Use the private SDBZ ELF and archived export as an optional regression target, with generic synthetic fixtures for CI. Keep the independent architecture, exact input identities and reproducible evidence. No arbitrary target count, no production changes, no upload of retail content, no claim that historical inventory equals ground truth. The owner does not need to supply the ELF again if the existing private Library copy is available.


## Post-Phase-F implementation — empty table correction

Independent synthetic fixtures now cover empty SHT_SYMTAB/SHT_DYNSYM with empty linked SHT_STRTAB, distinct valid section names, mapped ELF entry/JAL and empty GP candidates. Correct only symbol-count validation; invalid link/type/range/stride, nonempty malformed strings, nonempty symbols with empty strings and empty section-name table remain rejected. Ordinary relocation symbol lookup cannot invent an index. Both Linux and Windows passed CI 47701707605; earlier retail metrics have not been rerun.

Stage 1: opt-in intraprocedural candidate walk with separate nontraversed call targets and possible return continuations, conditional likely annulment and conservative delay/undefined-link refusals. Legacy flow behavior unchanged. Native synthetic and distinct JSON mode fixtures; Both Linux and Windows passed CI 47701929648. No retail coverage measurements yet.

Stage 2 initial batch: independent opt-in stack-frame and straight-line leaf entry pattern scan with exact mapping, bounded lookahead and distinct JSON evidence. See [pattern boundaries](discovery.md#opt-in-stack-frame-and-leaf-entry-patterns). Synthetic positives and negatives only; CI pending. Broader prologues, branchy leaves and retail incremental coverage remain unvalidated.

Stage 2 extension: bounded RA-save lookahead through NOPs and distinct disjoint callee-saved stores; synthetic overlapping/duplicate stores and intervening arithmetic rejected. CI pending; no retail counts.

Stage 2 initial 724ce06: Linux/Windows CI 47702800186 passed. Extended f2ea344 Linux CI 47702977580 passed; Windows pending at inspection. Stage 3 initial: mapped non-executable allocated section raw pointer observations and contiguous array candidates with exact source/target provenance, selector and work guards. Native and CLI fixtures; CI pending. Structured registration evidence and private retail counts remain outstanding.

Stage 2 extended Windows CI 47702977580 passed. Stage 3 extension: bounded fixed-stride pointer-family observations for registration-like rows, independent of contiguous arrays. Native/CLI positives and broken-chain negatives; CI pending. Actual registration schema/consumption and retail measurements remain unverified.

Stage 3 accepted: 469d8ed CI 47703343250 and e34ffd3 CI 47703500369 passed both platforms. Combined stage 3/4 batch adds a unique-address evidence union with array/family corroboration counts, independently validated lexical path/prose and section evidence, explicit retain/withhold/conflict dispositions and synthetic tests. No legacy candidate deletion; CI pending. Classification of the historical eighteen reference-only addresses remains private-regression work.

Owner-provided experimental update: mixed executable/data section scanning (SDBZ WAX) reportedly recovers 98.20% of the archived inventory, with 8,123 additional unmatched pointer candidates. No independent rerun or input identity comparison yet. Stage 3 acceptance amended to include explicit mixed WAX scan before closure; stage 4 must assess those additional observations, preserving raw evidence and avoiding arbitrary rejection. Stage 5 thunk/alternate-entry classification (including Videl 0x00230D10), stage 6 table-backed targets, stage 7 pinned private reproduction unchanged. Implementation now exposes mixed WAX modes and mixed/pointer-only counts; CI pending. No retail bytes added.

Stage 4 refinement: mixed retained pointer-only entries now receive bounded intraprocedural flow evidence with independent return/unresolved/incomplete/limit/no-return classifications and counters. This enables comparing narrower sets against the archived inventory without deleting any observation or treating a failed flow as data. CI pending; 8,123 reported unmatched candidates not yet individually classified.

## Owner-reported original retail regression at c9afe5a — 2026-12-06

The owner reports testing the unmodified original SDBZ USA ELF against [c9afe5a](https://github.com/twist84/EmotionEngine-Reference/commit/c9afe5a02c4e62a01d2ede57226a484cad301a40), with no source changes and all three selected regression tests passing. This is owner-reported local retail evidence, not a rerun by the repository agent; test names, fresh input hashes, raw reports and timing methodology were not supplied with this update. Earlier recorded identities above remain historical. The following repository CI runs independently passed both Linux and Windows: [47704244202](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47704244202) (2340254), [47704408762](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47704408762) (428c1e6), and [47704557321](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47704557321) (c9afe5a).

| Metric | Previous frame/leaf baseline | Latest filtered |
| --- | ---: | ---: |
| Unique entry candidates | 11748 | 23063 |
| Archived matches | 11305 | 15320 |
| Unmatched candidates | 443 | 7743 |
| Archived recovery | 72.46% | 98.20% |
| Candidate agreement | 96.23% | 66.43% |
| Missing archived entries | 4296 | 281 |

Mixed scanning before the data filter implies 23886 candidates (8566 unmatched), derived from the reported filtered counts and 823 withheld candidates with zero archived matches. Recovery remains 15320/15601. The increment relative to frame/leaf is 4015 archived matches; the withheld candidates are not independently proven data or false positives. Reported mixed pointer scan approximately 50 ms and complete audit approximately 200 ms.

| Pointer-only flow / data category | Candidates | Archived matches | Agreement |
| --- | ---: | ---: | ---: |
| Return reached | 4554 | 3406 | 74.79% |
| Unresolved transfer | 330 | 137 | 41.52% |
| Node limit | 1699 | 465 | 27.37% |
| Incomplete flow | 4732 | 7 | 0.15% |
| Withheld data | 823 | 0 | 0% |

The four retained categories total 11315 candidates and 4015 matches, matching the reported incremental counts; no separate no-return count was supplied. Do not infer unreported class counts or individual candidate identities from this table. Direct-call, frame/leaf, mixed pointer and data-filtered recovery progression is 50.40%, 72.46%, 98.20%, 98.20%, respectively. Videl's 0x00230D10 thunk is now automatically discovered and retained as unresolved-transfer evidence, per the owner. No thunk ownership/target classification is yet established by that observation.

**Stage 3 accepted within scoped implementation and reported SDBZ regression. Stage 4 remains open.** Prioritize detailed incomplete-flow boundary evidence: 4725 of its 4732 addresses are unmatched, but seven are archived matches. Do not blanket-reject that category. Hypothetical exclusion of all 4732 from the reported filtered set would leave 18331 candidates and 15313 matches (98.15% recovery, 83.54% agreement), not a tested policy or a recommendation to discard them. Preserve all source evidence, distinguish unsupported or exceptional instructions, missing mappings, missing/complex delay slots and limits, and correlate with shared-entry/thunk and indirect-target evidence in stages 5/6. For stage 7, reproduce against verified exact input hashes and retain per-stage ordinary/delay PC coverage, shared body counts, missing entries, candidate dispositions and timing. Do not optimize to an arbitrary count or equate archived matches with ground truth. No retail artifacts uploaded.

Stage 4 follow-up: reason-specific incomplete-flow counts and lowest incomplete PC/raw word, preserving returns on other paths. No filtering change; CI pending. This prepares the comparison of the reported 4732 incomplete candidates.

Stage 5 initial: independent bounded entry walks with separate ordinary/delay coverage and shared membership, alternate-entry observations and short nonlinking jump thunk candidates. Synthetic direct shared-tail, unresolved indirect stub, limit and CLI cases; CI pending. No Videl shape or retail coverage remeasurement yet.

Stage 4 diagnostic 59a6981 (47705220708) and Stage 5 initial 6818fe4 (47705390198) passed both platforms. Stage 6 first batch: exact static pointer-load register transfer and combined guarded switch evidence, native/CLI fixtures; CI pending. No retail rerun or confirmed Videl target; loaded values are linked bytes, not runtime memory.

Stage 5/6 extension: exact linked pointer-load thunk slot/raw/mapped-target evidence and unique indirect destination correlation with mixed entry dispositions and exact source slot/target array/family corroboration. Synthetic tests include unrelated same-target slot refusal; CI pending. No retail rerun or automatic target promotion.

## Owner-reported Stage 5/6 retail validation at fb285d8

Original SDBZ USA ELF, unchanged source and executable, three selected local regressions passed. Both Stage 6 modes worked. Independent repository CI 47706050097 and 47706243377 passed Linux and Windows.

| Metric | Reported value |
| --- | ---: |
| Instruction words | 1048992 |
| Static pointer load transfers | 7 |
| Valid linked load destinations | 0 |
| Absolute / relative switch tables | 8 / 0 |
| Switch slots / unique destinations | 215 / 81 |
| Array-corroborated destinations | 81 |
| Additional destinations | 0 |
| Indirect evidence scan | approximately 10 ms |
| Indirect target audit | approximately 260 ms |

All seven linked slots were zero; runtime population is possible but not established. Videl 0x00230D10 remains an unresolved object-dependent dispatch candidate, consistent with a double load through a receiver and table (owner-reported instruction inspection). No vtable destination inferred; defer object analysis/runtime resolution.

Retained 23063, matched 15320, unmatched 7743, withheld 823, missing 281, recovery 98.20%, agreement 66.43% unchanged. Stage 5 scoped acceptance, Stage 6 partial with residual deferred. Do not expand static transfer scope merely to resolve this case. Stage 7 is now the immediate priority.

## Private staged regression runner

The archived export was recovered and its original SHA-256 and 15601 distinct entries rechecked by the agent. The original ELF did not surface in the Library search; local Git access still failed DNS resolution. No independent latest retail run claimed. The generic opt-in runner `integrations/discovery_regression.py` requires exact input hashes and caller-attested full source revision, hashes the tool, snapshots the ELF, invokes seven actual native CLI modes, validates source union and relationship seeds, compares unique addresses and reports per-stage overlap, pointer-only classes/boundaries, ordinary/delay/shared coverage and indirect evidence. Aggregate output by default; `--include-addresses` adds local residual address sets, no raw words or bytes. Process timings include launch/IO, not comparable to the earlier in-process measurements. Keep output outside the repository. Synthetic CI added; pending.

Example (Windows cmd, paths are placeholders, revision must identify the actual built tool):

```cmd
python integrations\discovery_regression.py --elf-tool build\Release\ee-elf.exe --elf "D:\private\SLUS_214.42" --archive "D:\private\ee_functions(4).json" --elf-sha256 1b213a85a2c305dc0f893c007a502c93e0851d1bb7db6164f9e0b72adb074a16 --archive-sha256 2f7864e3be4a919db38135169809e83396614ce8bda5e63b8292378b2c1a0714 --reference-revision FULL_BUILT_COMMIT_SHA --include-addresses > "D:\private\discovery-regression.json"
```

## Independently reproduced private checkpoint — fb285d8 and interleaved frame refinement

Recovered original ELF and archived export from the private Library via exact file listing. Both SHA-256 hashes equal the recorded pins. Retrieved the owner's source ZIP with Git archive comment fb285d8e7b59dfd8aae60bddb8257959e4725d12, SHA-256 6e17cbdd9ee2120e928e08ecd12389e9227f667da98880bbf19635d7ac14c77f; GCC 14.2/Ninja Release build of ee-elf succeeded locally. Direct Git access still DNS-blocked; the ZIP and connector were used. All seven native CLI modes executed successfully on the original ELF, without modifying the input. Independent local set comparison reproduced the owner metrics: 7881/7863 direct, 11748/11305 frame/leaf, 23886/15320 mixed, 23063/15320 retained, 823/0 withheld, zero conflicts, 281 missing. Source union and relationship seed set exact. This initial reproduction used the native CLI and local aggregate comparison, not the new Python wrapper.

Relationship results: 490447 ordinary, 112696 delay, 603057 combined unique PCs; 55957 shared ordinary, 13399 shared delay PCs; 1280 provisional thunks; 801 node-limited walks. Videl 0x00230D10: 5 ordinary + 1 delay, indirect thunk, no target. Indirect audit 215 mapped slots, 7 invalid, 81 existing retained targets, zero additional. Process wall timings (ms including startup and IO): calls 62.73, patterns 18.11, pointers 57.69, audit 317.32, relationships 1053.31, indirect 11.68, targets 227.03.

Incomplete-flow candidate reason counts (overlapping, not disjoint): unknown selector 2443/0 archived matches; recognized stop 2103/2; missing ordinary 4/0; complex delay 214/5; missing delay and undefined link 0; 19/2 also reached a return. Do not automatically reject unsupported selector paths; the archive is not ground truth. 142 of the 281 missing entries begin with an explicit ADDIU SP allocation and 108 begin with LUI; interleaved setup and delayed RA saves motivated a generic bounded prologue extension.

Local experimental extension on the same pinned source (now committed): 23856 retained, 15444 archived matches, 8412 unmatched, 157 missing; 793 additions (124 matches, 669 unmatched), zero prior retained losses. Recovery 98.99%, agreement 64.74%. Native reference_discovery and Python discovery interchange passed against the locally rebuilt tool; full repository CI pending. Candidate recall improves at the expense of agreement, no claim the unmatched observations are false positives. Next investigate remaining residuals and non-destructive policy tiers; keep raw observations and compare to this checkpoint. No proprietary bytes or address lists uploaded.

### Full pinned runner after the frame extension

At ad41854, the locally tested changed C++ header, CLI source and native/CLI test files matched their Git blob hashes. The exact committed Python runner (blob e4cd454f40edbfab48c655cb4ac5d277edc281e3) executed all seven modes against the pinned original inputs, validating the source union and relationship seeds. Tool SHA-256 57e0e7eab97cd473c3c081bb8c59d2db012cfc2454f497b84cba22a87635c10e. Results: 13798 frame/leaf union (12686 matches, 81.32% recovery), 24679 mixed union, 23856 retained (15444 matches, 157 missing), 823 withheld (0 matches), zero conflicts. Relationship coverage: 506996 ordinary, 116136 delay, 623044 combined, 63040 shared ordinary, 15059 shared delay, 803 node-limited walks, 12474 ordinary-entry/223 delay-entry relations, 1324 provisional thunks. Indirect targets unchanged. Full Python runner wall times including process IO: calls 64.114 ms, patterns 32.733, mixed pointers 114.686, audit 316.131, relationships 1169.6, indirect 16.132, targets 214.376. Stage 7 initial runner CI 47706879894 passed both platforms.

A conservative non-destructive review profile is now provided by the regression runner. It selects only retained pointer-only incomplete walks with at least one nonrecognized selector stop and no other recorded boundary reason (including observed returns or unresolved transfers). Selection uses the audit evidence alone, not membership in the comparison archive. The name selector_stop_only does not assert architectural illegality; decode statuses may reflect reference coverage limits. It does not alter native dispositions or walk seeds. Local run of the modified runner on the same pinned build: 2412 review candidates, zero archived matches; alternative remaining set 21444 candidates/15444 matches/6000 unmatched, 98.99% recovery and 72.02% agreement. All 2412 remain in the retained audit; this is a comparison profile, not an accepted filter. Optional private report contains their addresses; no private addresses/bytes committed. Test synthetic positive and negative reasons. Continue investigation of 157 missing entries and other weak evidence without optimizing solely to the archived inventory.

### Stage 7.3 aligned argument-setup tail stubs

Local pinned original ELF/export hashes reverified. Built the exact changed native source atop the fb285d8 ZIP with prior verified overlays (GCC 14.2/Ninja). Native reference_discovery and Python CLI interchange passed; all seven native modes passed the pinned runner. Local variant based on f8be3eb (precommit revision recorded in private report). 79 new retained observations (73 archived matches, six unmatched), no previous retained candidates lost. Direct 7881/7863 unchanged; pattern union 13877/12759; mixed 24758/15517; retained 23935/15517, unmatched 8418, missing 84, recovery 99.46%, agreement 64.83%; withheld 823/0, zero conflicts. Selector-only review remains 2412/0; alternative remaining 21523/15517 (72.09% agreement, unchanged recovery). Relationship coverage 507470 ordinary/116215 delay/623597 combined, 63063 shared ordinary/15065 shared delay, 803 node-limited, 1403 provisional thunks, 12553 ordinary-entry/223 delay-entry relations. Work remains to investigate the remaining 84; no automatic filtering or proprietary addresses/bytes committed. Full CI pending.

### Stage 7.4 bounded memory leaf and padded boundary extension

Locally tested source variant based on 2ce7d81, GCC 14.2/Ninja; native reference_discovery and CLI discovery interchange passed, followed by all seven modes in the pinned runner on the original ELF/export. Pattern union 14731/13399, mixed 24956/15550, retained 24133/15550, unmatched 8583, missing 51, recovery 99.67%, agreement 64.43%; withheld 823/0, zero conflicts. Increment from tail stubs: 198 retained additions (33 archived matches, 165 unmatched), zero prior retained losses. Selector-only review remains 2412/0; hypothetical remaining 21721/15550 (71.59% agreement, 99.67% recovery). Coverage 508035 ordinary/116352 delay/624299 combined, 63225 shared ordinary/15110 shared delay, 803 node-limited, 1403 provisional thunks, 12640 ordinary-entry/223 delay-entry relations. Higher recovery trades off agreement; do not claim new candidates are independently verified functions. Changed native/test blobs checked against local versions before publishing. Full CI pending. Next review remaining frame prefix and saved-register memory-store cases, and only advance when generic evidence justifies it. No private inputs uploaded.

### Stage 7.5 pre-allocation setup and saved argument-base stores

Local variant based on a00fda3, GCC 14.2/Ninja. Original ELF and export SHA-256 rechecked, both match pins. Native reference_discovery and Python discovery interchange passed with new positive/negative fixtures; seven-mode pinned runner passed. Pattern union 14877/13424, mixed 25096/15570, retained 24273/15570, unmatched 8703, missing 31, recovery 99.80%, agreement 64.15%; withheld 823/0, zero conflicts. Increment 140 retained additions, 20 matches/120 unmatched, zero previous retained losses (both missing and unmatched sets compared). Selector-only review 2412/0, alternative remaining 21861/15570 (71.22% agreement, unchanged recovery). Coverage 509187 ordinary/116586 delay/625684 combined, 64538 shared ordinary/15368 shared delay, 805 node-limited, 1405 provisional thunks, 12855 ordinary-entry/225 delay-entry relations. Changed source and test blob identities checked before publication. Full CI pending; prior leaf extension Linux gate passed. Continue assessing residuals without address-specific rules; no actual alias-safety or exclusive ownership asserted. No private bytes or address lists committed.

### Stage 7.6 embedded identifier evidence and review

Pinned original ELF/export hashes verified; local source variant based on 67cf072, GCC 14.2/Ninja. Native reference_discovery, CLI discovery interchange and private-regression synthetic tests passed, then full seven-mode pinned retail runner passed. Added bounded identifier-like lexical evidence, separate from existing path/prose and disposition. Identifier-stop review 381 candidates/0 archived matches; selector-only 2412/0; deduplicated union 2556/0 (144 incremental). Alternative remaining 21717/15570, 6147 unmatched, 99.80% recovery, 71.69% agreement. Actual retained 24273/15570/8703 unmatched, 31 missing, 823 withheld/0, zero conflicts; all previous residual sets and relationship summary equal to stage 7.5. No automatic pruning. The 31 residuals include branchy code, object-dependent dispatch, additional unusual frame shapes and adjacent/internal return hypotheses; their archive membership alone is not a reason to widen the recognizer. Continue precision investigation and retain explicit limitations. Local source/test blob identities checked before publication; full CI pending. No private bytes or address lists committed.

### Stage 7.7 pointer storage and independent-entry context

Local pinned original ELF/export SHA-256 verified; reused the native Stage 7.6 build with matching committed source overlays. Modified Python runner synthetic test and full seven-mode pinned retail run passed. Actual retained 24273/15570, unmatched 8703, missing 31, withheld 823/0, zero conflicts; all native stage summaries and relationship/indirect counts unchanged. Exact mapped pointer-source storage context: 236 retained candidates/0 archived matches, including 105 array slots and 36 family slots. Incomplete pointer-only storage review 220/0, structured subset 140/0; 115 additional distinct candidates beyond prior combined selector/identifier profile. Combined review 2671/0, alternative remaining 21602/15570, 6032 unmatched, 99.80% recovery and 72.08% agreement. Independently seeded ordinary-entry observations: 1618 candidates/379 archived matches; delay-entry observations 80/1. Overlap alone is unsuitable for rejection. Lexical interior cross-check found no additional aligned retained candidates inside already observed path/prose/identifier ranges. No changes to native dispositions or relationship seeds; no proprietary address lists committed. Changed Python blobs verified against locally tested files. Stage 7.6 Linux CI 47710119487 passed, Windows pending at initial check; new full CI pending. Next assess review tiers and residuals rather than indiscriminately pruning.

### Stage 7.8 detailed stop reasons and evidence tiers

Local variant on 5e02e68: original pinned ELF/export hashes verified by full runner, GCC 14.2/Ninja. Native reference_discovery, CLI discovery interchange and private-runner synthetic tests passed; full seven-mode retail run passed. The initial synthetic unknown-selector fixture accidentally selected TGEU; corrected to an actual unknown selector before passing. Stages, relationship summaries/counts, thunk count, indirect summary, review profiles and all private residual address sets equal to Stage 7.7. Native retained 24273/15570, 31 missing; review 2671/0; recovery 99.80%. Disjoint evidence tier candidates/matches: ELF/direct 7881/7863; entry pattern 6996/5561; pointer return 3010/1912; pointer unresolved 319/126; bounded 1337/103; other incomplete 2059/5; review 2671/0. Among 2059 unreviewed incomplete candidates, recognized stops 1847/1, exception effect 1679/1, rejected transfer fields 163/0, system context 5/0, complex delay 209/4, missing ordinary 4/0, unknown-selector aggregate 25/0 (unknown 17, outside support 9; overlapping candidate groups), returns observed 17/0. Do not treat exception metadata or rejected fields alone as data; no new exclusion. Changed source/test blobs matched locally tested versions. Full CI pending; prior storage-context Linux CI passed. Remaining open: independent validation outside this retail image and practical evidence-consumption policy, rather than forcing 100% archived recovery or arbitrary precision. No private bytes/addresses committed.

### Stage 7.9 small-scalar corroboration

Verified local changed-source baseline blob identities against 63687a3 and both pinned private input hashes. GCC 14.2/Ninja build, native reference_discovery, CLI discovery interchange, synthetic private runner, and full seven-mode local retail runner passed. Small-scalar review 83/0 archived matches, 63 incremental over combined review; extended union 2734/0, hypothetical remaining 21539/15570, 5969 unmatched, 99.80% recovery, 72.29% agreement. All native stages, relationships, relation counts, thunk count, indirect results, original review profiles/tiers and previous private residual sets exactly equal Stage 7.8. An exploratory exception-group breakdown found that the largest stop classes are trap/arithmetic-overflow metadata rather than demonstrated exceptions; one archived match would be lost by blanket exclusion. No such filter introduced. Local wall times including process startup/IO (ms): calls 64.063, patterns 64.741, mixed pointers 114.733, audit 366.323, relationships 1218.318, indirect 16.031, targets 264.714. Native changes tested locally before commit; source revision in local private variant report denotes base commit, not a built checkout of that SHA. Source/test blobs checked before publication. Stage 7.8 Linux CI 47711207880 passed, Windows initially pending. New CI pending. No private bytes/addresses committed.

### Stage 7.10 archive-independent consumer review

Using the exact locally built native Stage 7.9 tool, both the new consumer CLI and refactored seven-mode runner passed on the original pinned ELF. Synthetic runner including consumer CLI and mismatched input hash rejection passed. Consumer output 25096 unique audit records, 24273 retained, 823 withheld, no conflicts; original review 2671 and extended review 2734. Exact equality verified between consumer flagged addresses and private extended profile, tier counts, complete prior regression summaries and residual sets (excluding revision/timings); no raw instruction words in export. The consumer does not read or require the archived inventory. Native executable SHA-256 1bf79f9034341b5e785b8581728914e25c94939203edb9c0c17bc65b2c002ae7. Changed script/test blobs checked before publication. Full CI pending. Recommended consumer handling is scheduling and advisory review rather than pruning; production integration remains out of scope. No private report or executable committed.

## Scoped closure

The [final discovery acceptance report](../validation/discovery-acceptance.md) at implementation baseline 884e46a reconciles the stage checklist and all final local/CI evidence. Both latest CI runs passed both platforms. A final pinned USA seven-mode run reproduced every previous metric and private residual set, excluding revision and elapsed timings; synthetic private regression also passed again. Consumer smoke tests on Europe, Europe beta, Japan and USA all passed, with exact source-union/seed checks; no independent accuracy claim for the other builds. The original 18 unmatched direct-call entries were reviewed via source counts and entry context, all remain provisional and none review-flagged. Scoped stages 4 and 7 accepted; static Stage 6 validated, dynamic residual deferred. Earlier pending notes are historical. Further work requires independent evidence rather than maximizing archive overlap.

### Stage 6.2 dynamic continuation — private table installation probe

Stage 6.2 refined private native scan (757b61b header blob 9540186adcb2da4450a9f0887bcf5dee4a3032b4 and Stage 6.1 blob 31e198327a0ceb10169d6257f731591a214ca157 verified, fb285d8 archive dependencies, GCC 14.2 -O2 warnings-as-errors; not full HEAD build). Four original ELF SHA-256 pins verified. USA: 5898 dispatch sites, 460 shapes, 1338 installations, 788 unique bases, 8524 offset-compatible slot observations, 2082 distinct linked targets, 74 ms. Europe: 5916/470/1326/782/8452/2072, 78 ms; beta: 5874/458/1322/782/8418/2075, 75 ms; Japan: 5902/460/1322/780/8427/2070, 75 ms. All ambiguous-base counts zero. The owner-specified thunk shape correlated with 207 slot observations and 55 distinct linked targets; these are offset compatibility only, not receiver identity or actual runtime destinations. No private raw words/address sets published. CI 47778748732 Linux build failed on another duplicate fixture name, isolated fixture scope in next commit. Full live-source seven-mode regression and consumer validation remain outstanding. Continue stronger provenance/runtime-populated pointer evidence; do not consider Stage 6 complete.

### Stage 6.2 structural table-family probe

Stage 6.2 structural family extension: independently compiled GCC 14.2 -O2 -Wall -Wextra -Werror on recovered fb285d8 archive with verified Stage 6.2 header and new vtable_families.hpp. Four retail SHA-256 pins match. USA: 788 bases, 39473 eligible pair comparisons, 3611 relations (all with differing common slots), 185 participating layouts, 120 ms. Europe/beta: 782 bases, 38557 comparisons, 3461 relations, 182 participating layouts, 122/118 ms. Japan: 780 bases, 38254 comparisons, 3413 relations, 181 participating layouts, 118 ms. In each variant, receiver offset 0 and table offset 44 occur in 203 equal-target relations and 23 different-target relations involving 17 distinct linked targets across differing pairs. This supports structural method-variation research, not cross-build address identity, character naming, class hierarchy or receiver-specific target resolution. New native/CLI fixtures and CI pending. Previous 7539840 Linux CI passed; Windows failed C4456 (shadowed interleaved fixture variable); renamed to vtable_store_words. Full live-source regression still pending.

### Stage 6.3 initial private pointer assignment probe

Stage 6.3 initial native header probe at e890bfa: exact pointer_assignments.hpp blob 9afd10f145ca8ee3dca47508fb3983570445d2ba and loaded_transfers.hpp blob 47d0965477e8ee104f50c1ab5cbad38657569bca match local GCC 14.2 -O2 -Wall -Wextra -Werror overlay build on fb285d8 archive. Four ELF hashes verified. USA: 2468 constant store bases, 253 retained slots, 254 stores, 248 executable-valued stores, 187 distinct mapped code values, 241 non-file-backed slots, six unknown stores, no observed conflicting constants; Europe same counts, beta 2434/254/265/254/188/242/11, Japan 2465/253/254/248/187/241/6. All four: seven legacy writable indirect slots, one exact store to one slot, unknown value; zero executable-valued stores to those legacy slots. Scan 62–72 ms. Linux CI 47780731065 passed, Windows pending at inspection. Family CI 47780011486 passed both platforms. Full HEAD build and seven-mode retail regression still outstanding.

### Stage 6.3 bounded indirect consumer probe

Stage 6.3 bounded consumer probe at 5a2a665: local native header blob e5c89d8b1878c9af0a5f04a42cc5e7c30643f7c8 matches the committed file, GCC 14.2 -O2 -Wall -Wextra -Werror, earlier archive dependency baseline (loaded_transfers.hpp verified). Four pinned ELF hashes verified before the scans. All four now show nine writable indirect slots and nine bounded consumers, seven legacy plus two additional. Two slots have one observed assignment each, both unknown-valued; no executable-valued assignment to these nine slots. USA/Europe/Japan: 255 retained slots, 255 stores, 248 executable-valued stores, 187 distinct mapped code values, 241 non-file-backed slots, seven unknown stores, no conflicting constants. Beta: 256/266/254/188/242/12, no conflicting constants. Scan times 68/77/73/71 ms respectively (USA/Europe/Japan/beta). This is bounded lexical correlation, not execution or complete registration coverage. Initial e890bfa CI 47780731065 passed both platforms. Refined CI 47781370944 pending at observation. Full source revision build and seven-mode baseline comparison remain outstanding. Next finish refined CI and implement optional runtime target evidence correlation; do not invent actual destinations for unresolved consumers.

### Stage 6 dynamic continuation final checkpoint

Exact tracked source e714341 archive downloaded from CI 47782757531 and embedded commit comment verified. GCC 14.2/Ninja Release build, native discovery fixture, three CLI/runner synthetic suites, exact original/current pinned seven-mode regression, four consumer exports, sixteen new static scans and four synthetic null-target runtime adapter bundles passed. Every original/current report field except revision/tool hash/timings and all twelve private residual sets exactly equal. All four ELF hashes and archived export pin verified. Current tool SHA-256 6169ed67a8c6f55a8b80eeab7036fcb9b002d55c8a8567695c0a001eba08a996. See [final acceptance](../validation/discovery-acceptance.md) for full aggregate table and source provenance. CI 47782478684 and 47782757531 passed both platforms. No authentic runtime trace or private address lists published. Stage 6 implementation scope closed.


## Post-CA1–CA5 private four-build regression — 2026-12-08

Owner-requested local rerun on four Library ELF variants. Exact tracked-source baseline [4c88278](https://github.com/twist84/EmotionEngine-Reference/commit/4c8827855a90bfdfd343c58e61c3f94fe8f096b0), CI archive 16171686271 (SHA-256 0c58564002b53b8b211684671f8370523149e775897f74cf134a876fd1cf7b3f independently verified, embedded Git archive comment verified). Git transport DNS unavailable. Reconstructed the current ee-elf translation unit at [07fab9d](https://github.com/twist84/EmotionEngine-Reference/commit/07fab9de91a22f7f4aada70156bc1aa7269c6c1d) by applying the exact comparison patches for all nine changed compilation dependencies (discovery.hpp, elf.hpp, gp.hpp, dvp.hpp, elf_json.hpp, erx.hpp, mips_relocations.hpp, src/elf.cpp, src/cli_output.hpp); all nine resulting Git blob identities matched current HEAD. Ninja dependency inventory checked; intervening CMake changes are test-only. This is a source-equivalent ee-elf target build, not a full current repository checkout or build. Both GCC 14.2.0 Release strict builds succeeded. Baseline tool SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52; current tool SHA-256 03f494a851b87ea9c1a4c191d0e8f2bc400b92e1d28c6fe76a05bbb5667b4c09. Original USA ELF and archived export hash pins verified; archived export 15601 unique entries. All four inputs hashed locally. All seven native modes ran on each build, source union and relationship seeds validated, then all 28 baseline/current raw JSON byte comparisons passed (not just aggregate counts).

| Metric | USA | Europe | Europe beta | Japan |
| --- | ---: | ---: | ---: | ---: |
| Direct | 7881 | 7889 | 7864 | 7871 |
| Frame/leaf union | 14877 | 14862 | 14830 | 14833 |
| Mixed union | 25096 | 25277 | 24905 | 24801 |
| Retained | 24273 | 24294 | 24107 | 24638 |
| Withheld | 823 | 983 | 798 | 163 |
| Conflicts | 0 | 0 | 0 | 0 |
| Extended advisory review | 2734 | 2740 | 2695 | 2985 |
| Combined unique PCs | 625684 | 625390 | 623447 | 625819 |
| Thunk candidates | 1405 | 1403 | 1391 | 1399 |
| Node-limited walks | 805 | 799 | 786 | 784 |

USA retained matches 15570/15601 (99.80% archived recovery; 64.15% agreement), 8703 unmatched, 31 missing, withheld matches zero, all aggregate metrics unchanged from prior acceptance. All four builds have seven static loads, eight absolute switch tables, 215 mapped slots, seven invalid slots, 81 unique targets already present and zero additional targets. No matching archived inventories supplied for non-USA variants; no cross-region accuracy claim. Byte parity validates the effect of the reviewed name-lookup/CLI changes on these four inputs, not exhaustive correctness. No retail bytes, raw reports, private address inventories or production changes published.

## Phase M8 — Private four-build native parity and declared-frame review (2026-12-08)

Recovered the owner Library archive All PS2 SDBZ ELF files.zip; SHA-256 cac25790dfc8f25314b2b391f93213643e9dbc57ba88712f7fef340e3d5219e3, CRC clean. All four ELF SHA-256 pins match the prior private parity record. Exact final M6 native source archive 16200719319 SHA-256 4affb253c09bb111e82b81ad88c6b866712b7d5b746eddfa1db9cff72b42e813, outer/inner CRC and embedded 9db6e0b962568df8218188b7146e14ac3b475b20 revision verified. Local existing strict GCC 14.2 C++23 -O1 ee-elf binary used for M7 native generation (SHA-256 5ee1165e290c1d523d1d41d3d4023d8af974c833a6fe0c48b52e2871ad3cd34e); all archive include entries and src/elf.cpp rechecked against local source (169 archive entries, including directories). GitHub comparison confirms only docs, tests and peer workflow changes between final M6 and 4ee8736f. No fresh full repository build claimed.

Fresh local execution of all seven modes (--calls-json, --entry-patterns-json, --mixed-pointer-entries-json, --mixed-entry-audit-json, --entry-relationships-json, --indirect-evidence-json, --indirect-target-audit-json) on each exact original input; all 28 reports parse as version 1, output SHA-256 identical to previous private 07fab9de91a22f7f4aada70156bc1aa7269c6c1d parity record. No report-content changes detected. New --eh-frame-json queries ran independently on all four, each EABI64 profile raw flags 0x20924000 and missing_section, no declared FDE inventory. Fresh aggregate audit counts:

| Metric | USA | Europe | Europe beta | Japan |
| --- | ---: | ---: | ---: | ---: |
| Retained | 24273 | 24294 | 24107 | 24638 |
| Withheld | 823 | 983 | 798 | 163 |
| Conflicts | 0 | 0 | 0 | 0 |
| Legacy output digest matches | 7/7 | 7/7 | 7/7 | 7/7 |

All earlier per-mode counts and residual observations preserved by exact output digest parity; no new production scan or re-run of the prior archived production crosswalk. The private aggregate-only M8 report retains input/output/tool digests and historical crosswalk counts clearly labelled (SHA-256 182fb7ac6026ab4726db8b01f3fd457b61ff87dace43ad6dbb1b85ec8770830a). No raw addresses or game data published. Rust unavailable locally; no private retail input sent to GitHub CI or external service; no actual Zword retail discovery comparison claimed. M7 synthetic result remains distinct. Existing private cross-build candidate reconciliation and fingerprint observations are not new accuracy evidence. [M8 scoped acceptance](../validation/phase-m8-acceptance.md) covers native parity and declared-frame scope only.
