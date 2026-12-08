# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md).

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md), [I1–I9](docs/validation/phase-i-acceptance.md), [J1–J9](docs/validation/phase-j-acceptance.md) [K1–K6](docs/validation/phase-k-acceptance.md) and [L1–L4](docs/validation/phase-l-acceptance.md) accepted within documented scopes.

- Final native revision [c0d0755](https://github.com/twist84/EmotionEngine-Reference/commit/c0d075574bfe88de40f169c289aa4de94d80ceac); [Linux 48053429359](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48053429359) and [sanitizer 48053429464](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48053429464) passed 151/151 and both consumers; integrated 816/816 historical. Both final archives independently digest/CRC verified; 113/113 instrumented commands.
- [K1–K5 audit](docs/analysis/phase-k-guest-evidence.md) retains exact hpsx64 identity/source-screen, guard/alias/lifecycle, VU, device and Sony format evidence. Existing AArch64 results retained; host-specific work deferred.
- Package 0.1.0, interface/interchange/source schema 1. Phase J 148 original include and seven CLI blobs unchanged; nine additive headers. Last measured legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52, no new binary measurement.
- Windows matrix reinstated by owner on 2026-12-08; existing platform steps and cache policy retained. Last verified Windows pass before resumption: 48017990271 at de31088, 134/134 and both consumers. First restored matrix 48082087320: Linux passed; Windows failed at compilation (MSVC C4459 fixture shadowing, treated as C2220). Test-only rename applied; retry pending.

## Phase L — Accepted checkpoint

[Phase L acceptance](docs/validation/phase-l-acceptance.md) and [exact evidence audit](docs/analysis/phase-l-peer-evidence.md) consolidate all L1–L4. Final evidence implementation [93939b3](https://github.com/twist84/EmotionEngine-Reference/commit/93939b3b41a4618b0a0e4392e0c19b034308ca88); integrated 48066344736 passed 151/151, 816/816 historical and both consumers; reference validation 48066344739 passed. All optional peer gates passed within their stated scope. Final device archive 16170840545 and historical archive 16170741968 independently checked; VIF 470/470, including 280 nonzero partial-progress/zero-return cases. Complete Phase K-to-L tree review: all 157 include blobs and seven CLI source blobs unchanged; no new native implementation. Phase K sanitizer baseline retained; Windows was deferred during Phase L. Residuals remain explicit, not resolved by peer agreement. No new architectural research phase authorised.

## Post-Phase L correctness and maintainability review — Accepted

[CA1–CA5 acceptance](docs/validation/code-review-acceptance.md) and [review audit](docs/analysis/code-audit.md) retain all nine findings, corrections and evidence. Final native revision [1bbaa06](https://github.com/twist84/EmotionEngine-Reference/commit/1bbaa060c7e8014c9afb9f53e3447c58b8d60d91); integrated 48079777883 and sanitizer 48079777672 passed 155/155 and both consumers. Final compatibility revision [a653019](https://github.com/twist84/EmotionEngine-Reference/commit/a65301919c65788a340a3daceec8e29b4d953cd5), Linux [48080323424](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48080323424): 155/155 CTest, 816/816 historical comparisons, 152/152 independent headers, seven strict -O1 CLI builds plus ee-elf -O0/-O3, and 10/10 exact synthetic CLI byte comparisons. Expanded fuzz 48079202553 completed 50000 parser and 100000 analysis runs; optional SRXGEN/ERX 48080107188 passed. Final gate verified from job logs; archive digest recorded as reported, not independently downloaded. Package and schema versions unchanged.

**Next:** verify the Linux/Windows retry after the test-only MPG fixture rename. The review remains accepted within its original Linux scope; Windows resumption is a new platform validation, not a retroactive pass. Correct genuine platform failures if any. Private four-build discovery regression passed 28/28 baseline/current byte comparisons; USA 15570/15601 archived recovery, unchanged. See [aggregate/provenance](docs/analysis/sdbz-discovery-regression.md#post-ca1ca5-private-four-build-regression--2026-12-08). Do not reopen accepted architectural phases without new evidence or owner direction.

## Validation and private inputs

If local Git unavailable, verify exact tracked-source CI archive revision and digest before building. Prefer GCC 14.2/Ninja Release. Recheck legacy parity after shared inspection changes. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records existing retail baselines. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
