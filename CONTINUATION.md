# Current continuation

Read [AGENTS.md](AGENTS.md) first. This is the current handover, not a chronological log. Historical checkpoints are indexed in [documentation history](docs/history/README.md).

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference), work directly on `main`.
- R2 accepted implementation: R2.4 integration 2ca8282, fixture correction d61a1b9; CI 47819118779 both passed 75/75 CTest and both package consumers; exact-source local 8/8 and ee-elf parity.
- R4.1–R4.6 accepted; [R4 acceptance](docs/validation/r4-hardware-acceptance.md) records individual evidence boundaries, six focused local passes and identical ee-elf binary SHA-256 versus R1/R3.
- R5.1–R5.3 accepted; [R5 numerical audit](docs/validation/r5-numerical-audit.md), final implementation 8e7fe10, CI 47821176636 both Linux and Windows passed 77/77 CTest, exact pinned peer comparison and both consumer modes.
- No user-side test currently required.

## Next action — Phase G extended consolidation

Owner-authorised G1 source pins complete; [Phase G source audit](docs/analysis/phase-g-source-audit.md) indexes the seventeen pinned sources and detailed domain evidence. G3.1–5 bounded toolchain/debug metadata, generic codegen fixtures and four private metadata-only replays validated; exact MWCC identity remains deferred. G4.1–2 storage overlap and actual VCL object round-trip validated. G5.1–2 capture comparison and storage footprints validated; actual paraLLEl-GS workflow 47836471050 matched 1,223,680/1,223,680 across thirteen formats. G6.1–3 overlay and MDEBUG/entry observations validated without shared ELF inspection changes. G7.1 implementation c24fee5 exact-source local 1/1 and [CI 47838192644](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47838192644) Linux and Windows passed. G2.1 [COP1 peer source comparison](docs/analysis/phase-g-emulators.md) identifies three RSQRT zero sign policies and software flag differences; no model change justified. G3.6 PS2 GDB wire decoder 93af7f9 exact-source GCC 14.2/Ninja Release 1/1 focused test; library CI 47840637837 both platforms passed. G3.7 [binutils short-loop shape](docs/analysis/phase-g-binutils.md) additive native query d9f831f, fixture correction 4a26527: exact-source GCC 14.2/Ninja Release focused CTest 1/1 passed; structural CI 47842537797 passed; corrected library CI 47842692230 both passed; local archive rechecked 2/2 GDB and short-loop tests. G4.3–4 source review and actual VCL comparison d789a99: 19/19 scoped cases completed, 60/60 vector words and 30 expected flag/Q field differences, dedicated CI 47843772596 passed; local native control passed. Standard library CI 47843772552 both passed. G6.4 [recompiler discovery audit](docs/analysis/phase-g-recompilers.md) and opt-in wider pointer-family observation 7931e11 exact-source GCC 14.2/Ninja Release 1/1; CI 47844495981 both passed before Windows deferral; Linux-only configuration CI 47845221327 passed. G3.8 [additional toolchain audit](docs/analysis/phase-g-toolchains.md) reviews CodeDesignerPS2, ICO DVP toolchain and PS2 Fortran; additive DVP shadow fill query 0f72331, exact-source GCC 14.2/Ninja Release DVP tests 2/2 passed; Linux-only CI 47846387318 passed. G2.2 [GIF peer source audit](docs/analysis/phase-g-emulators.md) and opt-in primary PRE planner 0d0125c exact-source GCC 14.2/Ninja Release device-stream and PRE tests 2/2 passed; structural CI 47847786596 passed; library CI 47847786701 passed. G5.3 [ordered GS dependencies](docs/analysis/phase-g-gs.md) added after paraLLEl-GS source review; implementation d917cb5, direct-header include correction 98ae246; exact corrected archive GCC 14.2/Ninja Release GS CTest 5/5 passed; structural CI 47848930146 passed, corrected Linux CI 47849137508 in_progress. Verify outstanding outcome. No shared ELF change. Next: remaining justified G2 device and G7 differential observations, then G8 integrated acceptance. Verify file-level provenance and existing native scope before implementing. No required user-side test.

## Accepted baselines — do not reopen without new evidence

| Milestone | Acceptance |
| --- | --- |
| Phases A–E and F | Original F scope 16/16, [acceptance report](docs/validation/phase-f-acceptance.md); integrated implementation c1e33b3, CI 47700582800 both passed |
| Discovery stages 0–7, including DOT | [Discovery acceptance](docs/validation/discovery-acceptance.md); static and optional runtime evidence, no exclusive ownership or character identity inferred |
| R3 formats | [R3 acceptance](docs/validation/r3-formats-acceptance.md); implementation b225700, fixture correction 17c740a, CI 47794363331 both passed |
| R1 scalar ISA | [R1 acceptance](docs/validation/r1-scalar-acceptance.md); implementation 5539484, CI 47803138109 both passed; 267/267 primary patterns, four aggregate, one ADDI reconciliation; zero selector/peer conflicts and unclassified leaves |
| R2 primary VU/COP2 | [R2 acceptance](docs/validation/r2-vu-acceptance.md); implementation 2ca8282, fixture correction d61a1b9, CI 47819118779 both passed; local 8/8 and identical ee-elf |
| R5 historical numerical evidence | [R5 acceptance](docs/validation/r5-numerical-audit.md); implementation 8e7fe10, CI 47821176636 both passed 77/77, independent reported pairs 2/2 source-observed, peer expectations 76/77 |
| R4 hardware interfaces | [R4 acceptance](docs/validation/r4-hardware-acceptance.md); implementation 77cf29b, CI 47814338148 both passed; 137 register rows, six focused local checks, identical ee-elf binary |

R1–R5 are accepted within their recorded scopes. The scoped reference is not a full emulator, linker, hardware-legality oracle or console timing model. Package 0.1.0, interface/interchange/source schema version 1; preserve compatibility.

## Validation and private inputs

Linux CI is the active gate; Windows matrix entry is temporarily commented out by owner direction. Preserve Windows compatibility and revisit Windows validation when authorised. Historical Windows results remain valid only for their recorded revisions. Recheck local Git/network/build availability rather than assuming a previous session's state. For disconnected local validation, use the exact tracked-source CI archive (implementation commit message marker `[source-archive]` or workflow dispatch), verify its embedded Git SHA before building. Use GCC 14.2/Ninja Release where available.

At R1 acceptance, exact-source focused local tests passed and the four pinned private SDBZ executables plus the archived USA inventory reproduced exact discovery parity: seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports, excluding documented revision/hash/timing fields. R1 and R3 ee-elf binaries were identical. See the acceptance reports and [private regression procedure](docs/analysis/sdbz-discovery-regression.md) for exact pins. Inputs are available from the user's private Library when materialized; recheck availability and hashes. Never upload proprietary executables, captured code or private address reports to GitHub. R2 and R4 exact-source ee-elf are binary-identical to the locally validated R1/R3 builds; no fresh private retail execution was required. Recheck parity at future shared inspection changes.

## Handover maintenance

Update this file by replacing superseded current status and next-action text; record detailed test counts, CI links and source evidence in the domain audit and [validation ledger](docs/validation/index.md). Keep durable rules in AGENTS.md. Preserve historical checkpoints via immutable Git links, not repeated copies of the entire log. No production repository changes, licence selection or upstream submissions.
