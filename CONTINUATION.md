# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md) and [Phase I (I1–I9)](docs/validation/phase-i-acceptance.md) are accepted within their documented scopes.

- Last tested revision [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126), final [Linux/Windows 48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271): 134/134 CTest, 816/816 historical integer rows and both package consumers per platform. Both platform gates passed at that revision. Owner deferred the Windows matrix on 2026-12-08; Linux remains active and Windows-specific steps are retained.
- Package 0.1.0; C++ interface, interchange and source schema 1. All 141 include and seven CLI source blobs unchanged from I6.12; last measured local legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. No fresh binary measurement implied.
- I1 rendered GS evidence accepted within scope; I2 four public compiler pipelines passed; I5 249,472 mathematical/native cases; I6 five actual peers; I7 original 350,000 and additional 150,000 bounded fuzz executions, refreshed 134-test sanitizer gate; I8 historical evidence independently verified. See the acceptance report for artifact identities and limitations.
- [CI policy](docs/validation/ci-cache-policy.md): all 17 workflows modernised; warm Linux ccache 101/101, historical GCC/binutils restored with exact inventories. Warm Windows/modern GCC/LLVM/QEMU cache measurements are optional maintenance; final Windows cold build and consumer validation passed.

## Next action — Phase J (authorised)

Phase I accepted; [Phase J](docs/roadmap.md#phase-j--extended-consolidation) authorised. J1 eleven exact pins including newly resolved mikeakohn/naken_asm; hpsx64 unresolved; orbum lineage corrected to PCSX2-based rewrite. [J2](docs/analysis/phase-j-discovery.md) scoped discovery/signature/scoring/fixed-stride and web-recomp controls accepted; CFG/runtime overlay evidence remains. [J3](docs/analysis/phase-j-vu-scheduling.md) straight-line and modulo checks, 8772 occupancy controls, six arithmetic fragments/72 outputs and finite kernel unfolding accepted in bounded scopes. Extended masked/Q comparison initial failure classified; retry 48029339478 failed on adapter indentation before extended fixtures; fixed literal newline escapes and added pre-build syntax check. Fresh retry [48029764844](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48029764844) pending at checkpoint. Same-pair WAITQ/MULQ is an unresolved timing observation, not a hardware result. [J4/J5](docs/analysis/phase-j-emulator-arm64.md): MAME 2377 isolated model observations and original AArch64 lowering under QEMU 9765 quotient/remainder pairs independently checked; additional source observations and limitations recorded.

Latest native library revision aecd0a2: [Linux 48027877327](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48027877327) 139/139 CTest, 816/816 historical scalar/MMI rows, consumers; [sanitizer 48027877364](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48027877364) 139/139 and consumers; reference data [48027877383](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48027877383) passed. Later integrated 48028098359 and 48028979493 passed with 106/106 compilation cache hits. Optional [MAME 48028098558](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48028098558) and [ARM64 48028979599](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48028979599) passed with independently checked artifacts. Windows intentionally deferred.

Next: finish extended compiler retry evidence; expand P/loop compiler schedules and arbitrary finite-loop transformations, J4 scoped Chonky/orbum execution where buildable, J5 memory/alias/allocator and upstream lineage, J6/J7 independently. Preserve [I residuals](docs/analysis/phase-i-residual-ledger.md); no proprietary compiler, hardware, private inputs or production changes.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
