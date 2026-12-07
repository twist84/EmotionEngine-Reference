# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on `main`; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference).
- Phase G is [accepted within scope, 8/8 stages](docs/validation/phase-g-acceptance.md). Latest validated implementation/consumer revision [75c73f2](https://github.com/twist84/EmotionEngine-Reference/commit/75c73f2a4d9776bcd1499adb3450615ad666a908).
- [Linux library CI 47853876465](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47853876465) passed 102/102 CTest, historical numerical and interchange/discovery checks, and both extended installed/relocated and embedded consumers.
- Exact-source GCC 14.2/Ninja Release validation: 24/24 independent installed headers compiled, both extended consumer modes passed, five new CLI interchange tests passed. ee-elf SHA-256 matches the accepted private baseline; no fresh retail replay required.
- Original A–F (F: 16/16), discovery stages 0–7 including DOT, and R1–R5 remain accepted within their documented scopes. Package 0.1.0; C++ interface, interchange and source schema version 1.

## Next action — Phase H

Owner-authorised [Phase H](docs/roadmap.md#phase-h--additional-architecture-toolchain-and-analysis-research) active; [source inventory](docs/analysis/phase-h-source-audit.md) 21 pins. H1 primary GS PDF rendering blocked. H3.1–4 scoped [Rabbitizer](docs/analysis/phase-h-decoders.md) validated. H2.3 [actual pinned LLVM compiler](docs/analysis/phase-h-llvm.md) CI 47862982313 passed: 14 objects, 5 CPU-feature rejections, 75/75 recognized words; all source/object hashes verified, 14/14 local native report parity; short-loop control inconclusive. H4.1–2 [fingerprints, symbol/overlay observations](docs/analysis/phase-h-static-analysis.md) validated, combined CI 47867147265 passed at 73a0bed. Actual compiler objects: 11 declared ranges, 10 fingerprint successes, one LO16-on-LQ conservative rejection; division and strict FP addition identical code/shape but distinct helper symbols. H4.3 matching validated at [0869682](https://github.com/twist84/EmotionEngine-Reference/commit/08696821824c2dd8f55f803ec9b793bba68a6c65): Linux CI 47870117363 passed 109/109 CTest and both consumer modes; exact-source local GCC 14.2 3/3 directed tests passed. Both Linux runs 47869788054 and 47870117363 now report success after owner made the repository public following the Actions usage limit. Original LLVM artifact 16081324314: 14 objects, 11/11 declared fingerprints, 105 unordered comparisons including self-pairs, 13 matches (11 self, two cross-object). Division/strict FP addition preserve differing helper names, shuffle HI16/LO16-on-LQ supported with two unresolved targets. H4.4 initial bounded graph low-word data-flow native API and directed tests implemented; local strict GCC 14.2 new and legacy flow CTest 2/2 passed. Next: inspect H4.4 Linux CI and exact source, add linked ELF mapping and additive CLI interchange with independent fixtures, recheck legacy ee-elf binary parity, then H1/H2 residual source work and H5–H8. No user-side test needed; preserve version-1 interfaces and earlier acceptance.

Windows is temporarily commented out of the OS matrix by owner direction. Preserve compatibility and existing platform-specific steps. Resume routine Windows CI only after owner authorisation; final Phase G Windows validation is deferred, not passed.

## Validation and private inputs

Linux CI is the active gate. For disconnected builds, use an exact tracked-source CI archive (implementation commit marker `[source-archive]` or workflow dispatch); verify its embedded Git SHA before building. Prefer GCC 14.2/Ninja Release where available and recheck local network/build access.

Accepted private SDBZ regression: seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports across four pinned executables, excluding documented revision/hash/timing fields. Accepted ee-elf SHA-256 (including final Phase G): `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`. See [private regression procedure](docs/analysis/sdbz-discovery-regression.md). Recheck parity after shared inspection changes; use private Library inputs only if required and verify pins. Never publish proprietary executables, captured code or private address inventories.

## Handover maintenance

Replace superseded status here; detailed evidence belongs in domain audits and the [validation ledger](docs/validation/index.md). No production repository changes, licence selection or upstream submissions.
