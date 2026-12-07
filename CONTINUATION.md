# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on `main`; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference).
- Phase G is [accepted within scope, 8/8 stages](docs/validation/phase-g-acceptance.md). Latest validated implementation/consumer revision [75c73f2](https://github.com/twist84/EmotionEngine-Reference/commit/75c73f2a4d9776bcd1499adb3450615ad666a908).
- [Linux library CI 47853876465](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47853876465) passed 102/102 CTest, historical numerical and interchange/discovery checks, and both extended installed/relocated and embedded consumers.
- Exact-source GCC 14.2/Ninja Release validation: 24/24 independent installed headers compiled, both extended consumer modes passed, five new CLI interchange tests passed. ee-elf SHA-256 matches the accepted private baseline; no fresh retail replay required.
- Original A–F (F: 16/16), discovery stages 0–7 including DOT, and R1–R5 remain accepted within their documented scopes. Package 0.1.0; C++ interface, interchange and source schema version 1.

## Next action — Phase H

Owner-authorised [Phase H](docs/roadmap.md#phase-h--additional-architecture-toolchain-and-analysis-research) active; [source inventory](docs/analysis/phase-h-source-audit.md) 21 pins. H1 primary GS PDF rendering blocked. H3.1–4 scoped [Rabbitizer](docs/analysis/phase-h-decoders.md) validated (37019 selected words, 12416/12416 reviewed-subset operand matches; original H3.2–3 counts unchanged). H2.3 [LLVM pipeline](docs/analysis/phase-h-llvm.md) implemented; initial missing libc checkout fixed, corrected [optional compiler run 47862982313](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47862982313) building at inspection; actual objects pending. H4.1 [function fingerprints](docs/analysis/phase-h-static-analysis.md) API at [381fcbc](https://github.com/twist84/EmotionEngine-Reference/commit/381fcbc335d4e5fc0a0180e6a1541cf606cb1f21), exact-source local/CI passed; standalone JSON CLI and tighter bounds at [afad7eb](https://github.com/twist84/EmotionEngine-Reference/commit/afad7eb2ea0c913116aaafeba70d9a79a124c2cb), local native/CLI passed after missing iomanip correction committed with audit. Verify corrected CI and exact-source validation; proceed with H4.2 symbol-range candidates/overlay identity and relocation-aware matching limits while LLVM builds; H1/H2 residual source work, then H5–H8. No user-side test needed; preserve version-1 interfaces and earlier acceptance.

Windows is temporarily commented out of the OS matrix by owner direction. Preserve compatibility and existing platform-specific steps. Resume routine Windows CI only after owner authorisation; final Phase G Windows validation is deferred, not passed.

## Validation and private inputs

Linux CI is the active gate. For disconnected builds, use an exact tracked-source CI archive (implementation commit marker `[source-archive]` or workflow dispatch); verify its embedded Git SHA before building. Prefer GCC 14.2/Ninja Release where available and recheck local network/build access.

Accepted private SDBZ regression: seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports across four pinned executables, excluding documented revision/hash/timing fields. Accepted ee-elf SHA-256 (including final Phase G): `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`. See [private regression procedure](docs/analysis/sdbz-discovery-regression.md). Recheck parity after shared inspection changes; use private Library inputs only if required and verify pins. Never publish proprietary executables, captured code or private address inventories.

## Handover maintenance

Replace superseded status here; detailed evidence belongs in domain audits and the [validation ledger](docs/validation/index.md). No production repository changes, licence selection or upstream submissions.
