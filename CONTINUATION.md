# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md) and [Phase I (I1–I9)](docs/validation/phase-i-acceptance.md) are accepted within their documented scopes.

- Last tested revision [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126), final [Linux/Windows 48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271): 134/134 CTest, 816/816 historical integer rows and both package consumers per platform. Both platform gates passed at that revision. Owner deferred the Windows matrix on 2026-12-08; Linux remains active and Windows-specific steps are retained.
- Package 0.1.0; C++ interface, interchange and source schema 1. All 141 include and seven CLI source blobs unchanged from I6.12; last measured local legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. No fresh binary measurement implied.
- I1 rendered GS evidence accepted within scope; I2 four public compiler pipelines passed; I5 249,472 mathematical/native cases; I6 five actual peers; I7 original 350,000 and additional 150,000 bounded fuzz executions, refreshed 134-test sanitizer gate; I8 historical evidence independently verified. See the acceptance report for artifact identities and limitations.
- [CI policy](docs/validation/ci-cache-policy.md): all 17 workflows modernised; warm Linux ccache 101/101, historical GCC/binutils restored with exact inventories. Warm Windows/modern GCC/LLVM/QEMU cache measurements are optional maintenance; final Windows cold build and consumer validation passed.

## Next action — Phase J (authorised)

Phase I accepted; [Phase J](docs/roadmap.md#phase-j--extended-consolidation) authorised. J1 eleven exact pins; hpsx64 unresolved; orbum PCSX2-derived. [J2](docs/analysis/phase-j-discovery.md) scoped discovery/signature/scoring/fixed-stride/web-recomp controls accepted; CFG/runtime overlay evidence remains. [J3](docs/analysis/phase-j-vu-scheduling.md) straight-line, modulo and finite unfolding validated; 8772 occupancy cases, ten compiled fragments/108 component outputs. Same-pair WAITQ/MULQ timing unresolved. [J4/J5](docs/analysis/phase-j-emulator-arm64.md): MAME 2377 observations, Chonky 52/52, orbum 324/324 source-policy matches (180 comparison-policy differences), original AArch64/QEMU 9765 pairs. [J6](docs/analysis/phase-j-replay.md) bounded replay contract and 16 isolated Bozo capture parser controls verified (five observation-only malformed conditions); no actual guest replay yet. [J7](docs/analysis/phase-j-assembler.md) 24/24 assembler pairs, native CLI and ten malformed observations checked, six actual SRX conversions verified (one R_MIPS_32 fixture per target; three parser panics/one clean rejection). No module loading or hardware claim.

Latest native revision [c011b3c](https://github.com/twist84/EmotionEngine-Reference/commit/c011b3c09eb43dc52595f3f6f17d21ab6cdb4e52): Linux [48033134100](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033134100) and sanitizer [48033134067](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033134067) 140/140 and consumers, Linux 816/816 historical rows. Integrated [48034801548](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48034801548) passed; [Bozo 48034672110](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48034672110) and [SRX retry 48034801552](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48034801552) passed, both raw artifacts independently checked. Initial SRX zero-text guard rejection corrected by documented option. Windows intentionally deferred.

Next: J7 multiple HI16/LO16 and Sony chain controls, VU0/VU1 restrictions; J6 actual synthetic lifted/replayed guest functions and external-effect completeness; J3 P/loop compiler schedules and arbitrary transformed loops; J5 allocator/memory/lineage; J4 further domains as justified. Preserve [I residuals](docs/analysis/phase-i-residual-ledger.md); no proprietary compiler, hardware, private inputs or production changes.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
