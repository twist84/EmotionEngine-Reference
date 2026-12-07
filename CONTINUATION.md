# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on `main`; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference).
- Phase G is [accepted within scope, 8/8 stages](docs/validation/phase-g-acceptance.md). Latest validated implementation/consumer revision [75c73f2](https://github.com/twist84/EmotionEngine-Reference/commit/75c73f2a4d9776bcd1499adb3450615ad666a908).
- [Linux library CI 47853876465](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47853876465) passed 102/102 CTest, historical numerical and interchange/discovery checks, and both extended installed/relocated and embedded consumers.
- Exact-source GCC 14.2/Ninja Release validation: 24/24 independent installed headers compiled, both extended consumer modes passed, five new CLI interchange tests passed. ee-elf SHA-256 matches the accepted private baseline; no fresh retail replay required.
- Original A–F (F: 16/16), discovery stages 0–7 including DOT, and R1–R5 remain accepted within their documented scopes. Package 0.1.0; C++ interface, interchange and source schema version 1.

## Next action — Phase H

Owner-authorised [Phase H](docs/roadmap.md#phase-h--additional-architecture-toolchain-and-analysis-research) active; [source inventory](docs/analysis/phase-h-source-audit.md) 21 distinct GitHub pins. H1 archive identities verified, rendered primary GS PDF access blocked. H3.1–4 scoped [Rabbitizer comparison](docs/analysis/phase-h-decoders.md) validated: implementation [d7eed19](https://github.com/twist84/EmotionEngine-Reference/commit/d7eed199dfb785d893f38f49906dc38b3e8a0a92), CI 47861212443/47861212507 passed, exact-source local native/report parity. 37019 selected words; 12416/12416 in-subset numeric matches, VSQRT GNU rendering policy confirmed, outside-VI projection differences preserved. H2.3 [LLVM object pipeline](docs/analysis/phase-h-llvm.md) at [03c5829](https://github.com/twist84/EmotionEngine-Reference/commit/03c582969a27ea56bb242e383e38c85acf3a1451), local exact-source native inspector/generic control passed (not R5900 evidence). Library CI 47862223424 passed. First optional pinned compiler CI 47862223464 failed configuration (required libc common utilities omitted from sparse checkout); corrected checkout committed, verify its new run. Next: inspect those results, repair genuine failures; while compiler build runs proceed with H4 relocation-aware fingerprint/overlay/symbol research, H1 accessible primary sources and H2 GCC/SN Systems as justified; then H5–H7 and H8. No user-side test needed; retain earlier G acceptance and version-1 interfaces.

Windows is temporarily commented out of the OS matrix by owner direction. Preserve compatibility and existing platform-specific steps. Resume routine Windows CI only after owner authorisation; final Phase G Windows validation is deferred, not passed.

## Validation and private inputs

Linux CI is the active gate. For disconnected builds, use an exact tracked-source CI archive (implementation commit marker `[source-archive]` or workflow dispatch); verify its embedded Git SHA before building. Prefer GCC 14.2/Ninja Release where available and recheck local network/build access.

Accepted private SDBZ regression: seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports across four pinned executables, excluding documented revision/hash/timing fields. Accepted ee-elf SHA-256 (including final Phase G): `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`. See [private regression procedure](docs/analysis/sdbz-discovery-regression.md). Recheck parity after shared inspection changes; use private Library inputs only if required and verify pins. Never publish proprietary executables, captured code or private address inventories.

## Handover maintenance

Replace superseded status here; detailed evidence belongs in domain audits and the [validation ledger](docs/validation/index.md). No production repository changes, licence selection or upstream submissions.
