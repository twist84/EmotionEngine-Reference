# Cross-build discovered function comparison

2026-12-08, owner-requested. Native C++23 tool `ee-compare-functions` uses the existing mixed WAX audit and 256-node intraprocedural candidate walks; all signatures are compared as full vectors, not hash-only equality. Mask only J/JAL absolute destination bits; preserve traversal topology, delay execution and words, other instruction operands and raw-word variants. Call targets are placeholders, not semantic matches. Exclude incomplete walks and node-limited walks from equality groups while reporting their addresses separately. Retain same-build duplicates and short groups. Four-word threshold is a review convention, not calibrated confidence. No inferred ownership, code/data verdict, or exclusive match.

## Private original retail variants

Local GCC 14.2 strict -O2 build of new tool against the reconstructed source-equivalent ee-elf dependencies used in the post-review parity run. Directed synthetic CLI test passed (relocated call, unchanged leaf, changed literal/delay, deterministic serialization, malformed input and entry accounting). Integrated build/install/test gates pending. Four images in order USA, Europe, Europe beta, Japan; private report not published. Wall time 4.10 s; peak RSS 143544 KiB. No private address lists or code included.

| Metric | USA | Europe | EU beta | Japan |
| --- | ---: | ---: | ---: | ---: |
| Retained | 24273 | 24294 | 24107 | 24638 |
| Eligible | 18479 | 18444 | 18398 | 18381 |
| Node-limited | 805 | 799 | 786 | 784 |
| Incomplete | 4989 | 5051 | 4923 | 5473 |

44854 normalised groups: 38290 present in one image, 836 in two, 356 in three, 5372 in four. Of the latter, 4412 have exactly one member per image and at least four words; 1386 have a single exact raw-word variant and 3026 differ only in masked direct-transfer fields. 3977 of these 4412 have no pointer-only member. These counts are signature-group observations, not verified semantic matches.

| Pair | Exact unique non-short | Normalised-only unique non-short |
| --- | ---: | ---: |
| USA / Europe | 2821 | 2128 |
| USA / EU beta | 1441 | 3159 |
| USA / Japan | 1477 | 3095 |
| Europe / EU beta | 1399 | 3101 |
| Europe / Japan | 1475 | 3087 |
| EU beta / Japan | 1451 | 3140 |

Pairwise counts can include groups ambiguous in a third image. Unmatched means no equal signature under this narrow policy, not a region-exclusive function. No broad immediate masking, call-graph reconciliation, register allocation or instruction scheduling normalisation yet. Future matching should improve discriminating evidence without forcing correspondences.

## Context refinement — 2026-12-08

Additive `--context` mode uses fixed non-short, non-pointer-only anchors unique in every supplied image. Compare exact observed incoming/outgoing direct-call anchor evidence with positional call ordinals inside each original shape group, retaining duplicate multiplicity. Synthetic swapped-target duplicate leaf fixture passed strict local GCC 14.2 compilation and CLI assertions, including no-anchor and deterministic-output controls. All four private ELFs ran in 5.33 s, peak RSS 146548 KiB; after removing context, original report exactly equal. 3977 anchors, 3695 emitted partitions. 387 unique partitions spanning all four images from same-image-duplicate base groups (249 non-short, 138 short); incoming-only 250, outgoing-only 96, both 41. Five further unique duplicate partitions span three images. 2792 original nonduplicate all-four groups have equal nonempty context (2694 non-short). 80 ambiguous partitions span all four, one spans three. Do not add short partitions to the original non-short count. No transitive promotion, no unobserved-call equivalence, no address/literal masking added. New integration gate pending. No private addresses or executable contents published.

## Linked-text address refinement — 2026-12-08

Optional `--addresses` matches ordinary adjacent LUI and same-register ADDIU/ORI pairs when a uniquely file-backed aligned 128-byte window contains the same NUL-terminated printable text (8–127 bytes, at least four letters). Require unique observed low-half incoming edge and no delay-slot overlap or low-half entry. Mask only both 16-bit immediate fields, retaining pair positions, other operands, graph and exact text identity. This excludes nonadjacent/different-register materialisation, non-text data, unaligned strings and partial windows; matching is not semantic or relocation proof. Strict local GCC 14.2 build, standalone header compile and directed CLI tests passed, including signed low-half carry, changed text, unmapped address and unchanged default output. Four private ELFs: 42 distinct text values, one cross-image group, unique across all four with distinct original shape groups and no pointer-only member; 4.66 s wall, 147292 KiB peak RSS. Removing the new section leaves the previous context report exactly equal. No retail bytes or text exported. Integrated gates pending.

## Incoming-anchor modified-body similarity — 2026-12-08

Optional `--similar` shares fixed anchor extraction with context refinement. Non-pointer-only candidates from non-complete-unique base groups, identical nonempty incoming caller-anchor/ordinal vectors, one per image and at least two different base shapes. LCS over observed walk-order ordinary/delay words excluding zero NOP, masking J/JAL fields only; every pair must share at least eight words and >=80% of longer non-NOP length. 64M aggregate cells, no transitive promotion or all-pairs corpus search. Strict local GCC 14.2 build, standalone header compile and synthetic changed-literal/identical-context positive (90%), unrelated-body negative, deterministic and prior-output parity passed. Four original ELF inputs: 1183 incoming contexts, 1055 compared buckets, 47160751 DP cells, 855 all-four and one three-image similarity partition; all 855 are disjoint from previous all-four unique shape/context/address groups and all USA members occur in archived production entries. 342 all-four partitions have minimum score >=95. Combined non-short four-image groups: 4412 base, 249 context, one linked-text, 855 similarity = 5517 (22068 distinct image/entry coordinates), 4867 USA archived matches (3794+217+1+855); separately 138 context short groups. Full combined run 4.57 s, 147164 KiB peak RSS, all previous report fields exactly equal. Counts are candidate evidence, not independently verified correspondences; archive membership corroborates entries, not cross-region identity. No private address lists or code published. Integrated gate pending.

## Extended walk comparison — 2026-12-08

Optional `--max-nodes=256|512|1024` keeps 256 as the default and the discovery audit policy unchanged. Larger comparison walks use explicit aggregate caps: 32M mapping work per image, 64M signature words, 256M similarity DP cells. Initial runs with old ceilings refused (512 similarity cells, 1024 aggregate discovery); no partial reports emitted. Strict GCC 14.2 -O2 local compilation and complete synthetic CLI test passed, including 300/600 linear-node fixtures, deterministic output and invalid/repeated option refusal. Four private images, all optional sections enabled; 256 report byte-identical to prior comparison. No full current-tree build or proprietary publication.

| Metric | 256 | 512 | 1024 |
| --- | ---: | ---: | ---: |
| Eligible across four | 73702 | 75641 | 76404 |
| Node-limited across four | 3174 | 1159 | 371 |
| Incomplete across four | 20436 | 20512 | 20537 |
| Fixed anchors | 3977 | 4011 | 4020 |
| Non-short unique base groups | 4412 | 4454 | 4464 |
| Non-short unique context duplicate groups | 249 | 254 | 254 |
| Unique linked-text groups | 1 | 1 | 1 |
| Unique all-four similarity groups | 855 | 899 | 997 |
| Deduplicated all-four non-short union | 5517 | 5608 | 5716 |
| New disjoint groups vs 256 | 0 | 91 | 199 |
| Prior groups lost vs 256 | 0 | 0 | 0 |
| Conflicting member coordinates | 0 | 0 | 0 |
| USA members in archived inventory | 4867 | 4950 | 5056 |
| DP cells | 47160751 | 85166689 | 145713028 |
| Wall seconds | 4.85 | 5.49 | 6.33 |
| Peak RSS KiB | 147168 | 174800 | 201452 |

At 1024 eligible per image 19154/19124/19076/19050, node-limited 102/89/85/95, incomplete 5017/5081/4946/5493 (USA/Europe/beta/Japan). Coordinate-set comparison (not ordinal comparison) confirms all 5517 prior groups remain and all 199 additions are disjoint from prior groups. All counts provisional, not semantic proof or an independently verified function inventory. Address and similarity Linux/sanitizer gates passed, Windows pending at inspection. New integrated gates pending. Next investigate cautious iterative anchors with provenance and non-conflicting assignments; no automatic promotion to discovery ground truth.

## Iterative anchor refinement — 2026-12-08

Opt-in `--iterate` enables context/address/similarity reports and runs up to eight synchronous rounds of exact same-shape incoming/outgoing anchor-context partitioning. Only full-image, unique, non-short, non-pointer-only groups can promote. Reserve complete unique base, address, similarity and first-round context coordinates; partition all members before reservation checks, not only unassigned members. First-round matches are seeds, later rounds disjoint new provisional correspondences. 32M observation work cap; exhaustion refuses before JSON. No same-round feedback or semantic-proof claim; initial incorrect anchors may propagate and assignments are not revoked by later evidence. Strict local GCC 14.2 build and standalone header compile passed on the reconstructed dependency tree. Complete synthetic CLI suite passed, including swapped two-level duplicate chains, collapsed incoming context negative, deterministic output and unchanged earlier sections. Four original ELFs at 1024 nodes: 4020 initial anchors, rounds 254/45/9/5/4/0 promotions, converged in six, work 2649320. Round-one 254 are existing context groups; 63 new groups are disjoint from the previous 5716 non-short groups and short groups, with zero reused member coordinates. Combined 5779 groups, 5110 USA entries in archived inventory (54 of 63 new). All previous report fields exactly equal after removing iteration. Wall time 6.67 s; peak RSS 201452 KiB. No full current-tree local build, private raw data or addresses published. Integrated gates pending.


## Correspondence quality and residual audit — 2026-12-08

Local aggregate audit of the 1024-node iteration report, SHA-256 36e5e1989b38c3be42cb912a41a160707d3bac71aff8b03ed24cce42bb92469e; comparison executable SHA-256 c3773df41a7779076f0515ea7726a6befc922091af61f762b7804e3dcd8c818d. Rechecked all five matcher source/header Git blob identities against the published 69ad73d implementation. Source-equivalent local dependency build, not full current repository build. Original four ELF and archived USA export hashes rechecked; archive SHA-256 2f7864e3be4a919db38135169809e83396614ce8bda5e63b8292378b2c1a0714, 15601 distinct entries. No private coordinates, text or executable bytes published.

Validated the eligible partition, disjoint node-limited/incomplete sets, report-local group membership, nonempty context evidence, initial anchors, strictly earlier-round evidence references, promotion uniqueness and zero reused coordinates in the non-short union. Fresh actual comparison with reversed input order reproduced all groups in each evidence category, including 680 short groups. Four fresh three-image runs, omitting each image in turn, independently reproduced all 5779 projected non-short correspondences (23116/23116 projection comparisons); each projected member had exactly the expected full-three non-short assignment and no competing assignment in that run. This measures robustness to input order and image subset under the same matcher, not independent correctness or semantic identity.

| Evidence | Full four-image groups | USA archived members | Any pointer-only member |
| --- | ---: | ---: | ---: |
| Exact unique non-short | 1393 | 1234 | 145 |
| Transfer-normalised unique non-short | 3071 | 2602 | 299 |
| Initial duplicate context non-short | 254 | 222 | 0 |
| Linked text | 1 | 1 | 0 |
| Modified-body similarity | 997 | 997 | 0 |
| Additional iteration | 63 | 54 | 0 |
| Non-short union | 5779 | 5110 | 444 |
| Short base/context (separate) | 680 | 631 | 258 |

Similarity minimum-score bands 80–84: 95, 85–89: 158, 90–94: 369, 95–100: 375. Context/iteration include 44/20 raw-equal groups respectively; do not equate raw-word equality with callee identity. All 444 pointer-only-containing non-short groups are original shape groups; retain advisory distinction. Archive membership corroborates entry discovery, not regional correspondence. No archive used to create matches.

| USA archived entry disposition | Count |
| --- | ---: |
| Non-short correspondence | 5110 |
| Separate short correspondence | 631 |
| Eligible unassigned after both | 9600 |
| Node-limited | 10 |
| Incomplete walk | 219 |
| Outside retained | 31 |
| Total | 15601 |

Among the 9600 eligible unassigned archived entries, original signature support is one image: 6977, two: 213, three: 313, four: 2097. Of these 9600, 1729 are pointer-only (overlaps the support categories). Across all eligible residuals after both short/non-short assignments:

| Signature support | USA | Europe | Beta | Japan |
| --- | ---: | ---: | ---: | ---: |
| One image | 9255 | 9433 | 9552 | 9520 |
| Two images | 536 | 430 | 383 | 226 |
| Three images | 357 | 264 | 148 | 309 |
| Four images | 2547 | 2538 | 2534 | 2536 |
| Total | 12695 | 12665 | 12617 | 12591 |

Prioritize shared-signature residuals with corroborating context or bounded structural neighbourhood evidence, then modified bodies lacking exact original signatures; use separately labelled partial-image observations for regional coverage. Do not interpret one-image signature support as region-exclusive function identity, use archive membership as matching truth, force one-to-one assignments or simply lower the similarity threshold. The remaining node-limited/incomplete walks are separate coverage work. No matcher changes in this audit.

Extended-walk integrated Linux/Windows 48091445977 and sanitizer 48091445943 passed. Iteration integrated Linux 48092741606 passed; Windows active at audit. Prior similarity Windows completed successfully. Final iteration platform acceptance still pending at inspection.

## Shared-signature neighbourhood and partial-region observations — 2026-12-08

Owner-requested follow-up to the residual audit. `--neighbourhood` uses only the original fixed initial anchors, not promoted or similarity matches, and compares non-short same-shape candidates bracketed by the same nearest preceding/following anchors, each within 4096 bytes. Partition before filtering; reject same-image multiplicity, pointer-only members and reserved complete coordinates. Partial observations remain separate from the complete inventory; first prefer whole-group unique partial signatures then disjoint partial brackets. Earlier optional partial reports may overlap; no exclusivity claim across them. No new anchor promotion. One-million observation bound. Strict local GCC 14.2 compilation, standalone header compile, complete synthetic CLI suite (unique brackets, partial signature, ambiguous duplicate rejection, determinism and old-section parity) passed. Source-equivalent local dependency build, not a full checkout build.

Four private ELFs at 1024 nodes: 63832 observations, 317 additional complete groups (262 identical anchor distances, 55 varying), 287 USA archive matches. 6096 cumulative non-short groups, 5397 USA archive members; separate 680 short groups unchanged. 405 partial observations: 241 two-image whole signatures, 155 three-image whole signatures, nine three-image brackets; 291 USA archived members. Zero coordinate reuse with prior complete assignments or within the new section. All earlier report fields exactly equal. Fresh reversed input reproduced 317/317 complete and 405/405 partial groups. Fresh leave-one-out projected complete matches reproduced in the combined full-group report: omit USA 317/317, Europe 317/317, beta 317/317, Japan 315/317; no competing complete assignments for projected members. The two unreproduced cases remain provisional rather than promoted. Same-matcher robustness is not independent verification; local layout can correlate unrelated repeated code. Runtime 6.89 s, peak RSS 201452 KiB. Executable SHA-256 3432d821edf387d12e2a36020c4642dce880d00cbf7438f3052de69ea1f5394a; private report SHA-256 ed467163b77f25de94bc2c123359ff9caa61ea6f0baccdf7c9feb58b28851757. No proprietary contents or coordinates committed. Iteration Linux/Windows 48092741606 passed. New integrated validation pending. Next investigate modified-body residuals using bounded structural context without lowering the global similarity threshold.

## Modified-body structural residuals — initial projection

Owner authorised resumption after final Phase M acceptance 1180dcdf. Existing similarity requires identical nonempty incoming fixed-anchor context; neighbourhood requires identical original shape. Investigate their residual intersection without relaxing global similarity. First batch adds an internal `src/function_comparison_structure.hpp` projection of the existing complete-walk key: omit the ordinary and delay instruction words only; retain node order, boundary, delay presence, edge count/kind, executes-delay and internal target ordinal or external call placeholder. Exact projected vectors, never hash-only grouping. The helper checks structural record lengths, flag bounds and internal ordinals, not instruction legality or arbitrary externally supplied enum semantics. No caller or output changes in this batch.

Local standalone original fixture compiled with GCC 14.2 C++23 -O2 and Clang 17 C++23 -O1 ASan/UBSan, both warnings-as-errors, executed successfully. Tests cover exact projection, changed instruction/delay words, five structural field differences, external placeholder, invalid ordinal/flags/edge count, empty and all truncated prefixes, 32 deterministic repeats. Git blobs of locally tested header a40d859266dc3003f746009bef5e9ad8a4ff1826 and fixture 757afd8841f5a134c2f72b613216a52d0ba81838. No full local checkout (GitHub DNS unavailable), integrated CTest registration pending gate. No fresh private replay or changes to accepted groups, including the two prior subset non-reproductions. Next combine topology with fixed original nonpointer anchors, partition before filtering, preserve existing eight-word/80% all-pairs evidence, reject ambiguous/reserved groups, bound work and serialize a separate opt-in section with deterministic and prior-output parity tests.

## Modified-body structural matching — opt-in native and private validation

`--structural` implies neighbourhood, partitions all eligible members by nearest initial fixed-anchor bracket and exact structural projection before filtering. Reject same-image multiplicity, pointer-only, distance >4096, earlier complete reservations and both neighbourhood complete/partial reservations, identical original shape groups, fewer than eight non-NOP words and all-pairs LCS below existing 80%/eight-word policy. No new anchors or structural partial matches. One million observations, 32M charged key words, 64M/256M separate similarity cells; refusal before output on invalid projection or work exhaustion.

Local authenticated source artifact 16211096291 outer SHA-256 ee3ab46a8351763f027f79500f68d7d54b26a50bab1dc95edab29d51719d1dbf, both ZIP CRC and inner revision marker b1d8df8c checked. All seven existing matcher source/header blobs matched current Git identities, including the exact locally retained 61db9b8 projection. Strict GCC 14.2 C++23 O2 warnings-as-errors matcher build, complete existing Python CLI suite with added original three-image synthetic positive (93%, 675 cells), duplicate, unrelated-body, topology mismatch, reversed ordering, prior-section parity, deterministic repeat and duplicate flag refusal passed. New locally tested blobs structural header 88f86b1ff8d93bfaa0956849b5092348c55a5ef5, CLI 9ff6380c4401a90dcad7a7fa326823e9870ff398, CLI fixture c95d7afdb01f543c524b5b3be02a8213d9e28b4c. No fresh full local build or instrumented new matcher run. Integrated gates pending.

Private four-image archive digest cac25790dfc8f25314b2b391f93213643e9dbc57ba88712f7fef340e3d5219e3 and CRC verified; four original ELF identities hashed locally. Same original order, --max-nodes=1024. Previous neighbourhood report SHA-256 ed467163b77f25de94bc2c123359ff9caa61ea6f0baccdf7c9feb58b28851757 exactly matches historical record. New report b063c7bf782eb0da82b33af5684ef550f03050e7207309376b20bdee706b4a7f; executable SHA-256 554b74bacdfe79a80d62f554bcca7917e4dee6701df3bf5ee9d71f14ab393bcf. After removing only structural section, prior report equal field-for-field. 2884 new complete groups, 11536 distinct member coordinates, zero overlap with earlier complete assignments or neighbourhood partials; cumulative provisional non-short 8980, prior 680 short and 405 neighbourhood partial observations unchanged. 76404 observations, 21363036 charged key words, 3426 compared partitions, 230740107 DP cells (near 256M bound); 6.32 seconds local wall time versus 6.22 baseline, no RSS measurement. Score bands 80–84: 367; 85–89: 462; 90–94: 899; 95–100: 1156. No archive-membership count for additions measured in this batch.

| Omitted build | Structural-only reproduced | Combined complete report reproduced | Competing assignments |
| --- | ---: | ---: | ---: |
| USA | 2882/2884 | 2882/2884 | 0 |
| Europe | 2878/2884 | 2884/2884 | 0 |
| Beta | 2882/2884 | 2884/2884 | 0 |
| Japan | 2872/2884 | 2880/2884 | 0 |

Reverse input reproduced all 2884. Combined subset 11530/11536; structural-only 11514/11536. Preserve six combined non-reproductions alongside the earlier two neighbourhood misses. These are same-matcher robustness observations, not independent semantic validation; no new raw private coordinates, words, strings or executable files published. Earlier partial sections are advisory, not exclusive. Next verify integrated gates, add focused direct reservation/work-bound controls, and assess remaining subset misses without forcing assignment.

## Structural reservation, work limits and subset audit

Integrated [9cd78cf](https://github.com/twist84/EmotionEngine-Reference/commit/9cd78cf02a44100d0a45e46f858c29f195b0ac52) Linux 48154596041 (job 147790435663) and ASan/UBSan 48154596029 (job 147790435657) completed 163/163 CTest including projection and actual CLI fixtures, both consumers, Linux historical 816/816. Actual job logs checked. Windows deferred.

Original direct fixture adds reduced observation/key budgets as internal defaulted parameters; ordinary CLI caps and output untouched. Exactly 9 observations, 171 charged key words and 300 DP cells succeed, each one-unit-short budget refuses. Three distinct ten-word bodies share eight words in every pair, exactly 80%; independently reject one failing pair, short non-NOP, malformed key, missing image, pointer-only and far candidates, complete and partial reservations. Reserved, pointer-only and distant same-image competitors must still block uniqueness. Repeat serializer bytes match. Exact locally tested header 602bcef311508c6d639bddb92e4a7ef283ac334e and fixture 4286c7fc8093b7aeaf7dfe92f9a82ab1f9a6b7ab passed strict GCC 14.2 O2 and Clang 17 O1 ASan/UBSan. Rebuilt CLI and ran complete original synthetic CLI suite with strict GCC. Fresh private four-image --max-nodes=1024 --structural run 6.36 s, 8952888 bytes, byte-identical to prior full report SHA-256 b063c7bf782eb0da82b33af5684ef550f03050e7207309376b20bdee706b4a7f. No fresh private subset runs needed for the following audit; retained actual reports were analysed locally. No private coordinates or contents published.

| Omitted build | Fixed anchors | Reclassified through incoming similarity | Combined non-reproduction due to differing nearest-anchor brackets |
| --- | ---: | ---: | ---: |
| USA | 4026 | 0 | 2 |
| Europe | 4038 | 6 | 0 |
| Beta | 4128 | 2 | 0 |
| Japan | 4062 | 8 | 4 |

All six combined misses are distinct original full groups. Reconstructed each subset's fixed-anchor positions from complete unique non-short, non-pointer-only base groups; all six have differing nearest-anchor pairs among remaining members. None has competing complete assignment. Score bands for these six: one 80–84, two 85–89, two 90–94, one 95–100. Sixteen other structural-only non-reproductions have exact projected membership under incoming similarity. This accounts for 22 structural-only misses, six combined misses, without asserting actual function identity. Retain the earlier two neighbourhood misses separately. No fallback that forces a bracket, anchors promoted from these groups, or relaxed threshold. Subsequent integrated validation and archive audit follow below.


## Authenticated archive membership and residual triage — 2026-12-08

Final matcher [d83fccd](https://github.com/twist84/EmotionEngine-Reference/commit/d83fccd7289a3b7398bd87d5246ef53d2aecafa1), [Linux 48155632499](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48155632499) job 147794075004 and [ASan/UBSan 48155632377](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48155632377) job 147794075455: actual logs confirm 164/164 each, new reference_function_comparison_structural and actual discovered_function_comparison_cli tests passed, both consumers, Linux historical 816/816. Windows owner-deferred. Exact tracked-source artifact 16212189266 independently authenticated: outer SHA-256 8fd9703e64265710697bd28e4c04b22207e4acf0bb517537ba1f67bf415cb585, both ZIP CRC checks and inner Git archive comment equal full d83fccd revision. Strict GCC 14.2 C++23 O2 warnings-as-errors target build, full existing synthetic CLI script with Python -W error passed. Fresh --structural --max-nodes=1024 on original USA/Europe/beta/Japan inputs took 6.96 s, peak RSS 229324 KiB; report SHA-256 b063c7bf782eb0da82b33af5684ef550f03050e7207309376b20bdee706b4a7f exactly equals earlier report. Tool SHA-256 f726298848e9ddbda3c551a998d81b1adaca56ee2dde097a014f7850f72de623. No full local suite or fresh private subset runs claimed.

Both owner inputs independently reauthenticated: four-ELF ZIP SHA-256 cac25790dfc8f25314b2b391f93213643e9dbc57ba88712f7fef340e3d5219e3, ZIP CRC clean, four member SHA-256 values equal previously recorded identities. Original historical USA export ee_functions(4).json SHA-256 2f7864e3be4a919db38135169809e83396614ce8bda5e63b8292378b2c1a0714, 15601 distinct discovered_entries. Archive was not passed to the matcher. Local aggregate audit constructs coordinate-set groups from full-image unique base signatures, unique duplicate context, linked text, similarity, iteration, neighbourhood and structural sections, deduplicating in that order; short groups separate. Checks 35920 distinct non-short coordinates, 2720 separate short coordinates with zero overlap, and no overlap with the 405 neighbourhood partial groups. No game-derived address, word or string list published.

| Complete evidence category | Groups | USA archive members | Any pointer-only member |
| --- | ---: | ---: | ---: |
| Exact | 1393 | 1234 | 145 |
| Transfer-normalised | 3071 | 2602 | 299 |
| Context | 254 | 222 | 0 |
| Linked text | 1 | 1 | 0 |
| Incoming similarity | 997 | 997 | 0 |
| Additional iteration | 63 | 54 | 0 |
| Neighbourhood | 317 | 287 | 0 |
| Structural | 2884 | 2490 | 0 |
| Non-short union | 8980 | 7887 | 444 |
| Separate short union | 680 | 631 | 258 |

8518 of 15601 archived entries occur in complete non-short or short assignments (54.60%, previously 6028/15601 = 38.64%). 2490/2884 structural USA members occur in archive (86.34%). All 2884 have one-image original signature support in USA; 2882 groups have one-image original signature support for every member. This does not establish unique function bodies, correctness of correspondence, semantic identity, or accuracy of the archive. Keep 394 structural USA entries absent from archive as provisional, not automatic false positives.

| Structural minimum pairwise score | Groups | USA archived | Equal bracket distances in every image |
| --- | ---: | ---: | ---: |
| 80–84 | 367 | 332 | 336 |
| 85–89 | 462 | 409 | 427 |
| 90–94 | 899 | 790 | 834 |
| 95–100 | 1156 | 959 | 1060 |

Equal distances are corroborating layout observations only. Archive overlap is not monotonic in the similarity bands (highest band 959/1156); do not calibrate semantic confidence or discard entries from these percentages. Retain six structural combined subset non-reproductions and two earlier neighbourhood misses, without changing any assignment.

| USA archived entry disposition | Count |
| --- | ---: |
| Complete non-short | 7887 |
| Separate complete short | 631 |
| Eligible without complete correspondence | 6823 |
| Node-limited | 10 |
| Incomplete | 219 |
| Outside retained | 31 |
| Total | 15601 |

Among 6823 eligible unassigned, original signature support: one image 4487, two 213, three 313, four 1810. Pointer-only 1729 (overlaps support counts). Before structural matching but after neighbourhood, eligible unassigned archive count was 9313 (6977/213/313/1810 support counts); all 2490 newly matched archived entries came from the one-image category. Separate neighbourhood partials have 291 archived USA entries and no reused complete or short coordinates; counting these as observations leaves 6532 eligible archived entries without those complete/partial observations, not 6532 missing functions.

| Original signature support after complete non-short/short assignments | USA | Europe | Beta | Japan |
| --- | ---: | ---: | ---: | ---: |
| One image | 6371 | 6549 | 6669 | 6637 |
| Two images | 536 | 430 | 382 | 225 |
| Three images | 357 | 264 | 148 | 309 |
| Four images | 2230 | 2221 | 2217 | 2219 |
| Total | 9494 | 9464 | 9416 | 9390 |

### Bounded residual bracket screen (not a matching pass)

Reconstruct 4020 original fixed anchor groups from the base report (unique full-image, non-short, nonpointer members). For every eligible coordinate, compute nearest preceding/following initial anchor IDs and actual byte distances as in the native matcher, prior to filtering. Separately select still-unassigned observations after removing all complete short/non-short and neighbourhood partial coordinates. The following mutually exclusive aggregate categories use pointer-only first, raw word count (<8) second, missing bracket third, >4096 distance fourth, otherwise count distinct images with residual candidates in the same bracket satisfying the first four filters. Use raw word count as a necessary but insufficient proxy for non-NOP length. Apply the archive crosswalk only to aggregate results; no archive used for candidate generation.

| Remaining archived USA eligible disposition after partials | Count |
| --- | ---: |
| Pointer-only | 1729 |
| Fewer than eight raw words | 1069 |
| No two-sided bracket | 49 |
| Outside 4096-byte distance | 2021 |
| Bounded bracket with residuals in all four images | 1549 |
| Bounded bracket with residuals in three images | 100 |
| Bounded bracket with residuals in two images | 14 |
| Bounded bracket with residuals in one image | 1 |
| Total | 6532 |

Among the 1549 four-image bracket cases: USA original signature support one image 1451, four images 98. Of these, 181 and six respectively (187 total) have exactly one residual candidate per supplied image after the screen; the remaining 1362 have broad bracket multiplicity. This post-reservation/length/pointer/distance screen intentionally does not establish uniqueness before filtering or equal topology/body similarity; reserved and weak competitors may still invalidate a future partition. The JSON report does not expose complete projected topology for unmatched groups; no topology equivalence or graph edit distances inferred from raw word count.

Next investigate bounded structural differences such as ordinary linear-node insertion/deletion, preserving observed transfer, delay and call evidence. First use original synthetic controls, independent work limits, all-pairs body evidence and conservative partitions before reservation filters. Start with the smaller residual bracket population, not global all-pairs or lower thresholds. Treat broad bracket uniqueness as triage only. Other residuals (pointer-only, short, remote, incomplete, and duplicated shapes) require separately justified evidence. No new implementation, new matches, production changes or private artifact publication in this audit.


## Bounded linear-chain change — independent projection

Owner authorised the next graph-change investigation after 4da35e7. Additive internal src/function_comparison_linear.hpp uses the existing complete-walk shape projection, then contracts only non-entry ordinary linear nodes with a unique incoming edge and a unique linear successor; retain joins, non-linear edge destinations and all transfer/indirect nodes. Canonical retained ordinals follow ordered traversal from entry. Preserve boundary, delay presence, edge kind, executes-delay, internal destination and external call placeholder; retain per-edge removed-node count separately. No instruction or delay-word identity is implied by the projected key; actual call target identities remain unestablished. Do not conflate contracted-node length difference with instruction edit distance or semantic equivalence. A delay-slot address independently reached as an ordinary node cannot be identified from the serialized shape alone; do not claim preservation of that address alias. Complete candidate-walk limits and exact raw-word evidence remain independent.

Initial conservative comparison policy: exact canonical key, at most four contracted-node length difference on any edge and sixteen in aggregate per pair. These are chosen investigation bounds, not empirically calibrated. Maximum 1024 original nodes, three edges per node and 14 encoded words per node; refuse inconsistent edge/target kind, linear delay/edge shape, unsupported boundary, malformed projection or disconnected graph. Worklist traversal visits all retained/contracted nodes; reject repeated removed nodes. Actual serialized numeric enum values are tied to the current ee_flow.hpp and compare_functions.cpp; add compile-time ties when integrating into the CLI.

Original synthetic direct fixture tests chain insertion/deletion, exact and one-over per-chain/aggregate bounds, diamond path insertion, join and annulled-path differences, external call placeholder, entry back-edge, unreachable node, invalid edge kinds/targets, empty input, exact and one-over node cap, 32 repeat projections. Local strict GCC 14.2 C++23 O2 and Clang 17 C++23 O1 ASan/UBSan passed. Exact local Git blobs header d72e92d65fb115e4a6ab07f8c8874348246b449d and fixture 9c2a95b90017d5359c2e3f053f4159a0c267b8e6; based on authenticated d83fccd source archive, which has identical native dependencies to current documentation-only base. CTest registration added; integrated gates pending. No full local build, no actual graph-change matcher/CLI or new private replay. Next qualify actual native walk projections, partition before filtering, require different exact topologies with nonzero bounded length differences, unchanged all-pairs eight-word/80% body evidence, separate caps, no promotion or earlier complete/partial displacement. No private addresses or contents published.


### Native walk qualification

Projection revision 8498ff54: Linux [48157831599](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48157831599) and ASan/UBSan [48157831413](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48157831413) passed 165/165 each, both consumers, Linux historical 816/816; actual job logs inspected. Exact tracked-source artifact 16214796910 independently verified SHA-256 4e11f52d52ccf9fc5bee87a343247f9096126b401c4dc32bfc8b60db0fb6828e, both ZIP CRCs, embedded full Git archive revision. Direct Git DNS unavailable.

Extracted the original signature serializer into src/function_comparison_walk.hpp; eight compile-time assertions tie all supported boundary/edge values to ee_flow.hpp. Native tests invoke inspect_ee_flow with intraprocedural_candidates and the actual shared serializer, verifying exact simple raw/shape/offset encoding, linear insertion, conditional and likely paths, joins, external call placeholders, direct/indirect call continuations, conditional link shared successor, self-loop and back edge. No new instruction identity, actual callee identity or independently reached delay-slot alias evidence. Local GCC 14.2 strict CMake Release build of ee-compare-functions and focused test, full existing synthetic CLI suite, 38 successful CLI report byte comparisons against the baseline and Clang 17 strict ASan/UBSan focused native fixture passed. Exact changed blobs: walk helper 2128d7611fe6be7456f2b25a4d04064658168e68; CLI 32426c1193c130cf5d4de99649e5ea81c85e613d; fixture bf197507e529f650ad502441342e25cbf82b8940. New integrated validation pending. No full local suite or private replay claimed; no new option or matcher implemented. Next implement a bounded graph-change pass with the stated reservations and resource limits.


### Initial opt-in graph-change pass

Native walk qualification 9b86906: [Linux 48159412487](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48159412487) and [sanitizer 48159412461](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48159412461) passed 165/165 each, both consumers, Linux historical 816/816; actual logs inspected. New internal graph-change observer and --linear imply --structural and all prerequisites, append only the linear section. Use original nearest fixed-anchor bracket, exact contracted topology and partition before filtering every reserved, pointer-only, distant or short competitor. Reserve iteration, neighbourhood complete/partial and structural coordinates. Require exactly one per image, all-pairs bounded chain differences, at least one nonzero pair (therefore at least two distinct original exact topologies; identical-length pairs may coexist), and all-pairs existing minimum eight common non-NOP words/80 percent longer-body evidence. No partial groups, no anchor promotion. Independent limits: one million observations, 32 million charged key words (twice contracted key size plus chain-length vector per bracketed member, conservative upper bound for stored key words), 64 million similarity cells at 256 nodes or 256 million at extended limits. Refusal before JSON. Report partition refusal counters and maximum pairwise chain/aggregate difference.

Local strict GCC 14.2 Release target build, existing projection native fixture, expanded synthetic CLI suite passed. Original source archive 8498ff54 with exact 9b86906 native overlays (three blobs verified). Positive synthetic three-image group: 87 percent minimum, one-node maximum chain/aggregate difference, 9 observations, 57 charged key words, 705 similarity cells. Prior report sections equal; repeated serialization, explicit --structural plus --linear, reversed image ordering, duplicate and unrelated controls, structural reservation and duplicate option refusal passed. Tested changed blobs: header edb67374f9a478738c15a15358a369b6bac7707c, CLI fb2272e180ff00344d7b343249fc289b4000856a, synthetic CLI f2a5c0f3e3fb66cb777c2de28d879c7d2736d4a2. Full native matcher boundary/budget fixture and integrated gates pending. No full local suite or private replay claimed; no private coordinates or contents published.


### Expanded direct matcher validation

Initial --linear implementation 907e9bc: [Linux 48160611200](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48160611200) and [ASan/UBSan 48160611125](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48160611125) passed 165/165 each including the synthetic CLI comparison, both consumers; Linux historical 816/816. Actual job logs checked. Windows owner-deferred. New tests/function_comparison_graph_change.cpp direct fixture registered as reference_function_comparison_graph_change; no matcher change. Local strict GCC 14.2 CMake Release target and Clang 17 strict O1 ASan/UBSan passed; expanded existing synthetic CLI script with Python -W error passed again. Exact eight common words and 80 percent, 9 observations, 57 charged key words and 224 similarity cells; each exact-minus-one budget refuses. Tests cover reserved, pointer-only, short and distant competitors; iteration, neighbourhood complete/partial and structural reservations; missing images; short body; one incompatible chain pair and one incompatible body pair; unchanged topology; changed delay execution; five chains with maximum four per chain and sixteen total, seventeen rejected; malformed shape; deterministic serialization. Synthetic encoded-shape fixtures are distinct from native walk and actual ELF CLI fixtures. Test blob e46cbff6247fb2a51767eab8269e8a4f0106f533 and CMake blob 638a6d2b64d2d9bd21348e1f448721b7f04f66eb verified locally. New integrated fixture gates pending. No full local suite, private replay or new correspondence coverage claimed. Next authenticate original private inputs and compare all four, reverse and independent subsets.


## Bounded graph-change acceptance — 2026-12-08

Final native implementation [907e9bc](https://github.com/twist84/EmotionEngine-Reference/commit/907e9bcaafd89691482707ffa2b94fed78e37fab), final integrated validation/source revision [1b17ebf2](https://github.com/twist84/EmotionEngine-Reference/commit/1b17ebf2dd1ad51a05ec2548f9df9883062edcd8). Actual [Linux 48161487767](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48161487767) job 147814880780 and [ASan/UBSan 48161487808](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48161487808) job 147814883593 logs confirm 166/166 CTest each, including new direct matcher and existing synthetic CLI, both external consumers, Linux historical 816/816. Windows remains owner-deferred. Exact tracked-source artifact 16214179280 independently authenticated: SHA-256 4bc8100c6a27677cf2ef233c716f8c87e703d702dbdbab67318e9d7a56a5e70a, outer/inner ZIP CRC clean, inner Git archive comment full 1b17ebf2 revision. GCC 14.2 CMake/Ninja Release strict build of ee-compare-functions and graph-change fixture, focused CTest and complete synthetic CLI with Python -W error passed. Exact changed source/test/CMake blobs verified (see prior entries); executable SHA-256 0d64cebb075898857037a5b77da63f59431a061bfec26f9d91ce4c182badca9e. No full local test suite claimed.

Original four-ELF archive SHA-256 cac25790dfc8f25314b2b391f93213643e9dbc57ba88712f7fef340e3d5219e3, ZIP CRC clean, all four original ELF SHA-256 identities match discovery-acceptance pins. Historical USA inventory ee_functions(4).json SHA-256 2f7864e3be4a919db38135169809e83396614ce8bda5e63b8292378b2c1a0714, 15601 distinct discovered_entries. Matcher did not consume archive membership; overlap computed independently afterwards. Actual --linear --max-nodes=1024 in USA/Europe/beta/Japan order: 6.41 s wall, peak RSS 266136 KiB; private report SHA-256 87860b316ec58921ae76d1fbb7acd7ae9e9e76f4438794a05e95a9db32b7b259. Direct byte removal of appended linear section and restoration of closing object/newline yields exact accepted structural baseline digest b063c7bf782eb0da82b33af5684ef550f03050e7207309376b20bdee706b4a7f. All preceding fields preserved.

| Evidence | Complete non-short groups | USA archived |
| --- | ---: | ---: |
| Exact | 1393 | 1234 |
| Transfer-normalised | 3071 | 2602 |
| Context | 254 | 222 |
| Linked text | 1 | 1 |
| Incoming similarity | 997 | 997 |
| Additional iteration | 63 | 54 |
| Neighbourhood | 317 | 287 |
| Structural | 2884 | 2490 |
| Linear graph change | 11 | 11 |
| Total | 8991 | 7898 |

680 separate short groups (631 archived) and 405 neighbourhood partial observations (291 archived) unchanged. Complete archive overlap 8529/15601 (54.67%). Coordinate-set audit deduplicates earlier categories in order; all 44 new coordinates unique, none reused from previous complete/short/partial groups; zero conflicting complete coordinates overall. All eleven new groups have original signature support in only one image for every member. Minimum similarity distribution: 80:1, 86:1, 90:2, 93:1, 95:2, 96:2, 97:2. Maximum per-edge difference 1:7, 2:4; maximum aggregate difference 1:6, 2:3, 4:2. Archive membership and body/topology evidence are not semantic truth.

| Partition outcome | Count |
| --- | ---: |
| Ambiguous | 1966 |
| Missing image | 2131 |
| Filtered | 6739 |
| Unchanged lengths | 735 |
| Chain rejected | 12 |
| Similarity rejected | 11 |
| Accepted | 11 |
| Total | 11605 |

76404 observations, 22073674 charged key words, 22 body comparisons and 3931655 DP cells. All independent budgets respected. Reverse run: 5.90 s, 266428 KiB, all 11/11 same-pass matches. Four fresh independent subset runs:

| Omitted | All subset linear groups | Same-pass reproduced | Combined reproduced | Wall s | Peak RSS KiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| USA | 12 | 11/11 | 11/11 | 4.46 | 208196 |
| Europe | 3 | 3/11 | 11/11 | 4.42 | 208084 |
| Beta | 10 | 10/11 | 11/11 | 4.43 | 206164 |
| Japan | 11 | 10/11 | 11/11 | 4.28 | 206544 |
| Total | | 34/44 | 44/44 | | |

Omit-Europe seven structural and one incoming-similarity reproduction; omit-beta and omit-Japan each one structural reproduction. All projected new groups reproduced in combined results without competing assignment. Do not interpret subset-only groups as new four-image correspondences. Preserve earlier six structural and two neighbourhood combined subset misses; this new audit does not reclassify them. Independent reports use the same matcher family, not independent semantic validation.

Residual review: 7072 USA archive entries without complete correspondence (6812 eligible, 10 node-limited, 219 incomplete, 31 outside retained). After separate partial observations, 6521 eligible residuals. Earlier 1549/187 bounded bracket triage was measured before this pass; do not present it as current candidate support after reservations change. Only eleven additions under the conservative policy; large ambiguous/filtered populations and twelve chain/eleven similarity refusals do not justify weakening bounds or forcing assignments. Future separately authorised experiments could use outgoing fixed-call evidence to distinguish duplicate shapes or investigate explicit delay-address alias evidence, with new synthetic controls and bounded resource use. No private executable bytes, raw address lists or reports published. No production changes. Accept bounded graph-change scope and stop.


## Outgoing-call anchor diagnostic — 2026-12-08

Initial owner-authorised investigation after [7276f00](https://github.com/twist84/EmotionEngine-Reference/commit/7276f006cc27591119fa5d766aed3b5fd0bd011a). The existing context/iteration passes use original shape plus indexed outgoing and incoming call-anchor observations; structural and linear passes use bracket/topology/body evidence but no actual call target identity. The following independent diagnostic combines exact structural projection and fixed-anchor bracket with the entire ordered sequence of known fixed anchors reached by the serialized external direct-call placeholders. This is not a dynamic call trace, indirect callee recovery or verified function identity.

Local experiment only: reauthenticated tracked-source artifact 16214179280 (SHA-256 4bc8100c6a27677cf2ef233c716f8c87e703d702dbdbab67318e9d7a56a5e70a, outer/inner ZIP CRC clean, embedded revision 1b17ebf2dd1ad51a05ec2548f9df9883062edcd8); comparison confirms only six documentation files changed between 1b17ebf2 and 7276f00. Original private ZIP and historical inventory digests rechecked against accepted pins, ZIP CRC passed, all four extracted ELF bytes equal their original ZIP members; hashes rechecked. Strict GCC 14.2 C++23 O2 -Wall -Wextra -Wpedantic -Werror local diagnostic translation unit built against exact source, no native repository modification. Temporary diagnostic header Git blob 3e08f498b61a39010c212f4d77e08d54fc10fb55, instrumented CLI blob 14c32fb09228849c45cf0ff4e158339107f07903, executable SHA-256 9078d947d7d132cbc05f386f082aa52c96997cdee03bda9185c6f250c31bdf83; temporary source is not checked into the repository. Existing CLI report is emitted unchanged, diagnostic observations separately to private stderr. No new dedicated synthetic fixture or integrated diagnostic gate claimed.

Method: reuse comparison_context::observe_anchors, comparison_structure::project and original per-image nearest fixed anchor maps. Partition all bracketed observations by pair of original anchor IDs and exact projected topology, before filtering any reservations, pointer-only, short or distant candidates. Restrict diagnostic to parents containing every supplied image and same-image competition. Require every serialized direct-call slot of every parent member to resolve to an original fixed anchor (unknown blocks parent, not treated as unequal); nonempty ordered call sequence. Split parent by exact ordered anchor-ID vector, require exactly one member per supplied image, then apply iteration, neighbourhood complete/partial, structural and linear reservations, nonpointer, 4096-byte two-sided distance and minimum eight non-NOP words. Require at least two original normalized shape groups, then existing all-pairs eight-common-word/80-percent longer-body evidence. Count distinct callee anchor IDs separately; repeated calls to one ID do not supply independent distinct-anchor corroboration. No anchor promotion, assignments or partial groups. Probe caps: 1 million observations, 32 million charged topology-plus-call key elements, separate 32 million traversed call slots, 256 million similarity cells. Key charge is an investigation accounting proxy, not a total allocation bound or a production-ready work contract.

| Initial diagnostic outcome | Count |
| --- | ---: |
| Observations visited | 76404 |
| Charged key elements | 21640545 |
| Traversed serialized call slots | 322514 |
| Exact topology/bracket partitions | 13029 |
| Ambiguous parents | 1465 |
| Ambiguous parents with all images | 1272 |
| All-image ambiguous, no calls | 660 |
| All-image ambiguous, unresolved call slots | 534 |
| All-image ambiguous, fully resolved and nonempty calls | 78 |
| Exact ordered call-sequence children | 90 |
| Unique complete children before filtering | 23 |
| Filtered | 19 |
| Body comparisons | 4 |
| Passed body comparison | 4 |
| Distinct anchor count one | 4 |
| Distinct anchor count at least two | 0 |
| DP cells | 27948 |

Four diagnostic groups have 16 unique coordinates, zero overlap with any previous complete/short or neighbourhood partial observation (independent crosswalk against accepted JSON); 4/4 USA entries in the authenticated historical inventory, applied after candidate generation only. Minimum pairwise similarity 92:2, 97:2. Full diagnostic run 7.95 s wall, 266220 KiB peak RSS including unchanged baseline matcher. Full prior report SHA-256 87860b316ec58921ae76d1fbb7acd7ae9e9e76f4438794a05e95a9db32b7b259 reproduced exactly; fresh reversed input and all four independent leave-one-out diagnostic runs reproduce their respective accepted baseline reports byte-for-byte (six exact comparisons including full). Candidate coordinates reproduce 4/4 reversed and 4/4 for each omitted image (16/16 aggregate); no additional subset-only diagnostic groups. Same-matcher repeatability and archived overlap do not establish semantic truth. No new groups assigned and no reduction of the 6521 eligible residual population claimed.

Next examine the 534 unresolved parents separately: keep a position-preserving vector of known fixed-anchor IDs and explicit unknown slots. Unknown cannot discriminate; a potentially compatible unresolved competitor must block a unique claim unless a corresponding known slot demonstrably conflicts. Establish exact work limits and synthetic controls for unknown competitors, order, duplicates, reservations, and one versus multiple distinct anchor IDs before considering any optional matcher. No global all-pairs corpus comparison, arbitrary threshold widening, new anchors, proprietary address/word publication or production change.


### Unresolved call slot diagnostic

Follow-up to d91d975, local experiment only. Rechecked source archive 16214179280 SHA-256 4bc8100c6a27677cf2ef233c716f8c87e703d702dbdbab67318e9d7a56a5e70a, both ZIP CRCs and embedded 1b17ebf2 revision. Original four-ELF ZIP and inventory SHA-256 match accepted pins; ZIP CRC clean, extracted executable contents equal the original members, 15601 distinct archived entries. No repository native changes. Local temporary slot helper blob f4f73eb6f4d60aa3d1945c9b0158ed648751c663, primitive fixture 3d9ebd437ef0696758362d8cf363cd17c4797ccf, diagnostic header 8a5d1466951cf58d61e15b2e2c8e57c24809687a and instrumented CLI 14c32fb09228849c45cf0ff4e158339107f07903. Executable SHA-256 bd57bfe857ffc0fda985175d233eb06f20697258c6e86e960b050f1d5fb2afc2. Strict GCC 14.2 C++23 O2 and Clang 17 O1 ASan/UBSan primitive tests passed: unknown versus known is not conflict, both-unknown is not conflict, known mismatch in corresponding position is conflict, order sensitivity, symmetry, identical sequences, empty sequences, mismatched slot counts refuse, exact and one-less examined-slot budget. Strict GCC diagnostic target build passed. No integrated synthetic ELF qualification of this diagnostic claimed.

Restrict to the prior unresolved ambiguous all-image parent population. Preserve every slot using an explicit unknown sentinel, form children by exact observed vectors (including identical unknown masks), require at least one known ID and exactly one member per image. Do not merge differing masks or infer unknown anchor values. For each outsider in the same structural topology/fixed bracket parent, require a corresponding position where both IDs are known and different; otherwise refuse uniqueness. This is deliberately sufficient rather than exhaustive discrimination. Include reserved, pointer-only, short and distant competitors before applying any availability filter. Unequal slot counts refuse diagnostic rather than count as mismatch. Separate 32 million examined-slot comparison cap, previous observation, topology/key accounting, call slot and body cell caps retained. Parent/child map overhead is not a total allocation bound.

| Outcome | Count |
| --- | ---: |
| Unresolved parent partitions | 534 |
| Exact positional-vector children | 573 |
| Unique complete children | 62 |
| No known anchor | 19 |
| Blocked by compatible outsider | 37 |
| Distinguished against all outsiders | 6 |
| Previously reserved | 6 |
| Pointer-only / distant / short refusal | 0 / 0 / 0 |
| Body comparisons | 0 |
| New eligible diagnostic groups | 0 |

Full run 76404 observations, 21640545 charged key elements, 322514 call slots, 214 conflict-slot examinations, zero DP cells; wall 7.12 s, RSS 266344 KiB. Reversed input reproduces all counts exactly. Fresh independent subsets: omit USA 520 unresolved / 62 unique / 6 distinguished / 6 reserved; omit Europe 531 / 62 / 6 / 6; omit beta 555 / 60 / 4 / 4; omit Japan 532 / 59 / 6 / 6. All zero new groups. All six previous reports reproduced byte-for-byte; full SHA-256 87860b316ec58921ae76d1fbb7acd7ae9e9e76f4438794a05e95a9db32b7b259. No archive membership used to select candidates. No new assignments or changes to accepted counts. The initial four fully resolved diagnostic groups remain separate. Stop unresolved-slot expansion under this policy: missing evidence is not a reason to weaken uniqueness. Further work, if justified, should qualify the earlier four observations with original native/ELF fixtures before considering a narrowly scoped optional pass. No private raw coordinates or executable data published.


### Fully resolved call-partition qualification

Add internal src/function_comparison_outgoing.hpp with a parent-local ordered call-sequence partition primitive. Caller must supply all members of the same exact structural topology and original fixed-anchor bracket, before reservation/eligibility filtering. Require equal serialized slot counts, valid image indices, 2–8 images; distinguish unambiguous, missing-image, no-call, unresolved and resolved parents. Any unresolved slot in a competing full-image parent clears its children and blocks the entire parent. Repeated IDs and traversal order retained; a child is complete only with one member per image. No ownership, dynamic call ordering or actual callee identity implied. Explicit cumulative budgets supplied by reference: one million member observations, 32 million call slots (charged even on nonqualifying parents), 32 million key elements (charged by attempted full sequence); budget refusal is transactional. These limits describe charged work, not total heap bytes. No reservation or body comparison implemented in the primitive; the integrating observer must preserve all accepted filters and separate bounds.

Dedicated reference_function_comparison_outgoing fixture builds original synthetic linked ELF32 images in memory, maps the executable caller segment, calls inspect_ee_flow and the shared comparison_walk serializer to extract two direct call targets. Explicit fixture anchor maps are synthetic, not inferred from ELF discovery; this is not an end-to-end correspondence CLI test. Exercises reordered calls, cross-image target normalization, repeated targets, same-image competition, unresolved outsider clearing the parent, missing images, no calls, unambiguous parents, exact and one-less observation/slot/key budgets, malformed image/slot count and invalid child index. Local strict GCC 14.2 CMake Release target and focused CTest passed, Clang 17 strict O1 ASan/UBSan passed, rebuilt unchanged ee-compare-functions and existing synthetic CLI with Python -W error passed. Reauthenticated exact source artifact 16214179280 digest, both CRCs and embedded revision; compare 1b17ebf2 to b52e583 confirms documentation-only changes. Direct Git DNS unavailable. Exact locally tested blobs: header cadd21fc1efea75e93b57e993ad850e3857926f8; fixture a5894475d29f688e44ec5d935d1b3f5263490c13; CMake 392a9f7bdb6a893f27f21a9c365a8968ac6c0e29. Integrated gates pending. No full local suite, new private replay, new CLI flag or correspondence assignments. Next use the qualified primitive in a separately bounded diagnostic observer with real discovery-to-correspondence synthetic ELF and native controls, then compare to the four prior observations. Preserve 8991/680/405 and 6521 residuals.


### Integrated outgoing-call diagnostic observer

[3af7826](https://github.com/twist84/EmotionEngine-Reference/commit/3af782610cfb0ad7b3f8c60a3ed16e236b4f8f56) actual [Linux 48165792834](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48165792834) job 147830236422 and [ASan/UBSan 48165792783](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48165792783) job 147830235363 logs confirm 167/167 CTest, both external consumers, Linux historical 816/816. Windows owner-deferred. Exact tracked source artifact 16219722510, SHA-256 93d4e2dfcf5b036dd9a56fe44761e0b922c66e2373cea681e666dd30360d6715, both ZIP CRCs clean and inner archive comment equals full revision. Direct Git transport DNS unavailable.

New optional --outgoing-observations implies --linear and appends diagnostic-only outgoing_observations section. Uses qualified helper with exact structural topology, original fixed bracket, all competitors before filtering, explicit existing iteration/neighbourhood complete and partial/structural/linear reservations, nonpointer and 4096-byte distance, different original normalized shapes and unchanged all-pairs eight-word/80% body similarity. Any unknown call slot blocks parent. No anchor promotion or reservations generated. Deterministic call-key charge now scans every slot of an unresolved parent rather than returning early; exact and one-less transactional refusal tested with unknown first and last. Separate observation (1 million), topology (32 million words), traversed call slots (32 million), call keys (32 million), body cells (64/256 million) charged-work budgets, not total heap byte bounds. Refusal before JSON.

Strict GCC 14.2 CMake Release targets, focused CTest 2/2 including expanded primitive and complete synthetic ELF CLI, Clang 17 ASan/UBSan primitive passed. Full ELF fixture discovers original fixed anchor callees and two distinct complete diagnostic children at 93%, 12 observations, 576 topology words, six slots/keys, 1536 DP cells. Prior sections preserved, repeat, explicit prerequisite, reverse order, duplicate flag, unresolved competitor, duplicate target sequence and unrelated body controls passed. Exact tested blobs verified: helper 29974db6de41ff86e472a94cc0ce00ca0a0153ce, observer 9b83476c3bd2cb73378d0ebe4db1022afb87b647, CLI 7c56cc8f074f9fc980a7b972ea4736feba129935, primitive fixture 492d2973c52ac95586cc01204e5206a7f1b76598, synthetic CLI 05c347d11959ecfe1ab35c3cf9b49cd1ff8683e1. No full local suite or observer-specific native boundary fixture claimed.

Reauthenticated original four-ELF ZIP and inventory hashes and ZIP CRC; extracted files byte-equal original members. Fresh four-build --outgoing-observations --max-nodes=1024: 76404 observations, 21363036 topology words, 322514 slots, 16590 charged call keys, 13029 parents, 1465 ambiguous (193 missing image, 534 unresolved, 660 no calls, 78 resolved), 90 children, 23 unique, 19 filtered, zero unchanged, four compared and passed, 27948 DP cells. All four earlier diagnostic coordinate sets exactly reproduced; minimum 92 twice, 97 twice, one distinct callee anchor each. 6.36 s wall, 266364 KiB peak RSS, executable SHA-256 c457e7ea76d7de1292e892fdba55c70d842e78bab1509d8bf618888caeca899e, private extended report 76dfad28b5ffaada7571a6275e9da4c728273eae0aedf546a5f85f1a39fac1e1. Removing appended section byte-identically restores accepted full report 87860b316ec58921ae76d1fbb7acd7ae9e9e76f4438794a05e95a9db32b7b259. No new correspondence assignments. Reverse/subsets for the integrated observer, direct observer resource/reservation controls and integrated gates pending; prior experimental reverse/subset results not claimed as new integrated runs. No private addresses or executable bytes published.


### Outgoing observer final direct qualification and private replay

[4505514](https://github.com/twist84/EmotionEngine-Reference/commit/45055141cde618fdd75deb900427ceccdb673afb): [Linux 48168070073](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48168070073) job 147838251425 and [ASan/UBSan 48168070120](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48168070120) job 147838252168 actual logs confirm 167/167 CTest including real synthetic ELF CLI and native primitive, both consumers, Linux historical 816/816. Windows owner-deferred. Authenticated exact source archive 16219749280, SHA-256 f1eff39ce5e9f4839b8d155f59d54be8d673a0bb314f89fbf2ae9bc5e0ad105e, both ZIP CRCs clean and inner Git archive comment equals full 4505514 revision. Strict GCC 14.2 Release CMake/Ninja target rebuild produced identical executable SHA-256 c457e7ea76d7de1292e892fdba55c70d842e78bab1509d8bf618888caeca899e. No full local suite claimed.

New tests/function_comparison_outgoing_observer.cpp fixture (blob 8aba15c7a6a930974081ccfacd256e96f60d3374) and registration (CMake blob a1101af27f2a5a7a31d109a8be1c2f530111c0e1). Strict GCC 14.2 and Clang 17 ASan/UBSan passed; local focused CTest 3/3 including existing primitive, direct observer and full synthetic ELF CLI. Exact budgets seven observations, 180 topology words, three slots/keys and 100 DP cells, each minus one independently refuses. Single-anchor 90% candidate; iteration, neighbourhood complete/partial, structural and linear reservations tested independently. Reserved, pointer-only, short and distant competing members block uniqueness before filters; unknown outsider blocks parent; malformed shape refuses; repeated serialization equals. No production observer logic changes. New integrated fixture gates pending.

Reauthenticated original private ZIP and archived inventory SHA-256, ZIP CRC, extracted ELF bytes equal authenticated ZIP members, 15601 distinct archive entries. Fresh full, reverse and four independent subsets executed with --outgoing-observations --max-nodes=1024, exact six earlier report byte comparisons by removal of appended section. Full extended report SHA-256 76dfad28b5ffaada7571a6275e9da4c728273eae0aedf546a5f85f1a39fac1e1 equals preceding integrated run. Full and reverse all diagnostic counters identical. Each independent subset reproduces all four projected coordinate sets; no additional subset-only candidates.

| Order | Reproduced | Extra | Wall s | Peak RSS KiB |
| --- | ---: | ---: | ---: | ---: |
| Full | 4/4 | 0 | 6.88 | 266360 |
| Reverse | 4/4 | 0 | 6.89 | 266392 |
| Omit USA | 4/4 | 0 | 4.36 | 208216 |
| Omit Europe | 4/4 | 0 | 4.66 | 208100 |
| Omit beta | 4/4 | 0 | 4.40 | 206176 |
| Omit Japan | 4/4 | 0 | 4.48 | 206500 |

Two concurrent independent processes were used, so timings are not controlled single-process benchmarks. Every candidate still relies on one distinct fixed callee anchor, despite stable subset reproduction and strong body overlap. Retain diagnostic-only status, no new assignments, no promoted anchors, no reduction of 6521 eligible archive residuals. Unknown-slot expansion closed; no further threshold relaxation warranted. No private coordinates or raw data published. Pending integrated fixture gates before final scoped acceptance.


## Outgoing-call diagnostic scoped acceptance — 2026-12-08

Final implementation [4505514](https://github.com/twist84/EmotionEngine-Reference/commit/45055141cde618fdd75deb900427ceccdb673afb), test-only final qualification [9aaa4c8](https://github.com/twist84/EmotionEngine-Reference/commit/9aaa4c814ff2d3bddf2970a1f05edfe241e7422b). [Linux 48169057448](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48169057448) job 147841737055 and [ASan/UBSan 48169057304](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48169057304) job 147841736684 both completed successfully; actual logs 168/168 CTest each, native partition and direct observer tests, synthetic ELF CLI, both package consumers, Linux historical scalar/MMI 816/816. Windows remains owner-deferred.

Final test commit changes only the direct fixture, CMake registration and associated documentation; native observer implementation remains 4505514. The preceding authenticated exact source rebuild and private six-report comparison are the implementation evidence; no additional private replay or full local suite claimed at this test-only acceptance. Direct observer tests and end-to-end synthetic CLI are now integrated, alongside the qualified partition helper. Prior work-limit, reservation, unknown-competitor and ordering controls remain in force. Package, public interface and interchange version contracts remain unchanged.

The four complete diagnostic candidates are disjoint from accepted complete/short and neighbourhood partial coordinates; all four USA members occur in the historical archive, and every group relies on a single distinct fixed anchor. Reverse 4/4, four independent subset runs 16/16, zero extra subset-only candidates and six exact prior-report comparisons. This is repeatable provisional evidence, not independent confirmation of callee or semantic identity. Unresolved-slot expansion produced zero new groups and is closed. Accept the optional diagnostic observer within its stated scope, retaining 8991 non-short, 680 separate short, 405 neighbourhood partial observations and 6521 eligible archived residuals; no additional correspondence or anchor assignment. No threshold weakening, private contents or production changes. Stop the outgoing-call investigation.
