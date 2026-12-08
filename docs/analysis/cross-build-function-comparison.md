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
