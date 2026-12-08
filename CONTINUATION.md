# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-08

- Original A–F, discovery stages 0–7, R1–R5, [Phase G](docs/validation/phase-g-acceptance.md) and [Phase H8](docs/validation/phase-h-acceptance.md) remain accepted within their documented scopes.
- Last I8 implementation revision [d8d9e99](https://github.com/twist84/EmotionEngine-Reference/commit/d8d9e991cd7ab3b44b08cfcda0e5aee3319cc387). [Linux and Windows CI 47939048347](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47939048347) passed 134/134 CTest each, existing checks, 816/816 historical integer comparisons and both consumers. Structural 47939048359 passed. Windows is reinstated as an active gate. Subsequent [integrated 47942971719](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47942971719) at 78e73df passed 134/134 and historical 816/816 on each platform, both consumers; later cache-enabled [47946292740](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47946292740) passed 134/134, 816/816 and both consumers on each platform. Warm Linux 48017990271 passed with 101/101 ccache hits; Windows job still building at checkpoint.
- Package 0.1.0; C++ interface, interchange and source schema version 1 unchanged. Last verified local legacy ee-elf SHA-256 `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`; I7 verified all 141 include and seven CLI source files byte-identical to I6.12. Subsequent I8 changes confined to tests, workflow and evidence documentation.

## Phase I status

I1 [scoped acceptance](docs/validation/phase-i1-acceptance.md): alternate main/supplement rendered pages recovered; I2 [scoped compiler acceptance](docs/validation/phase-i2-acceptance.md): 40 modern GCC/GAS, 19 contributor LLVM, 37 upstream LLVM and 28 historical GCC invocations validated; proprietary identity and modern GCC distinguishing-loop residual; I3 21-pin screen accepted (2 executed tools, 18 source-inspected, 1 manual identity). [Residual audit](docs/analysis/phase-i-residual-research.md).

| Stage | Scoped outcome |
| --- | --- |
| I4 | [Advanced static analysis](docs/validation/phase-i4-acceptance.md), 123/123 Linux |
| I5 | [Independent execution](docs/validation/phase-i5-acceptance.md), 249,472 mathematical/native cases |
| I6 | [Five actual peers](docs/validation/phase-i6-acceptance.md), exact differences retained; no physical inference |
| I7 | [Robustness](docs/validation/phase-i7-acceptance.md), 134/134 Linux/Clang sanitizer, 350,000 bounded fuzz executions without observed findings |
| I8 | [Evidence reconciliation](docs/validation/phase-i8-acceptance.md), 816/816 historical integer results on each platform; no new physical hardware required |
| I9 | Next — integrated acceptance |

## Next action — I9 integrated acceptance

I1–I8 scoped evidence complete, including verified I2 compiler objects and [CI modernisation/cache policy](docs/validation/ci-cache-policy.md). All four compiler workflows passed after historical alignment repair; warm Linux compiler cache 101/101 hits and historical GCC/binutils exact cache hits verified. Final integrated Windows 48017990271 pending at checkpoint. Confirm that result and complete I9 acceptance: four independent version contracts, source identity and last measured legacy binary parity, current integrated/sanitizer/fuzz gates and residual ledger. No new physical hardware required. Preserve historical discrepancies, EE-019 withdrawal, H6-D1/H7-D1 and limitations; no full architecture or universal memory-safety claim.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
