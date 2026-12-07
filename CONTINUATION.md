# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on `main`; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference).
- Phase G is [accepted within scope, 8/8 stages](docs/validation/phase-g-acceptance.md). Latest validated implementation/consumer revision [75c73f2](https://github.com/twist84/EmotionEngine-Reference/commit/75c73f2a4d9776bcd1499adb3450615ad666a908).
- [Linux library CI 47853876465](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47853876465) passed 102/102 CTest, historical numerical and interchange/discovery checks, and both extended installed/relocated and embedded consumers.
- Exact-source GCC 14.2/Ninja Release validation: 24/24 independent installed headers compiled, both extended consumer modes passed, five new CLI interchange tests passed. ee-elf SHA-256 matches the accepted private baseline; no fresh retail replay required.
- Original A–F (F: 16/16), discovery stages 0–7 including DOT, and R1–R5 remain accepted within their documented scopes. Package 0.1.0; C++ interface, interchange and source schema version 1.

## Next action — Phase H

Owner-authorised [Phase H](docs/roadmap.md#phase-h--additional-architecture-toolchain-and-analysis-research) active; [source inventory](docs/analysis/phase-h-source-audit.md) 21 pins. H1 primary GS PDF rendering blocked. H3.1–4 scoped [Rabbitizer](docs/analysis/phase-h-decoders.md) validated. H2.3 [actual pinned LLVM compiler](docs/analysis/phase-h-llvm.md) CI 47862982313 passed (14 objects, 5 negative controls, 75/75 recognized words); short-loop control inconclusive. H4.1–3 [fingerprints, ranges, overlays and candidate matching](docs/analysis/phase-h-static-analysis.md) validated; H4.3 Linux CI 47870117363 passed 109/109 and both consumers. Actual LLVM artifact 16081324314: 11/11 declared fingerprints, 105 object-pair comparisons, 13 matches (11 self, two cross-object); division vs strict FP helper names differ, LO16-on-LQ supported, unresolved targets explicit. Both earlier Linux runs now successful after owner made repository public following Actions limit.

H4.4 linked ELF data-flow and separate version-1 ee-data-flow CLI [0f7dfe2](https://github.com/twist84/EmotionEngine-Reference/commit/0f7dfe282661962dcae0903463233bbe2dc9b376) accepted: [Linux CI 47874773020](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47874773020) passed 112/112 and both consumer modes; verified exact archive 16082619100 local 4/4 focused tests, unchanged ee-elf binary SHA-256. H4.1–4 complete within scope. H2.4 pinned GCC source screen records scalar feature gating, assembler-managed six-word erratum policy and SPU extended-range compiler real-format selection; no GCC execution. H5.1 [kernel/MMU source screen](docs/analysis/phase-h-kernel-mmu.md) covers five pinned projects. H5.2 ordinary TLB register field and full-snapshot probe projections added; local strict GCC 14.2 2/2 focused CTest and exact ee-elf binary parity. H5.2 [568f4af](https://github.com/twist84/EmotionEngine-Reference/commit/568f4af479ee92f2175ebee47b2fc0c0160597a5) Linux CI 47877182992 passed 113/113 and both consumers; exact source artifact 16086086850 verified and local 2/2 passed. H5.3 additive adjacent-successor/placement query and 100 directed combinations, strict local focused 2/2 passed; Linux CI 47878205570 passed. Retain mixed scratchpad probe as residual unless stronger evidence available. H6.1 [graphics submission source screen](docs/analysis/phase-h-device-runtime.md) covers gsKit and ps2gl (seven exact blobs), independent graphics stream fixture local 1/1 and Linux CI 47878929981 passed including both consumers. H6.2 source-only runtime audit (14 pinned blobs across parallel-ps2 and Zmbor) separates transport/command/worker observations; H6-D1 comparator precondition witness recorded. Next: reusable bounded invariant fixtures and H6 scoped disposition, then H7–H8. H1 rendered GS and H2 stronger short-loop/SN Systems evidence remain residual. No user-side test needed; preserve version-1 interfaces and earlier acceptance.

Windows is temporarily commented out of the OS matrix by owner direction. Preserve compatibility and existing platform-specific steps. Resume routine Windows CI only after owner authorisation; final Phase G Windows validation is deferred, not passed.

## Validation and private inputs

Linux CI is the active gate. For disconnected builds, use an exact tracked-source CI archive (implementation commit marker `[source-archive]` or workflow dispatch); verify its embedded Git SHA before building. Prefer GCC 14.2/Ninja Release where available and recheck local network/build access.

Accepted private SDBZ regression: seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports across four pinned executables, excluding documented revision/hash/timing fields. Accepted ee-elf SHA-256 (including final Phase G): `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`. See [private regression procedure](docs/analysis/sdbz-discovery-regression.md). Recheck parity after shared inspection changes; use private Library inputs only if required and verify pins. Never publish proprietary executables, captured code or private address inventories.

## Handover maintenance

Replace superseded status here; detailed evidence belongs in domain audits and the [validation ledger](docs/validation/index.md). No production repository changes, licence selection or upstream submissions.
