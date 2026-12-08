# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md) and [Phase I (I1–I9)](docs/validation/phase-i-acceptance.md) are accepted within their documented scopes.

- Last tested revision [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126), final [Linux/Windows 48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271): 134/134 CTest, 816/816 historical integer rows and both package consumers per platform. Both platform gates passed at that revision. Owner deferred the Windows matrix on 2026-12-08; Linux remains active and Windows-specific steps are retained.
- Package 0.1.0; C++ interface, interchange and source schema 1. All 141 include and seven CLI source blobs unchanged from I6.12; last measured local legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. No fresh binary measurement implied.
- I1 rendered GS evidence accepted within scope; I2 four public compiler pipelines passed; I5 249,472 mathematical/native cases; I6 five actual peers; I7 original 350,000 and additional 150,000 bounded fuzz executions, refreshed 134-test sanitizer gate; I8 historical evidence independently verified. See the acceptance report for artifact identities and limitations.
- [CI policy](docs/validation/ci-cache-policy.md): all 17 workflows modernised; warm Linux ccache 101/101, historical GCC/binutils restored with exact inventories. Warm Windows/modern GCC/LLVM/QEMU cache measurements are optional maintenance; final Windows cold build and consumer validation passed.

## Next action — Phase J (authorised)

Phase I remains accepted. Owner authorised [Phase J](docs/roadmap.md#phase-j--extended-consolidation). [J1 source inventory](docs/analysis/phase-j-source-audit.md): ten exact pins, hpsx64 and naken_asm identities unresolved. [J2.1 BozoEngine discovery screen](docs/analysis/phase-j-discovery.md) source screen complete; [J2.2 eight-fixture execution verified](docs/analysis/phase-j-discovery.md#j22--actual-bounded-discovery-comparison), source screen of ps2-port-engine and web-recomp started. [J3.1 scheduling source screen](docs/analysis/phase-j-vu-scheduling.md) started. J2.4 image-keyed start scoring and J3.2 bounded straight-line schedule checker added with original native fixtures; fresh Linux gate pending. Next: verify gate, extend explicit source producer/unknown access diagnostics, J2.3 signature collision and computed transfer peer fixtures, then compiler output checks. The ps2-port-engine exact source was recovered after a transient lookup failure; optional isolated signature fixture workflow added. Verify its fresh artifact and integrated/sanitizer results; no peer signature acceptance until inspected. Linux-only [matrix run 48022572461](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48022572461) passed at 7945032: 134/134 CTest, 816/816 historical rows and both consumers; 101/101 ccache hits. Prior both-platform run 48021480831 passed. Windows deferred by owner, not a fresh Windows pass. Preserve [I residuals](docs/analysis/phase-i-residual-ledger.md), no proprietary or new hardware requirement, no production changes.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
