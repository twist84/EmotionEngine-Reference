# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md) and [Phase I (I1–I9)](docs/validation/phase-i-acceptance.md) are accepted within their documented scopes.

- Last tested revision [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126), final [Linux/Windows 48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271): 134/134 CTest, 816/816 historical integer rows and both package consumers per platform. Both platform gates passed at that revision. Owner deferred the Windows matrix on 2026-12-08; Linux remains active and Windows-specific steps are retained.
- Package 0.1.0; C++ interface, interchange and source schema 1. All 141 include and seven CLI source blobs unchanged from I6.12; last measured local legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. No fresh binary measurement implied.
- I1 rendered GS evidence accepted within scope; I2 four public compiler pipelines passed; I5 249,472 mathematical/native cases; I6 five actual peers; I7 original 350,000 and additional 150,000 bounded fuzz executions, refreshed 134-test sanitizer gate; I8 historical evidence independently verified. See the acceptance report for artifact identities and limitations.
- [CI policy](docs/validation/ci-cache-policy.md): all 17 workflows modernised; warm Linux ccache 101/101, historical GCC/binutils restored with exact inventories. Warm Windows/modern GCC/LLVM/QEMU cache measurements are optional maintenance; final Windows cold build and consumer validation passed.

## Next action — Phase J (authorised)

Phase I accepted; [Phase J](docs/roadmap.md#phase-j--extended-consolidation) authorised. J1 eleven exact pins; hpsx64 unresolved; orbum PCSX2-derived. [J2](docs/analysis/phase-j-discovery.md) scoped discovery, signature, scoring, fixed-stride and web-recomp controls accepted; CFG/runtime overlay evidence remains. [J3](docs/analysis/phase-j-vu-scheduling.md) straight-line, modulo and finite unfolding validated; 8772 occupancy cases, ten compiled fragments/108 component outputs. Same-pair WAITQ/MULQ timing unresolved. [J4/J5](docs/analysis/phase-j-emulator-arm64.md): MAME 2377 observations, Chonky timers 52/52, orbum isolated methods 324/324 source-policy matches (180 comparison-policy differences), original AArch64/QEMU 9765 quotient/remainder pairs. [J6.1](docs/analysis/phase-j-replay.md) bounded replay trace contract validated; actual peer replay still pending. [J7](docs/analysis/phase-j-assembler.md) two pinned assemblers 24/24 pairs, 48 raw words, native CLI and ten malformed observations checked. Three accepted noncanonical operands recorded, not hardware claims. SRX conversion/read/relocation source screen started.

Latest native revision [c011b3c](https://github.com/twist84/EmotionEngine-Reference/commit/c011b3c09eb43dc52595f3f6f17d21ab6cdb4e52): [Linux 48033134100](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033134100) 140/140 CTest, 816/816 historical scalar/MMI rows, both consumers, 106/107 cache hits; [sanitizer 48033134067](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033134067) 140/140 and consumers. Latest integrated [48033249999](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033249999) also passed 140/140, 816/816 and consumers. Optional [assembler 48033250102](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033250102) passed valid-word/CLI gate and retained malformed outcomes; downloaded artifact verified. Windows intentionally deferred.

Next: J7 SRX actual ET_REL conversions, selected symbol/relocation and malformed header controls; VU0/VU1 restriction controls. J6 actual synthetic peer replay, capture parsing and external effect completeness (do not infer omitted effects from a caller assertion). J3 P/loop compiler schedules and arbitrary transformed loops; J5 allocator/memory/lineage; J4 additional domains as justified. Preserve [I residuals](docs/analysis/phase-i-residual-ledger.md); no proprietary compiler, hardware, private inputs or production changes.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
