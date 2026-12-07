# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on `main`; verify live HEAD before writing. This is a current handover, not a chronological log. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference).
- Latest validated implementation: [2c2d9ff](https://github.com/twist84/EmotionEngine-Reference/commit/2c2d9ffd9476ff6d8affaec2b7be526ef1286df1). [Linux library CI 47851132254](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47851132254) passed 102/102 CTest, interchange and synthetic discovery checks, installed/relocated and embedded consumers. Corrected exact-source focused CTest 2/2 passed.
- Phase G1–G7 scoped work is validated; [domain index](docs/analysis/phase-g-source-audit.md) lists evidence, comparison counts and residuals. G8 integrated acceptance remains the next action.
- No user-side test currently required.

## Next action — G8 integrated acceptance

G8 local exact-source ee-elf binary matches accepted private parity hash. R5-to-Phase-G tree comparison found 24 new public headers, no modified/removed existing public headers, only mwo3/toolchain CLI changes in src. All 24 headers compile independently after relocation; extended installed and embedded consumers passed locally. Consumer fixture extension committed; verify active Linux CI and finalize acceptance report.

1. Reconcile source coverage, discrepancies and evidence limitations against the [Phase G index](docs/analysis/phase-g-source-audit.md) and [roadmap](docs/roadmap.md). Retain evidence-dependent questions explicitly; do not manufacture completeness.
2. Verify package/interface/interchange/source schema version 1 and all new headers/CLI consumers, and identify any change to shared ELF inspection since accepted private parity. Use exact tracked-source archive and local binary comparison where possible; rerun private discovery only if shared inspection behavior changes or parity cannot be established and the regression is warranted.
3. Record final scope, validated revision, Linux CI, private parity disposition and outstanding Windows validation in a dedicated Phase G acceptance report. Update README, roadmap and this handover. Do not reopen completed source audits without a concrete evidence gap.

## Accepted baselines

Original A–F (F: 16/16), discovery stages 0–7 including DOT, and R1–R5 remain accepted within their documented scopes. See the [validation acceptance index](docs/validation/index.md). Physical timing, full instruction legality, exact numerical precision, complete loader and ownership inference remain outside those acceptance claims. Package 0.1.0; C++ interface, interchange and source schemas remain version 1.

## Validation and private inputs

Linux CI is the active gate; Windows is temporarily commented out of the matrix by owner direction. Keep Windows compatibility and existing platform-specific workflow steps. Historical Windows passes apply only to their recorded revisions; final Phase G Windows validation is deferred, not passed.

For disconnected builds, use the exact tracked-source CI archive (implementation commit marker `[source-archive]` or workflow dispatch); verify its embedded Git SHA before building. Prefer GCC 14.2/Ninja Release when available. Recheck local network/build access.

Accepted R1 private regression reproduced seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports across the four pinned SDBZ executables, excluding documented revision/hash/timing fields. Accepted R1/R3/R2/R4 ee-elf binary SHA-256: `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`. See [private regression procedure](docs/analysis/sdbz-discovery-regression.md) and acceptance reports for pins. Inputs remain private in the owner's Library; recheck availability and hashes if required. Never publish proprietary executables, captured code or private address inventories.

## Handover maintenance

Replace superseded current status here. Detailed source findings and validation belong in domain audits and the chronological ledger, not duplicated here. Preserve earlier checkpoints by immutable links. No production repository changes, licence selection or upstream submissions.
