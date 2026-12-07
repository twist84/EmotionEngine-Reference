# Current continuation

Read [AGENTS.md](AGENTS.md) first. This is the current handover, not a chronological log. Historical checkpoints are indexed in [documentation history](docs/history/README.md).

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference), work directly on `main`.
- Latest implementation: R4.6 native hardware inventory at 77cf29b, accepted; [integrated CI 47814338148](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47814338148) passed Linux and Windows.
- R4.1–R4.6 accepted; [R4 acceptance](docs/validation/r4-hardware-acceptance.md) records individual evidence boundaries, six focused local passes and identical ee-elf binary SHA-256 versus R1/R3.
- No user-side test currently required.

## Next action — R2 residual VU/COP2

Review the [F2 acceptance](docs/isa/vu-reference-acceptance.md), [encoding](docs/isa/vu-encoding-audit.md), [control](docs/isa/vu-control-audit.md), [flag](docs/isa/vu-flag-audit.md), [numerical](docs/isa/vu-numerical-audit.md) and primary manual audits. Identify remaining independently verifiable unit/context, placement, control-register and transfer constraints before adding narrowly scoped primary projections; distinguish hardware-probe-only issues and defer historical numerical work to R5. Do not reopen the accepted 288 fixed patterns without new evidence. Verify current HEAD/tree before editing.

## Accepted baselines — do not reopen without new evidence

| Milestone | Acceptance |
| --- | --- |
| Phases A–E and F | Original F scope 16/16, [acceptance report](docs/validation/phase-f-acceptance.md); integrated implementation c1e33b3, CI 47700582800 both passed |
| Discovery stages 0–7, including DOT | [Discovery acceptance](docs/validation/discovery-acceptance.md); static and optional runtime evidence, no exclusive ownership or character identity inferred |
| R3 formats | [R3 acceptance](docs/validation/r3-formats-acceptance.md); implementation b225700, fixture correction 17c740a, CI 47794363331 both passed |
| R1 scalar ISA | [R1 acceptance](docs/validation/r1-scalar-acceptance.md); implementation 5539484, CI 47803138109 both passed; 267/267 primary patterns, four aggregate, one ADDI reconciliation; zero selector/peer conflicts and unclassified leaves |
| R4 hardware interfaces | [R4 acceptance](docs/validation/r4-hardware-acceptance.md); implementation 77cf29b, CI 47814338148 both passed; 137 register rows, six focused local checks, identical ee-elf binary |

R4 is accepted; R2 residual VU/COP2 and then R5 historical numerical work remain. The scoped reference is not a full emulator, linker, hardware-legality oracle or console timing model. Package 0.1.0, interface/interchange/source schema version 1; preserve compatibility.

## Validation and private inputs

Linux CI is the immediate gate; verify Windows opportunistically. Recheck local Git/network/build availability rather than assuming a previous session's state. For disconnected local validation, use the exact tracked-source CI archive (implementation commit message marker `[source-archive]` or workflow dispatch), verify its embedded Git SHA before building. Use GCC 14.2/Ninja Release where available.

At R1 acceptance, exact-source focused local tests passed and the four pinned private SDBZ executables plus the archived USA inventory reproduced exact discovery parity: seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports, excluding documented revision/hash/timing fields. R1 and R3 ee-elf binaries were identical. See the acceptance reports and [private regression procedure](docs/analysis/sdbz-discovery-regression.md) for exact pins. Inputs are available from the user's private Library when materialized; recheck availability and hashes. Never upload proprietary executables, captured code or private address reports to GitHub. R4 exact-source ee-elf is binary-identical to the locally validated R1/R3 builds; no fresh private retail execution was required. Recheck parity at future shared inspection changes.

## Handover maintenance

Update this file by replacing superseded current status and next-action text; record detailed test counts, CI links and source evidence in the domain audit and [validation ledger](docs/validation/index.md). Keep durable rules in AGENTS.md. Preserve historical checkpoints via immutable Git links, not repeated copies of the entire log. No production repository changes, licence selection or upstream submissions.
