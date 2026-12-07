# Scoped EE discovery acceptance

Implementation baseline: [884e46a](https://github.com/twist84/EmotionEngine-Reference/commit/884e46a5564f92958737db3f3a63068efefbfcd2), 2026-12-06. Phase F remains accepted at its original 16/16 scope. This is a separate post-F static discovery milestone, not a complete function inventory, emulator or production integration.

## Evidence and acceptance

| Stage | Status | Acceptance boundary |
| --- | --- | --- |
| 0 — Empty linked tables | Accepted | Synthetic valid/malformed ELF and original retail parser regression |
| 1 — Intraprocedural flow | Accepted | Bounded independent walks, separate direct call targets and provisional continuations, ordinary/delay distinction |
| 2 — Structural entries | Accepted | Frame/leaf/prefix/tail-stub observations, positive and negative fixtures, measured private recovery |
| 3 — Pointer sources | Accepted | Unique mappings, raw slots, arrays, fixed-stride families, opt-in mixed WAX |
| 4 — Data/flow discrimination | Accepted within advisory scope | Existing data dispositions, separately mapped lexical/scalar/storage observations and non-destructive review sets; no ground-truth code/data classifier |
| 5 — Shared bodies and thunks | Accepted within static scope | Independent ordinary/delay memberships and provisional thunk evidence; no exclusive ownership |
| 6 — Indirect transfers | Accepted within bounded static and optional runtime-evidence scope | Linked slots/switches; two-load object dependencies; table installations and structural families; writable-slot assignments/consumers; optional normalized runtime correlation; pinned regression and cross-build validation |
| 7 — Private staged comparison | Accepted within pinned SDBZ scope | Exact input identities, all seven modes, candidate and coverage summaries, residual sets and archive-independent consumer export |

The library and CLI synthetic fixtures and consumer package remain the independent development gate. Latest [native scalar-evidence CI](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47711761263) and [consumer-export CI](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47712010713) both passed Linux and Windows. [Detailed stop reasons CI](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47711207880) also passed both. No new physical-console testing is claimed.

## Reproduced final retail checkpoint

Original SDBZ USA, SLUS_214.42, and archived comparison export from the private Library; both exact hashes verified again by the runner. GCC 14.2/Ninja local build based on the fb285d8 source ZIP and verified changed-file overlays. Native source at 305e49a; current exporter and regression script blob identities match 884e46a. Tool SHA-256 1bf79f9034341b5e785b8581728914e25c94939203edb9c0c17bc65b2c002ae7. Direct Git access remained unavailable in earlier sessions. Local synthetic private regression (including exporter and incorrect pin rejection) passed again. The final seven-mode comparison at 884e46a reproduced every prior report field except recorded revision and elapsed timings, including exact private residual sets.

| Stage | Candidates | Archived matches | Unmatched | Recovery | Agreement |
| --- | ---: | ---: | ---: | ---: | ---: |
| Direct/ELF | 7881 | 7863 | 18 | 50.40% | 99.77% |
| Extended structural union | 14877 | 13424 | 1453 | 86.05% | 90.23% |
| Mixed union before dispositions | 25096 | 15570 | 9526 | 99.80% | 62.04% |
| Retained | 24273 | 15570 | 8703 | 99.80% | 64.15% |
| Hypothetical remaining after extended review | 21539 | 15570 | 5969 | 99.80% | 72.29% |

Archived denominator is 15601 unique entries from an earlier production export, not independently verified functions. Missing 31, withheld 823 (zero archived matches), conflicts zero. The 2734 flagged retained candidates are all unmatched against this archive; the export does not remove them. Original combined review 2671. Neither agreement nor recovery is ground-truth precision/recall. The extended review is advisory and has not been validated against another annotated inventory.

| Final relationship or transfer observation | Count |
| --- | ---: |
| Ordinary PCs | 509187 |
| Delay PCs | 116586 |
| Combined PCs | 625684 |
| Shared ordinary PCs | 64538 |
| Shared delay PCs | 15368 |
| Node-limited walks (no partial membership) | 805 |
| Provisional thunk candidates | 1405 |
| Absolute / relative guarded switch sites | 8 / 0 |
| Mapped switch slots / distinct mapped targets | 215 / 81 |
| Array-corroborated targets | 81 |
| Additional indirect target addresses outside audit union | 0 |
| Static linked load sites / invalid linked slots | 7 / 7 |

All seven load slots contain zero in the linked image; runtime population remains a hypothesis. All 81 distinct switch targets are already in the retained union; only eight match archived function-entry addresses, consistent with case destinations not necessarily being functions. Relative-table support has synthetic coverage but no observed sites here. Videl's known object-dependent thunk retains five ordinary PCs and one delay PC; no destination invented.

The initial 18 direct-call-only unmatched entries remain retained: 126 mapped JAL occurrences, 11 observed ordinary incoming entry roles and two delay roles from independently seeded walks; five with neither. Fifteen completed relationship walks all share ordinary and delay PCs with other walks; three node-limited. No lexical/scalar/storage review flags. These are ambiguous candidates with actual source evidence, not confirmed false positives; no deletion.

Final process wall timings including launch and I/O (ms): direct 64.138, patterns 64.629, mixed pointers 64.507, audit 315.924, relationships 1217.875, indirect evidence 15.990, targets 264.538. Machine-specific; earlier in-process timings are not comparable.

## Cross-build smoke validation

The owner-provided private archive All PS2 SDBZ ELF files.zip contains the original USA, European retail, European beta (2006-05-02) and Japanese executables. Each ELF was extracted locally only and the consumer exporter was run with its exact SHA-256. The USA member matches the established pin. No changes to the executable or proprietary uploads.

| Variant | Bytes | Retained | Withheld | Conflicts | Extended review | Consumer wall s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| USA SLUS_214.42 | 4196528 | 24273 | 823 | 0 | 2734 | 2.850 |
| Europe SLES_541.61 | 4210480 | 24294 | 983 | 0 | 2740 | 3.336 |
| Europe beta SLES_541.61 | 4180784 | 24107 | 798 | 0 | 2695 | 2.738 |
| Japan SLPS_256.42 | 4184624 | 24638 | 163 | 0 | 2985 | 2.980 |

Additional input SHA-256 pins: Europe 9fd07e1678978ae283471cb4d0ad6a9bf31e14f3bc69be6786498ae6a4c96d50; beta 80499dc1456e57ce939b150520069b413a6c9b18e529bb2cc8e608c48c031bd0; Japan 5673b96b70c848fe697621bf6801dfa8ff42c887ac09903f9ab722d6aab76423. All passed exporter source-union, disposition and relationship-seed consistency checks. These are related builds of one game, not independent titles or labeled inventories. Only USA has the archived overlap comparison. Counts and elapsed times are not evidence of accuracy on the other variants.

## Consumer use and unresolved work

Use the archive-independent candidate review export to order investigation, retaining every record and its provenance. Prefer explicit/direct then structural and returning pointer evidence for initial work; defer unresolved, bounded and review-flagged candidates for suitable independent checks or runtime observations. No automatic pruning or mandatory dependency. See [discovery](../analysis/discovery.md), [interchange](../interchange.md), [private regression history](../analysis/sdbz-discovery-regression.md).

Remaining 31 archived entries, 8703 unmatched retained candidates, dynamic indirect resolution, stronger code/data distinction and complete ownership/reachability remain unproven. Avoid fitting patterns to individual addresses or increasing archive agreement without independently useful evidence. Further discovery accuracy work should use a genuinely distinct executable with independently checked boundaries or runtime provenance, not simply more related builds. No production repository modifications or hardware accuracy claims. The scoped milestone is closed; any expansion is a new evidence-driven research task.

## Stage 6 dynamic continuation — final acceptance (2026-12-07)

Implementation and exact locally built source baseline: [e714341](https://github.com/twist84/EmotionEngine-Reference/commit/e714341d513f2c8663ef2ff8262dd8155b18ec3b). This completes the previously deferred Stage 6 implementation scope, not proof that every dynamic transfer has been resolved.

| Batch | Accepted evidence |
| --- | --- |
| 6.1 Object-dependent dispatch | Bounded lexical two-load dependencies, copy provenance, signed offsets and unknown roots/targets; positive/negative/limit fixtures |
| 6.2 Table layouts and families | Exact mapped installation evidence, observed zero prefixes, offset-compatible linked slots, shared/differing method slots; no type or ABI identity inferred |
| 6.3 Runtime-populated pointer investigation | Bounded lexical stores and consumers, exact writable linked/zero-fill mapping, conflicting and unknown values, legacy load observations preserved |
| 6.4 Optional runtime correlation | Version-1 input compatibility; receiver/read observations, exact source PC/word/register gating, address/value consistency, explicit conflicts/unknowns, retained native reports and recomputation in validator |
| 6.5 Final validation | Exact-source local native/CLI fixtures; baseline and current pinned seven-mode reports with exact private residual-set equality; four consumer exports and four new static scans per image; four synthetic null-target correlation bundles |

Cross-platform CI passed for 6.1 (47714739910, 47714920597), final 6.2 (47780011486), 6.3 (47780731065, 47781370944), 6.4 (47782478684), and the tracked-source archive workflow (47782757531). Earlier fixture failures are recorded in the validation ledger and corrected. No proprietary executable or capture entered CI.

### Exact-source local reproduction

Git network DNS remained unavailable locally. Linux CI produced a tracked-source-only git archive; embedded ZIP commit comment verified as e714341d513f2c8663ef2ff8262dd8155b18ec3b. GCC 14.2, Ninja Release, C++23, -Wall -Wextra -Wpedantic -Werror. Built ee-elf, ee-hw and ee_discovery_tests. Native discovery fixture generation, test_discovery_interchange.py, test_discovery_evidence.py and test_discovery_regression.py passed. Current ee-elf SHA-256: 6169ed67a8c6f55a8b80eeab7036fcb9b002d55c8a8567695c0a001eba08a996.

Compared with the original 4eda22a3bcea2a1a5dc8be00f1fe30404d3e643f implementation: repository compare confirms unchanged legacy native headers and regression/review scripts. Reconstructed its original src/elf.cpp by removing only the added Stage 6 CLI functions/options/includes, verified exact Git blob 2760d991d39e6e4de8cd6892deb8071974a24a5f, and compiled with the same GCC flags and unchanged dependencies. Ran the full seven-mode runner on both binaries with the pinned original USA ELF and archived inventory. Every report field was exactly equal except reference_revision, tool_sha256 and wall_ms_including_process_io, including all twelve private residual address sets. Independently checked the 2734 retained consumer review addresses against the private extended review set: exact equality. No new candidate dispositions, seeds, PC coverage, or ownership changes.

### Final cross-build static and consumer observations

| Variant | Dispatch sites | Shapes | Installations | Unique table bases | Compatible slots | Family relations | Pointer slots | Indirect consumers |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| USA | 5898 | 460 | 1338 | 788 | 8524 | 3611 | 255 | 9 |
| Europe | 5916 | 470 | 1326 | 782 | 8452 | 3461 | 255 | 9 |
| Europe beta | 5874 | 458 | 1322 | 782 | 8418 | 3461 | 256 | 9 |
| Japan | 5902 | 460 | 1322 | 780 | 8427 | 3413 | 255 | 9 |

All four exact SHA-256 pins were verified; native CLI scans, archive-independent consumer exports, and supplied-ELF validation of synthetic null-target correlation bundles passed. Consumer dispositions and extended review counts equal the earlier cross-build table. Original seven legacy writable indirect slots remain; two additional lexical consumers in each build. Two slots per build have a single observed unknown-valued assignment; no actual destination for these consumers established. The owner-specified USA thunk dependency was automatically recovered. Receiver offset 0 / table offset 44 has 207 offset-compatible slot observations, 55 distinct linked targets, 203 equal-target and 23 different-target structural family relationships with 17 distinct implementations among differing pairs, in all four variants. These aggregates support investigating method variation, not naming characters, establishing inheritance, or asserting receiver-specific targets. Same aggregates do not establish cross-build address identity.

### Remaining evidence boundary

Real runtime captures were not supplied. Retail adapter smoke inputs deliberately sampled only static source PC/word/register with null target; they are synthetic test requests, not gameplay observations. Directed synthetic fixtures cover actual correlation field consistency, contradictions, duplicate events, bad ELF identity and malformed fields. No complete dynamic target coverage, receiver identity, dominance, function ownership, or hardware-accuracy claim. Obtaining authentic runtime observations or independently annotated additional titles is future evidence collection rather than an outstanding implementation requirement. Phase F remains 16/16; stages 0–7 are accepted within their documented scopes. No private raw bytes, address inventories or generated private reports were published.
