# R2 — Residual primary VU/COP2 audit

Original F2 acceptance and 288 fixed patterns remain intact. This audit adds independently verifiable contextual projections without extending the bounded execution model or selecting physical timing and numerical policies.

| Batch | Scope | State |
| --- | --- | --- |
| R2.1 | CCR metadata, status and lifecycle | Linux passed (47815842920); Windows pending at inspection |
| R2.2 | Placement, unit and launch/transfer context | Implemented; CI pending |
| R2.3 | Nominal dependency/flag evidence and residual dispositions | Pending |
| R2.4 | Integrated native/CLI and acceptance | Pending |

## R2.1 — CCR metadata and lifecycle

Sony EE-VU v6.0 April 2002, printed pp.20–22,200–204,250 directly rendered and inspected 2026-12-07. Added `primary_vu_control.hpp` as a separate primary query. The 32 CCR indices comprise 16 VI, 11 named special CCRs and five reserved indices. Existing access-context and read-mask queries remain unchanged; new metadata gives write fields, named identities, representative pages and only established initial values. VI0 is constant zero. R exposes 23 bits; the FBRST write fields include transient requests in addition to the readable enable bits; CMSAR1 has no documented read access. The VPU-STAT diagram identifies 13 independent status fields; do not infer a unique Ready/Run/Stop state from arbitrary raw combinations.

The state transition query separates Ready, Run and debug Stop for explicit observed reset, break, enabled D/T stop, completed E/macro, and launch/issue events. VU0 EE calls and macro issue stall when running; macro issue in debug Stop is indeterminate. VIF launch is unavailable in Run and Stop, whereas CMSAR1 write during VU1 Run is ignored. Unit restrictions follow pp.20,200–204,250. No transfer-interlock, launch-address validation, stop priority, physical TPC, register reset contents, pipeline drain, IRQ delivery or actual micro execution inferred. A caller supplies an observed stop/completion, not a raw instruction bit. Concurrent launch conflicts and register timing are deferred to R2.2. Synthetic tests cover 33 CCR queries, 65,536 status words, 60 unit/event/state contexts and three malformed contexts. New CI pending, no local or physical tests claimed.

## R2.2 — Placement, address units and launch contexts

EE-VU v6.0 rendered pp.18–19,50–55,61,63–64,127–128,175–176,204,249–250 inspected 2026-12-07. Canonical EE micro/data windows and element alignment separate from caller-observed VPU operation (p.55 describes direct access while inactive; no active bus result inferred). VCALLMS raw Imm15 and CMSAR0 values use eight-byte units; CMSAR1 uses bytes. VIF launch input is already normalized to bytes, not a raw immediate. Out-of-range or missing address with otherwise available launch yields indeterminate, not a physical trap or wrap. Concurrent VU0 EE/VIF launch explicitly indeterminate. Pair-level placement combines existing encoding/unit/E-delay queries with literal-lower suppression and nested E restriction. Delay/relative target coordinates retain unwrapped byte arithmetic and independently report in-range status; no inferred wrapped execution or indirect VI link representation. Existing execution, static flow and encoding APIs unchanged. Fixtures cover 196608 aperture contexts, 524288 launch queries, 5242880 delay/target combinations, 256 placement contexts and directed malformed/conflict tests. R2.1 Linux passed (47815842920), Windows pending at inspection. New CI pending; no local/physical tests claimed.
