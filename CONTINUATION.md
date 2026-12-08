# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md).

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md), [I1–I9](docs/validation/phase-i-acceptance.md), [J1–J9](docs/validation/phase-j-acceptance.md) [K1–K6](docs/validation/phase-k-acceptance.md) and [L1–L4](docs/validation/phase-l-acceptance.md) accepted within documented scopes.

- Final native revision [c0d0755](https://github.com/twist84/EmotionEngine-Reference/commit/c0d075574bfe88de40f169c289aa4de94d80ceac); [Linux 48053429359](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48053429359) and [sanitizer 48053429464](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48053429464) passed 151/151 and both consumers; integrated 816/816 historical. Both final archives independently digest/CRC verified; 113/113 instrumented commands.
- [K1–K5 audit](docs/analysis/phase-k-guest-evidence.md) retains exact hpsx64 identity/source-screen, guard/alias/lifecycle, VU, device and Sony format evidence. Existing AArch64 results retained; host-specific work deferred.
- Package 0.1.0, interface/interchange/source schema 1. Phase J 148 original include and seven CLI blobs unchanged; nine additive headers. Last measured legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52, no new binary measurement.
- Windows matrix intentionally deferred by owner; retain platform steps/cache policy. Last Windows pass 48017990271 at de31088, 134/134 and both consumers.

## Phase L — Accepted checkpoint

[Phase L acceptance](docs/validation/phase-l-acceptance.md) and [exact evidence audit](docs/analysis/phase-l-peer-evidence.md) consolidate all L1–L4. Final evidence implementation [93939b3](https://github.com/twist84/EmotionEngine-Reference/commit/93939b3b41a4618b0a0e4392e0c19b034308ca88); integrated 48066344736 passed 151/151, 816/816 historical and both consumers; reference validation 48066344739 passed. All optional peer gates passed within their stated scope. Final device archive 16170840545 and historical archive 16170741968 independently checked; VIF 470/470, including 280 nonzero partial-progress/zero-return cases. Complete Phase K-to-L tree review: all 157 include blobs and seven CLI source blobs unchanged; no new native implementation. Phase K sanitizer baseline retained; Windows remains deferred. Residuals remain explicit, not resolved by peer agreement. No new architectural research phase authorised.

## Current work — Code audit (authorised)

[Code audit](docs/analysis/code-audit.md), baseline d6aa3b19. [4c88278](https://github.com/twist84/EmotionEngine-Reference/commit/4c8827855a90bfdfd343c58e61c3f94fe8f096b0) exact tracked-source artifact 16171686271 verified; local GCC 14.2 152/152 isolated public headers pass, ee-elf strict O0/O3 pass, O1 warning-as-error reproduced. Release ee-elf digest matches previous measured binary. Checked-in audit helper reproduced all four CLI robustness findings. CA-001–005 open; CA-006 fuzz coverage gap recorded. Integrated 48069302721 passed. CA1 scoped complete. CA2 first batch expands ELF fuzz coverage (symbols, REL/RELA, raw fields and borrowed names, end/malformed indices; 13 original seeds). Shared CA-005 name-scanning concerns extend to GP and symbol range queries and named debug sections; no new native parser defect established. First expanded fuzz 48070497251 and integrated 48070497311 passed; downloaded artifact 16172546669 verified digest, CRC and exact revision, 50000 parser and 100000 analysis runs. Follow-up [70f36b7](https://github.com/twist84/EmotionEngine-Reference/commit/70f36b73558a7d498e937afdd1aae2ea15a19d84) fuzz 48071286508 passed and artifact 16172866825 independently checked: 53 parser and 32 analysis seed hashes, 50000 parser and 100000 analysis executions, no reported findings. Integrated 48071286517 pending at inspection. CA2 scoped coverage audit complete, CA-006 addressed in bounded sampling; CA-005 remains open. Next CA3 ISA/VU and device state validation, arithmetic and publication boundaries, then CA4 and CA5. No production changes. Preserve Windows deferral, Phase L boundaries and interface versions.

## Validation and private inputs

If local Git unavailable, verify exact tracked-source CI archive revision and digest before building. Prefer GCC 14.2/Ninja Release. Recheck legacy parity after shared inspection changes. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records existing retail baselines. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
