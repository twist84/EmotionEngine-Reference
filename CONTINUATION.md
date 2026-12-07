# Current continuation

Read [AGENTS.md](AGENTS.md) first. This is the current handover, not a chronological log. Historical checkpoints are indexed in [documentation history](docs/history/README.md).

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference), work directly on `main`.
- Latest implementation at review: [5c54405](https://github.com/twist84/EmotionEngine-Reference/commit/5c5440577d74da9d4f84d4e1a9e5f46e064f37a7). Verify live HEAD/tree and any concurrent changes before editing.
- R4.1 INTC/timers accepted; [library CI 47804964540](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47804964540) passed Linux and Windows, [reference CI 47804964557](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47804964557) passed.
- R4.2 DMAC register batch implemented; [library CI 47805890938](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47805890938): Linux: Passed; Windows: Passed at inspection. Recheck before further implementation; repair genuine failures.
- No new local build or physical hardware execution claimed for R4.1/R4.2. No user-side test currently required.

## Next action — R4.2 continuation

Continue the [R4 primary hardware audit](docs/hardware/r4-primary-audit.md) after the CI gate:

1. Review source and destination chain tag restrictions, channel-specific transfer modes and address units against EE-HW. Add narrowly scoped independent queries/tests.
2. Review MFIFO and stall boundaries, suspend/restart and explicit completion events. Do not infer physical arbitration, FIFO timing, exception delivery or remote completion.
3. Continue R4.3 VIF, R4.4 GIF/GS, R4.5 IPU/SIF, R4.6 inventory/interchange and integrated validation. See the [roadmap](docs/roadmap.md).

Current R4 code lives in `include/ee_reference/primary_device_constraints.hpp` and `tests/primary_device_constraints.cpp`. The latest batch adds nine global and 44 channel register instances, D_STAT documented cause and mask fields, CPCOND0, D_CTRL, MFIFO ring geometry and start-field observations. Existing source-observed helpers remain separate. EE-HW v6.0 pp.28–31,34–39,63–80 were reviewed through an HTML transcription; rendered-page corroboration is still outstanding.

## Accepted baselines — do not reopen without new evidence

| Milestone | Acceptance |
| --- | --- |
| Phases A–E and F | Original F scope 16/16, [acceptance report](docs/validation/phase-f-acceptance.md); integrated implementation c1e33b3, CI 47700582800 both passed |
| Discovery stages 0–7, including DOT | [Discovery acceptance](docs/validation/discovery-acceptance.md); static and optional runtime evidence, no exclusive ownership or character identity inferred |
| R3 formats | [R3 acceptance](docs/validation/r3-formats-acceptance.md); implementation b225700, fixture correction 17c740a, CI 47794363331 both passed |
| R1 scalar ISA | [R1 acceptance](docs/validation/r1-scalar-acceptance.md); implementation 5539484, CI 47803138109 both passed; 267/267 primary patterns, four aggregate, one ADDI reconciliation; zero selector/peer conflicts and unclassified leaves |

R2 residual VU/COP2 and R5 historical numerical work follow R4. The scoped reference is not a full emulator, linker, hardware-legality oracle or console timing model. Package 0.1.0, interface/interchange/source schema version 1; preserve compatibility.

## Validation and private inputs

Linux CI is the immediate gate; verify Windows opportunistically. Recheck local Git/network/build availability rather than assuming a previous session's state. For disconnected local validation, use the exact tracked-source CI archive (implementation commit message marker `[source-archive]` or workflow dispatch), verify its embedded Git SHA before building. Use GCC 14.2/Ninja Release where available.

At R1 acceptance, exact-source focused local tests passed and the four pinned private SDBZ executables plus the archived USA inventory reproduced exact discovery parity: seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports, excluding documented revision/hash/timing fields. R1 and R3 ee-elf binaries were identical. See the acceptance reports and [private regression procedure](docs/analysis/sdbz-discovery-regression.md) for exact pins. Inputs are available from the user's private Library when materialized; recheck availability and hashes. Never upload proprietary executables, captured code or private address reports to GitHub. No retail parity rerun is required for a demonstrably isolated docs change.

## Handover maintenance

Update this file by replacing superseded current status and next-action text; record detailed test counts, CI links and source evidence in the domain audit and [validation ledger](docs/validation/index.md). Keep durable rules in AGENTS.md. Preserve historical checkpoints via immutable Git links, not repeated copies of the entire log. No production repository changes, licence selection or upstream submissions.
