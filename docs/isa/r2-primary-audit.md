# R2 — Residual primary VU/COP2 audit

Original F2 acceptance and 288 fixed patterns remain intact. This audit adds independently verifiable contextual projections without extending the bounded execution model or selecting physical timing and numerical policies.

| Batch | Scope | State |
| --- | --- | --- |
| R2.1 | CCR metadata, status and lifecycle | Implemented; CI pending |
| R2.2 | Placement, unit and launch/transfer context | Pending |
| R2.3 | Nominal dependency/flag evidence and residual dispositions | Pending |
| R2.4 | Integrated native/CLI and acceptance | Pending |

## R2.1 — CCR metadata and lifecycle

Sony EE-VU v6.0 April 2002, printed pp.20–22,200–204,250 directly rendered and inspected 2026-12-07. Added `primary_vu_control.hpp` as a separate primary query. The 32 CCR indices comprise 16 VI, 11 named special CCRs and five reserved indices. Existing access-context and read-mask queries remain unchanged; new metadata gives write fields, named identities, representative pages and only established initial values. VI0 is constant zero. R exposes 23 bits; the FBRST write fields include transient requests in addition to the readable enable bits; CMSAR1 has no documented read access. The VPU-STAT diagram identifies 13 independent status fields; do not infer a unique Ready/Run/Stop state from arbitrary raw combinations.

The state transition query separates Ready, Run and debug Stop for explicit observed reset, break, enabled D/T stop, completed E/macro, and launch/issue events. VU0 EE calls and macro issue stall when running; macro issue in debug Stop is indeterminate. VIF launch is unavailable in Run and Stop, whereas CMSAR1 write during VU1 Run is ignored. Unit restrictions follow pp.20,200–204,250. No transfer-interlock, launch-address validation, stop priority, physical TPC, register reset contents, pipeline drain, IRQ delivery or actual micro execution inferred. A caller supplies an observed stop/completion, not a raw instruction bit. Concurrent launch conflicts and register timing are deferred to R2.2. Synthetic tests cover 33 CCR queries, 65,536 status words, 60 unit/event/state contexts and three malformed contexts. New CI pending, no local or physical tests claimed.
