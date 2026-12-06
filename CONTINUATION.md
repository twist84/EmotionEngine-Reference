# Current continuation

This is a rolling handover, not permanent policy. Read [AGENTS.md](AGENTS.md) first. Update this file after meaningful implementation batches; use live Git history, checked-in data and CI as the authoritative current state.

## Verified checkpoint — 2026-12-06

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference), branch `main`.
- Implementation baseline: [373340d7dff714e49366a8fa7bc665cf6a4a965f](https://github.com/twist84/EmotionEngine-Reference/commit/373340d7dff714e49366a8fa7bc665cf6a4a965f), GP provenance, mapped indirect hints and roadmap.
- [CI run 47653957850](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47653957850): Linux and Windows library jobs both completed successfully (verified when preparing this handover). Recheck current HEAD and subsequent runs at resume; documentation commits may follow this implementation baseline.
- No technical user input is currently required. Use meaningful periodic checkpoints rather than a fixed commit count. Earlier work used the GitHub connector because container Git network access was unavailable; recheck capabilities rather than assume that remains true.
- Phase A DMA/VIF/GIF batch: [e3db9c8c](https://github.com/twist84/EmotionEngine-Reference/commit/e3db9c8c8c0886d75282af24ac706850ddc73f49); register/device metadata JSON [9ca21db8](https://github.com/twist84/EmotionEngine-Reference/commit/9ca21db8e6e1d93df1a767c4068cd03c4886986c) follows it. The first CI run compiled on both platforms but failed only on a mistaken UNPACK test selector; the latter commit corrected it. [CI run 47656538582](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47656538582) passed on Linux and Windows. MPG/VUTR interchange [a9c6f1f9](https://github.com/twist84/EmotionEngine-Reference/commit/a9c6f1f9f02512e571c2f6421512e012cc8f6507) follows; [CI run 47656706731](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47656706731) passed on Linux and Windows. The first Phase B batch [e4327aeb](https://github.com/twist84/EmotionEngine-Reference/commit/e4327aeb22bf465004c3577a4b4edb184826f9ac) follows it; [CI run 47656993844](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47656993844) passed on Linux and Windows. Sony structured interchange [bfca2410](https://github.com/twist84/EmotionEngine-Reference/commit/bfca24108a09aa49847299735a869b4139d42d52) follows; [CI run 47657210468](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47657210468) passed on Linux and Windows. MDEBUG/DVP interchange [f241e5cd](https://github.com/twist84/EmotionEngine-Reference/commit/f241e5cd607118a4d93684a5e5ec4675e19c729b) follows; its CI was in progress. Initial explicit jump-table inspection follows; inspect live HEAD and CI. Local Git access was rechecked and DNS resolution failed; no local build or test is claimed.

## Implemented baseline

The library is header-oriented, C++23, independently consumable through `find_package(EmotionEngineReference 0.1 CONFIG REQUIRED)` and `ee_reference::ee_reference`. At this baseline: package 0.1.0, interface 1, interchange 1, source schema 1. See [library documentation](docs/library.md) for build switches, headers, CLI syntax and package use.

- EE/COP2 and VU decoding, operands/effect metadata, bounded device/stream inspection, disassembly and JSON/JSONL.
- Strict ELF32 little-endian EM_MIPS inspection, static IRX candidates, Sony chain observations (not relocation application), MDEBUG raw records, DVP linked payload mapping with explicit VU placement.
- Sparse MPG launch images and bounded VUTR v3 reading (legacy v1/v2 unsupported), EE/VU delay-aware flow and local indirect target candidates. GP provenance collects PT_MIPS_REGINFO, SHT_MIPS_REGINFO and defined _gp/_GP symbols without selecting a GP.
- Optional read-only IDA bridge and CCC/ELF discovery bundle; no live IDA validation or proven CCC-to-ELF pairing.
- Existing discovery candidates are not function ownership. Historical MMI cross-check matched 320/320 recorded tuples; not a new console test.

For limitations and detailed observations, see [library](docs/library.md), [interchange](docs/interchange.md), [discovery](docs/analysis/discovery.md), [Ghidra comparison](docs/analysis/ghidra-reloaded.md), [CCC/vutrace audit](docs/analysis/ccc-vutrace.md), [ELF formats](docs/formats/elf.md), and the [discrepancy ledger](docs/discrepancies.md). Source revisions are maintained in [docs/sources.md](docs/sources.md); do not duplicate or silently advance them here.

## Next action

1. Verify live `main`, inspect subsequent commits and current CI. Resolve any actual regression.
2. Phase C is implemented and validated at 2b2b8c36 (CI 47659911466, Linux/Windows success). See the documented [acceptance boundary](docs/analysis/discovery.md#phase-c-acceptance-boundary).
3. Phase D is scoped complete and validated at 8797bd16 (CI 47661218579, Linux/Windows success). Existing native interfaces preserved; no runtime pairing or ownership proof.
4. Phase E report scope complete at 59463f6f, library and reference CI 47661905201/47661905296 successful. Individual discrepancies remain open as applicable. No submissions.
5. Phase F underway: 42 source-pinned independent fixed-field observations and bit-mutation tests added. Scoped COP0 write and COP1 FCR access observations with all-index tests added. Selected VU unit wrapper evidence, partial lane projections, shared write-mask evidence and model readiness delays added. The first Phase F CI (47662373218) passed Windows but failed GCC -Werror=address on a redundant constexpr pointer null check; corrected in the follow-up. Final prior batch CI 47662776576 passed Linux and Windows at ee5e9f28. Selected ERX range correlation and EE DVP_27_S4 field projection implemented; record layout and general relocation semantics remain open. GS page-local bit permutations for 13 formats, raw transfer descriptor and logical host size implemented. Five base permutations compared exhaustively with pinned PCSX2 tables (34816 coordinates; no mismatches); GS/ERX CI passed at 60827c44 (47663551915). Scoped IPU fixed-input/completion gate and SIF mailbox/reboot observations added. INTC/DMAC latch and pending-line projections plus deferred VIF1 publication outcomes added. VIF V3 independent W candidates and mask/mode lane projection added; explicit alignment/iteration and lookahead, no hardware verdict. IPU/SIF and IRQ batches passed CI 47664128170/47664278470 on both platforms. VIF CI 47664497591 passed Linux but MSVC rejected optional<uint32_t> comparison with signed literal; corrected in follow-up. Verify repaired CI. Direct primary-manual audit initiated for all three Sony v6.0 April 2002 manuals; PHMSBH/BC0TL/TLBR and COP0 register naming confirmed, selected FCR/Wired/VU constraints implemented separately. Twelve selected fixed-field patterns now checked directly; IADDI/VIADDI signed Imm5 verified with all-value operand tests. VIF repair CI 47664888315 passed. Manual encoding batch 9af1059f passed CI 47665266824 on Linux and Windows. Subsequent COP0 TLB batch independently checks four existing layouts and adds ordinary page-size/cache/global queries and scratchpad configuration constraints, with exhaustive MASK and low EntryLo flag fixtures. COP0 implementation f8b20414 CI 47665805674 passed Linux and Windows. The subsequent VU dependency batch independently distinguishes micro VF RAW lane hazards from whole-register simultaneous write priority and records FMAC/DIV example spacing. VU dependency implementation cd3f9d04 CI 47665917010 passed Linux and Windows. Subsequent COP0 exception/IRQ batch audits existing level-1 codes and vectors, adds interrupt gating, privilege/EI/DI, vector selection, restart and ERET queries, and records manual conflicts EE-023/024. Verify live HEAD and CI. Expand remaining primary encoding, COP0 fault and level-2 state, COP1 arithmetic and VU dependency review, then hardware-test indexing and independent differential fixtures. No redistribution of manuals, no new console validation. Full ERX records, general GS surfaces and hardware timing remain open. Primary legality and complete dependencies/timing remain research tasks. Keep primary legality and hardware behaviour open where not independently established. Verify CI and stop at meaningful checkpoints.

## Validation

Typical local build:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Use the checked-in generators and validation commands in [docs/library.md](docs/library.md#building-and-regenerating) and [data/README.md](data/README.md#validation). Maintain generated-table checks, retained comparison validators, native unit/CLI tests, Python interchange tests and installed/embedded consumer tests. Distinguish CI, synthetic validation, historical recorded results and new hardware observations.

## Handover maintenance

When updating this file, replace superseded next actions and CI statuses instead of appending an ever-growing transcript. Record the implementation baseline, relevant commits or links, verified validation scope, remaining phases and any actual blockers. Keep durable project rules in AGENTS.md and feature-specific details in their canonical documentation.
