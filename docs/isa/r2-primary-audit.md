# R2 — Residual primary VU/COP2 audit

Original F2 acceptance and 288 fixed patterns remain intact. This audit adds independently verifiable contextual projections without extending the bounded execution model or selecting physical timing and numerical policies.

| Batch | Scope | State |
| --- | --- | --- |
| R2.1 | CCR metadata, status and lifecycle | Accepted (47815842920) |
| R2.2 | Placement, unit and launch/transfer context | Both passed (47816594199) |
| R2.3 | Nominal dependency/flag evidence and residual dispositions | Both passed (47817324766) |
| R2.4 | Integrated native/CLI and acceptance | Accepted (47819118779) |

## R2.1 — CCR metadata and lifecycle

Sony EE-VU v6.0 April 2002, printed pp.20–22,200–204,250 directly rendered and inspected 2026-12-07. Added `primary_vu_control.hpp` as a separate primary query. The 32 CCR indices comprise 16 VI, 11 named special CCRs and five reserved indices. Existing access-context and read-mask queries remain unchanged; new metadata gives write fields, named identities, representative pages and only established initial values. VI0 is constant zero. R exposes 23 bits; the FBRST write fields include transient requests in addition to the readable enable bits; CMSAR1 has no documented read access. The VPU-STAT diagram identifies 13 independent status fields; do not infer a unique Ready/Run/Stop state from arbitrary raw combinations.

The state transition query separates Ready, Run and debug Stop for explicit observed reset, break, enabled D/T stop, completed E/macro, and launch/issue events. VU0 EE calls and macro issue stall when running; macro issue in debug Stop is indeterminate. VIF launch is unavailable in Run and Stop, whereas CMSAR1 write during VU1 Run is ignored. Unit restrictions follow pp.20,200–204,250. No transfer-interlock, launch-address validation, stop priority, physical TPC, register reset contents, pipeline drain, IRQ delivery or actual micro execution inferred. A caller supplies an observed stop/completion, not a raw instruction bit. Concurrent launch conflicts and register timing are deferred to R2.2. Synthetic tests cover 33 CCR queries, 65,536 status words, 60 unit/event/state contexts and three malformed contexts. New CI pending, no local or physical tests claimed.

## R2.2 — Placement, address units and launch contexts

EE-VU v6.0 rendered pp.18–19,50–55,61,63–64,127–128,175–176,204,249–250 inspected 2026-12-07. Canonical EE micro/data windows and element alignment separate from caller-observed VPU operation (p.55 describes direct access while inactive; no active bus result inferred). VCALLMS raw Imm15 and CMSAR0 values use eight-byte units; CMSAR1 uses bytes. VIF launch input is already normalized to bytes, not a raw immediate. Out-of-range or missing address with otherwise available launch yields indeterminate, not a physical trap or wrap. Concurrent VU0 EE/VIF launch explicitly indeterminate. Pair-level placement combines existing encoding/unit/E-delay queries with literal-lower suppression and nested E restriction. Delay/relative target coordinates retain unwrapped byte arithmetic and independently report in-range status; no inferred wrapped execution or indirect VI link representation. Existing execution, static flow and encoding APIs unchanged. Fixtures cover 196608 aperture contexts, 524288 launch queries, 5242880 delay/target combinations, 256 placement contexts and directed malformed/conflict tests. R2.1 Linux passed (47815842920), Windows pending at inspection. New CI pending; no local/physical tests claimed.

## R2.3 — Dependency, publication and flag classes

Rendered EE-VU v6.0 pp.40–41,44–46,48–50,211 inspected 2026-12-07. New separate queries classify actual pending ordinary destinations: micro VF read hazards use lane overlap, same-pair dependency does not stall, VI load dependency waits while ordinary IALU forwards; macro checks nonconstant register number including cross-bank and WAW. Micro WAW, special-register resource policy and asynchronous conflicts remain separate/unspecified. Explicit same-S ordinary whole-register write priority COP2 > upper > lower, never merges disjoint lane writes. Nominal T-to-S four cycles for FMAC and VI loads/calculations, IALU forwarding after one; T-to-F seven/thirteen for FDIV. No physical timing assertion. Flag effect classes preserve MAC, current and sticky STATUS, product sticky, CLIP and SQRT D clear independently; same-pair CLIP/FCSET lower replacement, FMAC/FSSET unresolved. Independent FDIV/FSSET retirement precedence remains unresolved. Existing F2 flag/transfer and execution APIs unchanged; see F2 control, encoding and numerical audit for remaining probes. Fixtures: 262144 VF operand pairs each with four queries (1048576), 16 VI contexts each with five queries (80), 8 writer priorities, 10 flag classes, 81 flag pair classes, 7 nominal publication queries and directed malformed inputs. R2.1 both passed, R2.2 Linux passed, Windows pending at inspection. New CI pending; no local or physical execution claimed.

## R2.4 — Integrated inventory

The native finite inventory derives 32 CCR slots, four windows, 60 lifecycle contexts, six nominal publications, nine flag effects, 81 collision contexts and eight writer combinations directly from the R2 primary APIs. Separate version-1 CLI mode, directed actual CLI validation and installed/embedded consumer checks added. Arbitrary operand/launch/placement contexts stay in the native APIs; no new timing or execution policy. R2.2 and R2.3 both passed Linux and Windows. Integrated CI and exact-source local binary parity remain to be verified.

Local GCC 14.2 Release exposed two maybe-uninitialized warnings in the existing R2.1 fixture's optional comparisons. Compare presence and concrete expected value separately; no expected result, API or warning policy changed. Rebuild from the corrected exact-source archive before acceptance.

Corrected exact-source local Release 8/8 and ee-elf binary parity; Linux/Windows integrated CI both 75/75 CTest and package consumers passed. [Scoped R2 acceptance](../validation/r2-vu-acceptance.md) controls the final evidence boundary.
