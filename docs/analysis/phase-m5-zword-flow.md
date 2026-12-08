# Phase M5.1 — Zword flow source screen

2026-12-08. Initial independent work during M4.4 CI. Source inspection at pinned Zword 13399e63690f8a15fdede1657a841b2aa420dcf6 plus four original local native flow observations at exact native revision 2194f561. No actual Zword graph execution or new native implementation yet.

## Exact source coordinates

- [Zword mips_delay.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/analysis/mips_delay.rs), blob a3129cd99d9f845206e8c96fe4a55f29eaa1c9f1, lines 250–330 linear traversal and syscall handling; 338–429 ordinary transfer/slot pairing and call/return candidates; 431–480 likely split taken slot and annulled continuation; 482–502 successor rejection and direct-entry handling.
- [Zword discovery.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/discovery.rs), blob 2d37c74db16fef18312ae29ee3567c59621ef380, 1780–1914 executable mapping/budgets, qualified syscall and likely slot traversal; 2193–2215 adjacent-word setup recognition; 2532–2589 declared-range tail candidate helper. The latter includes x86 INT3 padding and must not be imported as an EE heuristic; determine architecture-specific eligibility before making PS2 claims.
- [Zword mips.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/mips.rs), blob f5e9bf0cf403e99fc415fca14041a217b334ef30, 38–44: exact zero-code SYSCALL following ADDIU v1,zero with numbers 60,61,100. Caller requires a sequential path; source-model policy, not general BIOS return proof.
- Independent [PS2SDK syscall numbers](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/ee/kernel/include/syscallnr.h), blob 6f569ff63463ef7683221edfbfbfa83406d8b23a, lines 74–77,123: SetupThread 60, SetupHeap 61, FlushCache 100. [Startup crt0.c](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/ee/startup/src/crt0.c), blob d332b7ea47a52c7448cc5e44f514486dde8a6839, lines 64–95: explicit SetupThread immediate/syscall followed by stack setup and jump to C startup; SetupHeap and FlushCache called from C. This corroborates source-level intended continuation, not exact linked wrappers, BIOS success or physical behavior.

## Native observations

The existing [ee_flow.hpp](https://github.com/twist84/EmotionEngine-Reference/blob/2194f561baed2952e0cfc52cdbb1f888a055eb77/include/ee_reference/ee_flow.hpp) uses distinct delay metadata and ordinary worklist nodes, and defaults to direct-edge traversal with no assumed call return. Explicit intraprocedural mode has candidate returns only with ordinary slots and defined link fields. Unlike peer graph layout, no slot block needed to represent an edge with executes_delay=false. Current flow stops both edges for missing/complex delay and stops all exceptions/syscalls. Preserve these observations and compatibility until a separate change is justified.

Local strict GCC 14.2 C++23 O2 original reader/map probe against authenticated exact source. Entry 0x1000, BEQL raw 50220002, target 0x100c, fallthrough 0x1008:

| Fixture | Current native result |
| --- | --- |
| Slot 0x1004 NOP; terminal SYSCALL at both successors | taken 0x100c with delay; not-taken 0x1008 without delay |
| Slot absent, terminal 0x1008 | missing_delay boundary; zero successors |
| Slot 0x1004 SYSCALL, terminal 0x1008 | complex_delay boundary; zero successors |
| ADDIU v1,zero,60 (2403003c) then zero-code SYSCALL and NOP | linear to SYSCALL; stop, no successor |

All four original probes executed successfully; no public API or default walk changes. The peer source predicts retention of a possible annulled path when the taken slot is missing or unsupported, but actual graph differential remains outstanding. Treat missing bytes, unsupported selector, nested transfer and explicit trap as distinct cases; preserve mapping and budget checks. Distinguish known direct slot entry and context-dependent pending transfer. No unconditional promotion of target or return candidate.

## Next implementation/acceptance discriminators

1. Reuse retained raw peer decode observations to compare transfer kind, target, likely status and link metadata; keep decoder labels and graph traversal distinct.
2. Execute original small branch/likely graph fixtures in both implementations where practicable: valid, missing, unknown, nested-transfer and trap slot, duplicate targets, direct entry to slot, ordinary/link/indirect and mapping boundaries. Separate taken, annulled and unresolved paths; compare traversal policies rather than requiring identical graph shape.
3. Review independently justified primary branch-likely annulment rules before any correction. Preserve existing legacy defaults or document a justified compatibility change and run discovery parity tests. Use opt-in evidence if needed.
4. Startup syscall candidate only with verified sequential predecessor, exact raw code, documented number and explicit unresolved BIOS effects. Negative controls: direct entry, competing predecessor, different register/number, nonzero syscall code, delay-slot/transfer entry, incomplete mapping and budget limits. Do not infer heap/thread effects or universal return.
5. Keep tail transfers separate from function promotion. Evaluate source range-boundary assumptions and existing native candidate provenance before new discovery behavior.

No new hardware claim, proprietary fixture or production change.

## M5.2 — Directed graph comparison setup

Original bounded shared corpus tests/zword_flow_cases.tsv, 23 cases: ordinary and likely slots, missing/unknown/nested/trap slots, coincident successors, separate direct slot entry, direct/conditional/indirect links and return, three qualified setup calls and five negative syscall controls. Sparse holes are absent words, not zero padding. Both native policies run independently at most 64 nodes per case. Native harness built locally with GCC 14.2, C++23 strict warnings-as-errors O2 against authenticated source archive 16193027311 (SHA-256 188639287292ecabf43e4549d7cb969e24c54427e2c7430c86c9b261767df4ab, inner comment 2194f561 and CRC verified). 46 JSONL observations, repeated byte-identical, SHA-256 ab534ec286cbf9faf75eceeb3723c269001682b2e10db2d5dd26b539a476e426. Native fixtures and observer Git blobs verified against locally tested files. All four problematic likely slot variants (missing, unknown, nested, trap) yield zero edges under both native policies; ordinary missing/trap also stop. Valid likely distinct and coincident destinations preserve two edge records, with taken delay true and not-taken false. Direct slot reentry is a separate ordinary node. Native setup syscalls stop; no change to existing traversal.

New optional pinned peer workflow builds the exact Zword source with locked Rust 1.98.1 and appends an original test-only observer to the temporary checkout. Its sparse word map provides bounded contiguous byte reads. The observer records the actual serialized graph, call targets, warnings and instruction successors, not a simulated peer. Raw native and peer streams retained; comparison projects entry targets only when an explicitly labelled peer slot end can be collapsed, preserves distinct native delay flags and separates nontraversed call-target evidence in the intraprocedural projection. Reached-address differences and warning/partial observations are not automatically correctness failures. Three local synthetic projection controls passed (collapse, independent slot context, mismatched case sets); Python syntax check passed. Peer build/actual graph results pending CI; no local Rust toolchain or claim of executed peer graph. No production/native library changes. Full graph triage and primary evidence review follow before changing any flow policy.
