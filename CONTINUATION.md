# Current continuation

Read [AGENTS.md](AGENTS.md) first. This is the current handover, not a chronological log. Historical checkpoints are indexed in [documentation history](docs/history/README.md).

## Verified checkpoint — 2026-12-07

- Repository: [twist84/EmotionEngine-Reference](https://github.com/twist84/EmotionEngine-Reference), work directly on `main`.
- R2 accepted implementation: R2.4 integration 2ca8282, fixture correction d61a1b9; CI 47819118779 both passed 75/75 CTest and both package consumers; exact-source local 8/8 and ee-elf parity.
- R4.1–R4.6 accepted; [R4 acceptance](docs/validation/r4-hardware-acceptance.md) records individual evidence boundaries, six focused local passes and identical ee-elf binary SHA-256 versus R1/R3.
- R5.1–R5.3 accepted; [R5 numerical audit](docs/validation/r5-numerical-audit.md), final implementation 8e7fe10, CI 47821176636 both Linux and Windows passed 77/77 CTest, exact pinned peer comparison and both consumer modes.
- No user-side test currently required.

## Next action — Phase G extended consolidation

Owner authorised additional project consolidation. G1 complete: 17 exact source pins, repository licence metadata and review map in [Phase G audit](docs/analysis/phase-g-source-audit.md). G4.1 local-memory overlap, G6.1 MWo3 reader and G5.1 repeated GS capture comparison exact-source GCC 14.2 Release focused 3/3. G4.1 library CI 47823559873 both passed; G6.1 CI 47823898782 Windows passed, Linux passed; G5.1 CI 47824523745 both passed. Structural CI passed for all three. At G6.1 ee-elf exact binary parity confirmed; no shared inspection change in G5.1. G6.1 standalone ee-mwo3 JSON CLI exact-source local 2/2, both library CI 47825761075 passed, ee-elf binary unchanged. G4.2 synthetic .vo local 7/7 pairs and 3/3 symbols, dedicated actual pinned VCL CI 47826509695 passed assembly and round-trip; standard library CI 47826509823 both passed. G6.2 bounded MDEBUG FDR-relative native associations exact-source local 2/2, structural CI 47827332065 passed, library CI 47827332071 both passed. G3 CodeWarrior identification active: pinned Decompedia and public release catalogue, four private metadata-only inputs reverified, exact compiler unresolved and MWo3 final two words disputed. G3.1 neutral MWo header/CLI exact-source GCC 14.2 Release 3/3, default v1 unchanged; CI 47830697366 both passed 84/84. Three pinned public reconstruction configs inspected, including mixed MWCC/MWLD versions. G3.2 bounded ee-toolchain CLI exact-source local 5/5 combined, four private SDBZ ELF identities and metadata replayed, existing ee-elf sources/headers byte-identical to accepted build. CI 47831280035 both passed. G3.3 raw DWARF1 API/CLI exact archive 04c53bf local 4/4, CI 47832793156 both passed 88/88. G3.4 debug association CLI b1f9efb exact-source local combined 5/5, CI 47833264251 both passed 89/89. G3.5 original C/C++ codegen probes and collector 4e6136b exact-source synthetic contract passed; Clang 17 generic MIPS32 control compiled/inspected all six objects at O0/O3, no R5900 or MWCC attribution. CI 47834423910 both passed. Exact compiler identification and compiler-specific discovery changes deferred pending lawful MWCC toolchain or stronger public evidence. Continue independent G6/G7 comparisons; no inferred ABI changes. G5.2 GS storage footprints 82d0696 exact-source local 3/3, library CI 47835927763 Linux passed, Windows passed (Linux 91/91); isolated actual paraLLEl-GS comparison 200c544 CI 47836471050 passed 1,223,680/1,223,680 exact across 13 formats, zero discrepancies; library CI 47836471072 both passed. G5.2 scoped source comparison complete; physical renderer/timing evidence not established. G6.3 MWo3 entry observations 931b4c5 exact-source local 5/5, CI 47837557133 both passed. G7.1 three-way checkpoint comparator c24fee5 exact-source local 1/1, CI 47838192644 Windows in_progress, Linux in_progress. Verify remaining jobs. Next remaining emulator/toolchain/VU peer comparisons, then G8. Verify file-level provenance and compare with existing native reference before implementing. R1–R5 remain accepted; no required user-side test.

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

Linux CI is the immediate gate; verify Windows opportunistically. Recheck local Git/network/build availability rather than assuming a previous session's state. For disconnected local validation, use the exact tracked-source CI archive (implementation commit message marker `[source-archive]` or workflow dispatch), verify its embedded Git SHA before building. Use GCC 14.2/Ninja Release where available.

At R1 acceptance, exact-source focused local tests passed and the four pinned private SDBZ executables plus the archived USA inventory reproduced exact discovery parity: seven-mode USA report, twelve private residual sets, sixteen static reports and four consumer exports, excluding documented revision/hash/timing fields. R1 and R3 ee-elf binaries were identical. See the acceptance reports and [private regression procedure](docs/analysis/sdbz-discovery-regression.md) for exact pins. Inputs are available from the user's private Library when materialized; recheck availability and hashes. Never upload proprietary executables, captured code or private address reports to GitHub. R2 and R4 exact-source ee-elf are binary-identical to the locally validated R1/R3 builds; no fresh private retail execution was required. Recheck parity at future shared inspection changes.

## Handover maintenance

Update this file by replacing superseded current status and next-action text; record detailed test counts, CI links and source evidence in the domain audit and [validation ledger](docs/validation/index.md). Keep durable rules in AGENTS.md. Preserve historical checkpoints via immutable Git links, not repeated copies of the entire log. No production repository changes, licence selection or upstream submissions.
