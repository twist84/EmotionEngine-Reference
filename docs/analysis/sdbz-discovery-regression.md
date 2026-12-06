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
