# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md) and [Phase I (I1–I9)](docs/validation/phase-i-acceptance.md) are accepted within their documented scopes.

- Last tested revision [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126), final [Linux/Windows 48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271): 134/134 CTest, 816/816 historical integer rows and both package consumers per platform. Both platform gates passed at that revision. Owner deferred the Windows matrix on 2026-12-08; Linux remains active and Windows-specific steps are retained.
- Package 0.1.0; C++ interface, interchange and source schema 1. All 141 include and seven CLI source blobs unchanged from I6.12; last measured local legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. No fresh binary measurement implied.
- I1 rendered GS evidence accepted within scope; I2 four public compiler pipelines passed; I5 249,472 mathematical/native cases; I6 five actual peers; I7 original 350,000 and additional 150,000 bounded fuzz executions, refreshed 134-test sanitizer gate; I8 historical evidence independently verified. See the acceptance report for artifact identities and limitations.
- [CI policy](docs/validation/ci-cache-policy.md): all 17 workflows modernised; warm Linux ccache 101/101, historical GCC/binutils restored with exact inventories. Warm Windows/modern GCC/LLVM/QEMU cache measurements are optional maintenance; final Windows cold build and consumer validation passed.

## Next action — Phase J (authorised)

Phase I accepted; [Phase J](docs/roadmap.md#phase-j--extended-consolidation) authorised. J1 eleven exact pins; hpsx64 unresolved; orbum PCSX2-derived. [J2](docs/analysis/phase-j-discovery.md) scoped discovery/signature/scoring/fixed-stride/web-recomp controls accepted; CFG/runtime overlay evidence remains. [J3](docs/analysis/phase-j-vu-scheduling.md) straight-line, modulo and finite unfolding validated; 8772 occupancy cases, twelve compiled fragments/132 component outputs. Both scalar P listings have prior WAITP; same-pair WAITQ/MULQ timing remains unresolved. [J4/J5](docs/analysis/phase-j-emulator-arm64.md) MAME 2377, Chonky 52, orbum 324 source-policy controls (180 comparison-policy differences), original AArch64/QEMU 9765 arithmetic pairs and 14350 bounded memory controls. [J6](docs/analysis/phase-j-replay.md) bounded trace contract, 16 capture parser controls and 16 actual generated sample executions including logged external effects and chained entry memory. [J7](docs/analysis/phase-j-assembler.md) 24 assembler pairs, ten malformed observations, 18 SRX conversions and 21 unit-policy observations/14 primary checks. All findings scoped; no hardware or whole-runtime claim.

Latest native revision c011b3c: Linux [48033134100](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033134100), sanitizer [48033134067](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033134067) 140/140 and consumers; Linux 816/816 historical rows. Integrated [48038519853](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48038519853) passed; latest [48038693796](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48038693796) passed. [VCL 48038519895](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48038519895) and [AArch64 memory 48038693830](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48038693830) passed and raw artifacts independently checked; division repeat 48038693875 passed. Windows intentionally deferred.

J3 bounded finite compiled loop comparison added; CI pending. J5 host evidence retained, further host research deferred by owner. Next: validate loop results; J2 exact captured-window and image-generation feedback contract added, CI pending; CFG/runtime overlay provenance and J4 additional domains as justified; consolidate J8/J9. Preserve [I residuals](docs/analysis/phase-i-residual-ledger.md); no proprietary compiler, hardware, private inputs or production changes.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
