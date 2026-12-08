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
