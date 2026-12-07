# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on `main`; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference).
- Phase G is [accepted within scope, 8/8 stages](docs/validation/phase-g-acceptance.md). Latest validated implementation/consumer revision [75c73f2](https://github.com/twist84/EmotionEngine-Reference/commit/75c73f2a4d9776bcd1499adb3450615ad666a908).
- [Linux library CI 47853876465](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47853876465) passed 102/102 CTest, historical numerical and interchange/discovery checks, and both extended installed/relocated and embedded consumers.
- Exact-source GCC 14.2/Ninja Release validation: 24/24 independent installed headers compiled, both extended consumer modes passed, five new CLI interchange tests passed. ee-elf SHA-256 matches the accepted private baseline; no fresh retail replay required.
- Original A–F (F: 16/16), discovery stages 0–7 including DOT, and R1–R5 remain accepted within their documented scopes. Package 0.1.0; C++ interface, interchange and source schema version 1.

## Next action — Phase H

Owner-authorised [Phase H](docs/roadmap.md#phase-h--additional-architecture-toolchain-and-analysis-research) active; [source inventory](docs/analysis/phase-h-source-audit.md) 21 distinct GitHub pins. H1 archive identities verified; rendered primary GS PDF access blocked. H3.3 [actual contextual Rabbitizer comparison](docs/analysis/phase-h-decoders.md) implemented at [172aae4](https://github.com/twist84/EmotionEngine-Reference/commit/172aae46cbbe4b8a3f051cfcf2f7eaa44188f9b7); peer CI 47859552434 and library CI 47859552398 passed; local exact-source native streams/report byte parity. Original H3.2 counts preserved; 461 name aliases separated, 20 SQRT.S raw-name rows remain; scoped effects and operand observations recorded. H2.2 [later LLVM branch audit](docs/analysis/phase-h-llvm.md) records pinned MMI, COP1/VU0 lowering, ABI and scheduling differences; local clang lacks R5900 target. Next: H3 forced VSQRT rendering/operand residuals and H2 verified R5900 compiler object fixtures (optional pinned CI/build); H1 accessible primary sources and forge identity resolution in parallel, then H4–H7 as justified and H8 integrated acceptance. No user-side test required. Preserve G acceptance and version-1 interfaces.

Windows is temporarily commented out of the OS matrix by owner direction. Preserve compatibility and existing platform-specific steps. Resume routine Windows CI only after owner authorisation; final Phase G Windows validation is deferred, not passed.

## Validation and private inputs

Linux CI is the active gate. For disconnected builds, use an exact tracked-source CI archive (implementation commit marker `[source-archive]` or workflow dispatch); verify its embedded Git SHA before building. Prefer GCC 14.2/Ninja Release where available and recheck local network/build access.

Accepted private SDBZ regression: seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports across four pinned executables, excluding documented revision/hash/timing fields. Accepted ee-elf SHA-256 (including final Phase G): `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`. See [private regression procedure](docs/analysis/sdbz-discovery-regression.md). Recheck parity after shared inspection changes; use private Library inputs only if required and verify pins. Never publish proprietary executables, captured code or private address inventories.

## Handover maintenance

Replace superseded status here; detailed evidence belongs in domain audits and the [validation ledger](docs/validation/index.md). No production repository changes, licence selection or upstream submissions.
