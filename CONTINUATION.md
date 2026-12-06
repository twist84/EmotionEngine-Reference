# Current continuation

This is a rolling handover, not permanent policy. Read [AGENTS.md](AGENTS.md) first. Update this file after meaningful implementation batches; use live Git history, checked-in data and CI as the authoritative current state.

## Verified checkpoint — 2026-12-06

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference), branch `main`.
- Implementation baseline: [373340d7dff714e49366a8fa7bc665cf6a4a965f](https://github.com/twist84/EmotionEngine-Reference/commit/373340d7dff714e49366a8fa7bc665cf6a4a965f), GP provenance, mapped indirect hints and roadmap.
- [CI run 47653957850](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47653957850): Linux and Windows library jobs both completed successfully (verified when preparing this handover). Recheck current HEAD and subsequent runs at resume; documentation commits may follow this implementation baseline.
- No technical user input is currently required. Stop after each batch of at most two commits and await owner continuation. Earlier work used the GitHub connector because container Git network access was unavailable; recheck capabilities rather than assume that remains true.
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
2. Continue **Phase C — jump-table discovery** in [docs/roadmap.md](docs/roadmap.md#implementation-priority-queue). Phase A is validated. All three Phase B batches are implemented (ELF inspection, Sony observations, MDEBUG/DVP). Verify remaining CI and repair failures. The initial explicit absolute/signed-relative table inspection is implemented. Narrow caller-selected guarded indexed-load patterns with explicit GP or LUI base and exact source instructions are implemented. Scoped linked R_MIPS_32 correlations, raw table flags and target selector observations are implemented. Bounded automatic executable-section switch scanning is implemented. Narrow same-base relative-offset dispatch recognition is implemented; scan uses the existing numeric PROGBITS type convention. Explicit table and destination section evidence now records consistent and conflicting overlaps without classification. Same-register LUI/ADDIU base materialization and symmetric BEQ guards are implemented for both absolute and relative dispatch. Other scoped ordinary relocation types are now retained separately as raw observations (including RELA addends); next finish scoped pointer/asset evidence and Phase C acceptance. Verify both batch CI runs before further changes. The preceding validated baseline is ee591052 (CI 47659104936, Linux/Windows success); the intermediate 071cf320 compile failure was corrected in ee591052. Keep human-readable commands.
3. Update interchange documentation, regression tests, roadmap and this handover as each batch lands. Continue through Phases B–F as appropriate; do not wait for CI when independent work is possible.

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
