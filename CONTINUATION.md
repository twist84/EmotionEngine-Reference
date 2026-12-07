# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-07

- Original A–F, discovery stages 0–7, R1–R5, [Phase G](docs/validation/phase-g-acceptance.md) and [Phase H8](docs/validation/phase-h-acceptance.md) remain accepted within their documented scopes.
- Last I8 implementation revision [d8d9e99](https://github.com/twist84/EmotionEngine-Reference/commit/d8d9e991cd7ab3b44b08cfcda0e5aee3319cc387). [Linux and Windows CI 47939048347](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47939048347) passed 134/134 CTest each, existing checks, 816/816 historical integer comparisons and both consumers. Structural 47939048359 passed. Windows is reinstated as an active gate. Subsequent [integrated 47942971719](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47942971719) at 78e73df passed 134/134 and historical 816/816 on each platform, both consumers; later historical fixture revision d0a9978 library CI 47944240408 passed both platforms.
- Package 0.1.0; C++ interface, interchange and source schema version 1 unchanged. Last verified local legacy ee-elf SHA-256 `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`; I7 verified all 141 include and seven CLI source files byte-identical to I6.12. Subsequent I8 changes confined to tests, workflow and evidence documentation.

## Phase I status

I1 [scoped acceptance](docs/validation/phase-i1-acceptance.md): alternate main/supplement rendered pages recovered; I2 pinned GCC/GAS 16/16 actual object fixtures accepted within scope, distinguishing compiler loops and SN identity residual; I3 21-pin screen accepted (2 executed tools, 18 source-inspected, 1 manual identity). [Residual audit](docs/analysis/phase-i-residual-research.md).

| Stage | Scoped outcome |
| --- | --- |
| I4 | [Advanced static analysis](docs/validation/phase-i4-acceptance.md), 123/123 Linux |
| I5 | [Independent execution](docs/validation/phase-i5-acceptance.md), 249,472 mathematical/native cases |
| I6 | [Five actual peers](docs/validation/phase-i6-acceptance.md), exact differences retained; no physical inference |
| I7 | [Robustness](docs/validation/phase-i7-acceptance.md), 134/134 Linux/Clang sanitizer, 350,000 bounded fuzz executions without observed findings |
| I8 | [Evidence reconciliation](docs/validation/phase-i8-acceptance.md), 816/816 historical integer results on each platform; no new physical hardware required |
| I9 | Next — integrated acceptance |

## Next action — I2 executable evidence, then I9

Owner authorised renewed I1 primary GS and I2 compiler research before I9. I1.2 rendered main and supplement audit complete within scope; exact mirror byte identity and physical residuals retained. Expanded GCC/GAS 47942146628 and contributor LLVM 47942146451 passed; artifact identities and raw observation interpretation pending. Upstream LLVM I2.3 initial configure failed due to default ClangIR; corrected with CLANG_ENABLE_CIR=OFF, build/object results pending. I2.4 [historical source audit](docs/analysis/phase-i-historical-compilers.md) and optional public GCC 3.2.3 source build added; original 47944240262 built successfully but three function-layout fixtures failed; inspect stderr/artifacts and fix fixture issues. Next inspect actual compiler objects and resolve genuine build/fixture failures; retain explicit inconclusive loop observations. Active revised compiler/cache runs: modern GCC/GAS 47946292772, contributor LLVM 47946292719, upstream LLVM 47946292663, historical GCC 47946292783; earlier corrected upstream LLVM 47943841271 remains running at inspection. Owner requested [CI modernisation and caches](docs/validation/ci-cache-policy.md): 17 action upgrades, exact toolchain/Windows/QEMU caches, native Linux ccache and Go caching. Structural 47946292903, VCL 47946292680 and Iris 47946292764 passed; latest integrated library 47946292740 and sanitizer 47946292733 pending. Verify cache cold/warm behavior and latest integrated results before I9. The I9 preflight in the residual audit confirms all 148 include/src blobs identical to I6.12; package and separate version-1 contracts preserved. No new binary rebuild claimed. Then verify all four separate version contracts, installed/relocated and embedded consumers, complete Linux/Windows gates, current sanitizer/fuzz evidence and legacy inspection parity. Consolidate Phase I acceptance and explicit residual ledger; do not reopen scoped accepted milestones without new evidence. Owner explicitly excludes new physical measurements as an acceptance blocker. Keep I1/H1 mirror identity and physical GS residuals, H2/I2 toolchain, H7.4 evidence residuals and H6-D1/H7-D1 source-only dispositions. Preserve EE-019 withdrawal and I6 discrepancies. No claim of complete architecture, physical correctness or universal memory safety.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
