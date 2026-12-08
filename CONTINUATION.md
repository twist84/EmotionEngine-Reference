# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md) and [Phase I (I1–I9)](docs/validation/phase-i-acceptance.md) are accepted within their documented scopes.

- Last tested revision [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126), final [Linux/Windows 48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271): 134/134 CTest, 816/816 historical integer rows and both package consumers per platform. Both platform gates passed at that revision. Owner deferred the Windows matrix on 2026-12-08; Linux remains active and Windows-specific steps are retained.
- Package 0.1.0; C++ interface, interchange and source schema 1. All 141 include and seven CLI source blobs unchanged from I6.12; last measured local legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. No fresh binary measurement implied.
- I1 rendered GS evidence accepted within scope; I2 four public compiler pipelines passed; I5 249,472 mathematical/native cases; I6 five actual peers; I7 original 350,000 and additional 150,000 bounded fuzz executions, refreshed 134-test sanitizer gate; I8 historical evidence independently verified. See the acceptance report for artifact identities and limitations.
- [CI policy](docs/validation/ci-cache-policy.md): all 17 workflows modernised; warm Linux ccache 101/101, historical GCC/binutils restored with exact inventories. Warm Windows/modern GCC/LLVM/QEMU cache measurements are optional maintenance; final Windows cold build and consumer validation passed.

## Next action — Phase J (authorised)

Phase I remains accepted; [Phase J](docs/roadmap.md#phase-j--extended-consolidation) authorised. [J1 inventory](docs/analysis/phase-j-source-audit.md): ten exact pins, hpsx64/naken_asm unresolved. [J2.2–6](docs/analysis/phase-j-discovery.md): BozoEngine eight fixtures, ps2-port-engine seven signature pairs/four name controls, native image-aware start scoring and fixed-stride lexical projection, web-recomp five isolated analyzer seed/image controls accepted within recorded scopes. [J3.2–4](docs/analysis/phase-j-vu-scheduling.md): straight-line and periodic model checks validated, including 8772 independent occupancy cases; six actual Oxide/OpenVCL arithmetic fragments and 72 mathematical component comparisons independently checked. No hardware timing, full program termination or runtime overlay execution claim.

Latest native code c095368: [Linux 48025920761](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48025920761) 138/138 CTest, 816/816 historical rows, consumers; [sanitizer 48025920767](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48025920767) 138/138 and consumers. Linux 48026106924 also passed after compiler invocation repair; web-recomp 48026451036 passed and its artifact verified. Integrated run [48026451223](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48026451223) passed. Windows deferred by owner.

J3.4 finite unfolded schedule coverage, live-in readiness and original recurrence controls added; integrated/sanitizer validation pending. J4/J5 initial lineage and source review started. J3.3 two additional compiled controls added for component masks, Q synchronization and explicit E/delay. Next: verify compiler outputs and expand P/loop scheduling; isolated MAME FMAC/publication comparison added; MAME artifact verified (2377 cases). J5.1 original AArch64 division lowering executable experiment added; optional QEMU-user validation pending. Continue ARM64 memory, alias and allocator audits separately. J2 full guard/CFG provenance, runtime feedback and overlay residency remain open, do not equate synthetic analyzer seeds with execution. Progress J4–J7 independently; preserve [I residuals](docs/analysis/phase-i-residual-ledger.md), no proprietary compiler, hardware or production changes.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
