# VU microprogram and debug controls (F2.16)

Primary basis: EE-VU v6.0 April 2002, printed pp.33,53–55,61,63–64,203–204,217–218,362–364, reviewed in the [primary audit](primary-manual-audit.md). These are bounded architectural projections and directed synthetic fixtures, not silicon timing measurements. The independent historical old-I replay is the same TriAce corpus counted in F2.14.

| Control or context | Supported reference | Explicit residual |
|---|---|---|
| I | Lower literal, previous I sampled by upper, new I committed only on successful pair | Asynchronous macro I writes |
| E | Exactly one delay pair; documented forbidden lower categories; no nested E/branch | Simultaneous E/debug, wrapped E start and external termination/FLUSH ordering |
| M | Explicit opt-in primary VU0 release history retained until normal E termination | VU1 M field outcome; source-model polarity, actual EE arbitration and M/debug overlap |
| D/T | Explicit unit-specific FBRST enable; disabled request no stop; one enabled request produces stop after ordinary pair or branch delay | Simultaneous enabled D/T, D/T in existing delay, E/M overlap, debug with PATH1, exact physical interrupt/stop timing |
| Debug event | Unit, byte resume PC, VPU-STAT stop-cause mask, visible only after successful stop; pending arithmetic can retire | Global INTC delivery, debug restart/MSCNT, force-break/reset and precise architectural TPC readback at asynchronous boundaries |
| Branch placement | One delay pair; nested transfer/E rejected; VI producer gap, explicit bounded target/link | Wrapped execution targets and branch at final pairs; static flow wrapped candidates remain distinct |
| Termination retirement | Explicit elapsed FDIV/EFU, VF/VI/flags and modeled stores remain available to retire after stopped cursor | Global drain/completion handshake and actual cycle timing |
| PATH1 | Explicit request/grant/completion ownership; E/debug overlap rejected when a transfer remains live | E/FLUSH and GIF transfer arbitration, deferred to F3 device boundary |

The control state is validated before issue and elapsed memory advancement: byte alignment/range, mutually exclusive pending branch and E, stopped cursor without delay, debug cause/unit/resume consistency and VU0-only live M history. Failure preserves outstanding state and memory.

## Minimal hardware-probe disposition

These are proposed measurements, not observations. Record console revision, unit, microinstruction words, initial register/flag state, elapsed observation boundary, exact TPC representation and VPU-STAT/IRQ outcomes.

- D and T separately with DE/TE clear/set, ordinary pair and taken/not-taken branch; record whether delay executes and resume address. Repeat with both enabled, in an existing delay, and with E. Do not choose a priority in advance.
- VU0 M=1 followed by unmarked pairs: probe interlocked CTC2/QMTC2 and CFC2/QMFC2 at each boundary and E completion; distinguish release permission from writeback arbitration. Repeat M=0 and VU1 M use.
- E/branch at each of the final two micro-memory pair addresses on both units: record successor/target/link, delay execution and TPC; ordinary sequential wrap in the reference does not settle all physical boundary cases.
- E or debug stop with pending FDIV/EFU/FMAC/store: observe raw register and memory words before and after publication; separate issue stop from external completion.
- E and XGKICK in the same or adjacent pairs and E with live PATH1: observe VIF FLUSH, transfer completion and stop status; no standalone scheduling prediction.
- Restart after debug stop with pending arithmetic and varying elapsed time; capture TPC, flags, Q/P and cause acknowledgments. Force-break/reset and actual interrupt delivery are external operations.

No full microprogram scheduler or production dependency is required for scoped acceptance. Unsupported combinations remain explicit and are not hardware illegality claims.

Scoped F2.16 acceptance: c6c7217, [combined CI 47689549455](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47689549455) passed Linux and Windows (63/63 CTest, installed and embedded consumers). The residual hardware probes above remain open evidence tasks, not failed synthetic tests.
