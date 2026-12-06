# Current continuation

This is a rolling handover, not permanent policy. Read [AGENTS.md](AGENTS.md) first. Update this file after meaningful implementation batches; use live Git history, checked-in data and CI as the authoritative current state.

## Verified checkpoint — 2026-12-06

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference), branch `main`.
- Implementation baseline: [373340d7dff714e49366a8fa7bc665cf6a4a965f](https://github.com/twist84/EmotionEngine-Reference/commit/373340d7dff714e49366a8fa7bc665cf6a4a965f), GP provenance, mapped indirect hints and roadmap.
- [CI run 47653957850](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47653957850): Linux and Windows library jobs both completed successfully (verified when preparing this handover). Recheck current HEAD and subsequent runs at resume; documentation commits may follow this implementation baseline.
- No user input is currently required. Earlier work used the GitHub connector because container Git network access was unavailable; recheck capabilities rather than assume that remains true.
- Phase A DMA/VIF/GIF batch: [e3db9c8c](https://github.com/twist84/EmotionEngine-Reference/commit/e3db9c8c8c0886d75282af24ac706850ddc73f49); register/device metadata JSON [9ca21db8](https://github.com/twist84/EmotionEngine-Reference/commit/9ca21db8e6e1d93df1a767c4068cd03c4886986c) follows it. The first CI run compiled on both platforms but failed only on a mistaken UNPACK test selector; the latter commit corrected it. [CI run 47656538582](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47656538582) passed on Linux and Windows. MPG/VUTR interchange [a9c6f1f9](https://github.com/twist84/EmotionEngine-Reference/commit/a9c6f1f9f02512e571c2f6421512e012cc8f6507) follows; its CI run 47656706731 was in progress at inspection. The first Phase B batch follows it; inspect live HEAD and CI. Local Git access was rechecked and DNS resolution failed; no local build or test is claimed.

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
2. Continue **Phase B — structured ELF interchange** in [docs/roadmap.md](docs/roadmap.md#implementation-priority-queue). All three Phase A batches and the first Phase B batch (ELF headers, symbols, relocation and REGINFO JSONL) are implemented. Verify remaining CI and repair failures; next implement Sony module metadata, IRX libraries and Sony chain observations, followed by MDEBUG/DVP. Keep human-readable commands.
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
