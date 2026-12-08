# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md) and [Phase I (I1–I9)](docs/validation/phase-i-acceptance.md) are accepted within their documented scopes.

- Last tested revision [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126), final [Linux/Windows 48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271): 134/134 CTest, 816/816 historical integer rows and both package consumers per platform. Both platform gates passed at that revision. Owner deferred the Windows matrix on 2026-12-08; Linux remains active and Windows-specific steps are retained.
- Package 0.1.0; C++ interface, interchange and source schema 1. All 141 include and seven CLI source blobs unchanged from I6.12; last measured local legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. No fresh binary measurement implied.
- I1 rendered GS evidence accepted within scope; I2 four public compiler pipelines passed; I5 249,472 mathematical/native cases; I6 five actual peers; I7 original 350,000 and additional 150,000 bounded fuzz executions, refreshed 134-test sanitizer gate; I8 historical evidence independently verified. See the acceptance report for artifact identities and limitations.
- [CI policy](docs/validation/ci-cache-policy.md): all 17 workflows modernised; warm Linux ccache 101/101, historical GCC/binutils restored with exact inventories. Warm Windows/modern GCC/LLVM/QEMU cache measurements are optional maintenance; final Windows cold build and consumer validation passed.

## Next action — Phase J (authorised)

Phase I accepted; [Phase J](docs/roadmap.md#phase-j--extended-consolidation) authorised. J1 eleven exact pins; hpsx64 unresolved. [J2](docs/analysis/phase-j-discovery.md) bounded discovery/signature/scoring/fixed-stride/web-recomp and exact captured-window/generation feedback contracts validated; actual overlay residency and general CFG guard proof remain outside scope. [J3](docs/analysis/phase-j-vu-scheduling.md) schedule/modulo/finite unfolding, twelve arithmetic fragments/132 component results, 8772 occupancy cases, 20 actual compiled loop value-flow evaluations verified (12 strict read-window matches, eight extra-read observations). Same-pair WAITQ/MULQ unresolved; P prior WAITP observed. OpenVCL default/-L identical with one extra read; explicit generic-disable removes it. [J4/J5](docs/analysis/phase-j-emulator-arm64.md) scoped peer findings and existing AArch64 evidence retained; further host-specific work deferred following scope discussion. [J6](docs/analysis/phase-j-replay.md) 16 parser controls, 16 actual replay executions, bounded native contract; [J7](docs/analysis/phase-j-assembler.md) 24 pairs, ten malformed observations, 18 SRX conversions and 21 unit-policy observations/14 primary checks. No hardware or whole-runtime claim.

Latest native revision [28b856f](https://github.com/twist84/EmotionEngine-Reference/commit/28b856f77251b4a6935f7f55d64701cc99bb8d13): [Linux 48040567515](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040567515) 141/141, 816/816 historical rows, package consumers and 107/108 cache hits; [sanitizer 48040567435](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040567435) 141/141 and consumers. [VCL 48040300007](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040300007) passed; artifact independently checked. [Retry 48040847070](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040847070) passed, artifact independently checked; integrated [48040847285](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040847285) passed. Windows intentionally deferred.

Next: J8/J9 scoped acceptance, native package/interface and evidence audit. Prioritise PS2/MIPS consolidation, not further AArch64 host experiments. Preserve [I residuals](docs/analysis/phase-i-residual-ledger.md); no proprietary compiler, hardware, private inputs or production changes.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
