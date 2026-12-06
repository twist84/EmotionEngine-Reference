# Timing and dependency evidence

[EE candidate profile](../../data/isa/r5900-timing-candidates.json) consolidates ten instruction categories from the existing manual-cache-hit audit, which cites EE Core User's Manual v6.0 Table 2-12. Latency and initiation interval are different. Pairing constraints from Tables 1-2 and 1-3, pipeline hazards, memory, caches and exception boundaries are not captured by these constants. No calibrated total cycles or new console measurements are claimed.

[VU dependency observations](../../data/isa/vu-dependency-observations.json) describe the current implementation's lane-based readiness, VI load readiness, scalar Q latency, VI backup and exact-word decode identity. These are implementation observations; no universal timing guarantee follows. In particular a decoded operand list is not a complete dependency model: ACC, Q/P, flags, masked lane preservation, upper/lower collisions, memory ordering and publication must be tracked separately.

See [EE timing audit](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M1_A_R5900_REFERENCE_AUDIT.md), [hardware timing procedure](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/R5900_HARDWARE_TIMING.md) and [VU dependency implementation](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vu1_dependency.h). Retain hardware-observed results and software model comparisons as distinct evidence classes.


## Scoped native lane and unit observations

`vu_observations.hpp` independently projects selected named VF lane
patterns from the pinned [VU1 dependency model, lines 20–105,
113–188, 253–336](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vu1_dependency.h).
It covers selected upper arithmetic, ADD broadcasts, CLIP, OPMULA/
OPMSUB and NOP, lower move/rotate, vector load/store, MFP, selected
integer loads and scalar DIV/SQRT/RSQRT component masks.
VF0 is omitted from scoreboard reads/writes, VI0 from the selected
load reservation. MR32 rotates the selected source lanes. Pair
observations preserve each half and literal suppression, and report
intersection of observed VF write lanes without resolving collisions.
The coverage flag refers only to this subset's lane projection, not
complete dependency coverage. ACC, flags, memory, Q/P, general VI
reads/writes, stalls, upper/lower ordering and runtime issue semantics
are outside the projection. The two four-cycle readiness values are
pinned VU1 model delays, not physical latency or a scheduler.

The same header records 18 named lower-instruction dispatch wrapper
observations per unit from PCSX2
[VU0 lines 3013–3030](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/VUops.cpp#L3013-L3030)
and [VU1 lines 3377–3394](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/VUops.cpp#L3377-L3394).
VU0 XGKICK and XTOP wrappers are empty; VU1 calls helpers.
Both units' wrappers call MFP, WAITP, EFU and XITOP helpers.
This does not establish hardware availability, dispatch-table reachability
or complete helper behavior (the shared WAITP body at 1632–1634 is
empty, and scheduling is separate). Do not derive legality from wrapper
presence. Native tests check both unit observations, lane masking,
all sixteen MR32 masks, literal suppression, zero-register handling
and shared write-lane evidence.
