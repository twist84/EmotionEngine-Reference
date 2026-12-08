# Phase K — Guest architectural evidence

Owner authorised continuation 2026-12-08 after [Phase J acceptance](../validation/phase-j-acceptance.md). No host-specific optimization or required physical console.

## K1 — hpsx64 source identity

The official [v0500 directory](https://sourceforge.net/projects/hpsx64/files/Source/v0500/) is dated 2026-09-19. The [archive download page](https://sourceforge.net/projects/hpsx64/files/Source/v0500/hpsx64v0500.tar.xz/download) publishes SHA-256 `580553c0d28cf27c49f5bfbbce43a365d536009455fea244e3e0d2bedb56c8cd` for hpsx64v0500.tar.xz. The [project metadata](https://sourceforge.net/projects/hpsx64/) lists GPLv3. This is a published digest, not independently verified bytes or a reuse grant. Local DNS cannot resolve GitHub or SourceForge. Optional CI retrieves the exact archive, checks digest, inventories source file paths and hashes without extraction or execution, and uploads only metadata. CI pending; no architectural observations from this release yet. Historical mirror is not an independent vote.

## K2.1 — Bounded guard-path observation

Original C++23 helper `guard_paths.hpp` distinguishes a supplied guard-success edge from other edges, including parallel edges to the same target, and tracks whether its predicate remains established for the caller-specified index. Edge preservation must include all effects, including executed delay slots. Unknown writes clear preservation; open successors inhibit positive acceptance. Every reachable visit to the consumer is considered, including loop revisits. Directed controls include branch bypass, delay-slot clobber, later clobber, parallel edges, revisit, reachable/unreachable open boundaries, invalid coordinates and limits. Separate six-state transitive closure oracle compares 3072 graph/consumer combinations. Linux and sanitizer pending.

This is an abstract supplied-graph check, not inference of decoded SLTIU, BEQ/BNE, branch-likely annulment, index bounds or complete guest CFG. No automatic transfer enumeration or ownership promotion. Next connect exact decoded guard/branch coordinates and delay-slot effects to a conservative original fixture; retain explicit unknowns rather than infer a guard from nearby comparisons.
