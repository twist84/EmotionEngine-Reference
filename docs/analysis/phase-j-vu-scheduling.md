# J3.1 — VU scheduling source screen

2026-12-08. Source-inspected, not a new hardware observation or compiler comparison. Existing [primary dependency projection](../../include/ee_reference/primary_vu_dependencies.hpp) separates micro/macro RAW rules, same-pair behavior, whole-register write priority, flag effects and nominal T-to-writeback versus ordinary operand availability. Preserve those distinctions and existing uncertainties.

| Pinned source / exact blob | Lines | Observation |
| --- | --- | --- |
| [Oxide VCL scheduling notes](https://github.com/glampert/oxide-vcl/blob/94361b28b29f8439fdeafb25d39496d482fe4cbc/docs/SCHEDULING.md), fee2f1045ca8ec811229df1a964c83990a416aa5 | 3–15, 19–51, 79–90 | Author describes historical VCL 1.4beta7 reconstruction, not independently reproduced here. Distinguishes component-level value flow, absolute issue row, modulo row and stall-adjusted processor time; tracks throughput separately. |
| [Oxide VCL timing.rs](https://github.com/glampert/oxide-vcl/blob/94361b28b29f8439fdeafb25d39496d482fe4cbc/crates/vcl/src/scheduler/timing.rs), 5c989d85b34b0608fa18c8ab1dfe1db4909bfe99 | 1–10, 15–59, 63–114 | Timing operation records component masks, producer identities, interlock status, latency, functional unit pressure and throughput. Optional synchronization includes Q/P waits or vector interlock; protects branch/end/timing rows. Its P early-release convention is a model choice requiring separate evidence. |
| [OpenVCL VuSchedulingRules.cpp](https://github.com/ps2dev/openvcl/blob/f7ec7a9e8739317e13bf49c1048b79956c542416/src/VuSchedulingRules.cpp), 90fc5c2d6a9818d0b419c4ef9f7c42b872855f8c | 36–85, 105–121 | Pairing considers implicit I/Q/P/R/ACC dependencies. Plain memory distinction uses base-register key or offset difference: distinct register names alone do not establish nonaliasing without value/address proof. |
| [OpenVCL VuSchedulerAnalysis.cpp](https://github.com/ps2dev/openvcl/blob/f7ec7a9e8739317e13bf49c1048b79956c542416/src/VuSchedulerAnalysis.cpp), 4db62b19fe0b7eb995e5995412b8363575775ef4 | 57–113, 115–125 | Preserves selected final implicit flag writers and dependencies to readers; memory ordering delegated to movement rules; recognizes XGKICK and branch boundaries. Do not infer actual flag retirement order from compiler scheduling constraints. |

## Independent next executable slice

1. Review the pinned instruction-resource, latency, pairing and modulo reservation implementations, along with existing VU compiler fixtures and primary projections. Record exact scope, lineage and unknowns.
2. Define a bounded checker of a supplied schedule rather than an optimizer initially. Preserve operation IDs, source and output order, lane masks, read producer IDs (including external/unknown), issue slot, issue row, actual cycle and result availability; distinguish model parameters from architectural facts.
3. Positive/negative cases: disjoint versus overlapping VF lanes; upper/lower same-pair prior-value observation; conflicting writes; VI calculation bypass versus VI load; noninterlocked Q/P consumer before and after synchronization; throughput independent of latency; aliasing through distinct base registers; branch/end timing fences.
4. Extend to explicit loop-carried dependencies and modulo resource reservations only after the straight-line verifier passes independently calculated controls. Include distance-zero and distance-one edges, collisions across wrap, and trip counts shorter than the pipeline fill. Keep register-allocation and memory alias assumptions explicit.
5. Run accessible compiler outputs on original synthetic inputs; separately validate emitted schedules and preserve raw output and tool identities. Never use proprietary compiler executables, infer hardware timing from schedule length, or treat an optimization failure as architectural illegality.

No native implementation changes or fresh J3 executable findings in this checkpoint.
