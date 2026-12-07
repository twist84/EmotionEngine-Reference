# Phase I5 — Scoped independent execution acceptance

Accepted 2026-12-07 within the delivered mathematical and local execution scope. Final implementation [721c875](https://github.com/twist84/EmotionEngine-Reference/commit/721c875a8640a336e0515b18181d55f4661ac167), [Linux CI 47917909391](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47917909391), job 146972758277, passed 128/128 CTest and both installed/relocated and embedded consumers. Windows deferred by owner direction.

| Batch | Independent execution cases | Integrated Linux CI |
| --- | ---: | --- |
| I5.1 basic COP1 | 43,520 | 47913419022, 124/124 |
| I5.2 staged COP1 and RSQRT | 56,576 | 47915132699, 125/125 |
| I5.3 VU conversion/arithmetic | 46,080 | 47916151916, 126/126 |
| I5.4 VU staged/outer/FDIV | 29,568 | 47917017193, 127/127 |
| I5.5 scalar/MMI local candidate | 73,728 | 47917909391, 128/128 |
| Total | 249,472 | All integrated gates passed |

No result mismatches against the defined independent mathematical candidates. This combines COP1 retirements, VU micro-pairs and integer retirements; lane/flag comparisons within a case are not additional executions. I5.5 exact artifact 16104401784 independently reverified during I5.6 (outer SHA-256 024b66aa95af9ab9062676c52cb131383f2aedd3e7c936bc564af1196a53e2cc and embedded Git revision); GCC 14.2/Ninja Release probe rebuilt and CTest oracle passed again (1.47 s). See [detailed numerical audit](../analysis/phase-i-residual-research.md) for each batch's original archive and validation.

I5.2 staged versus ideal mathematical comparison produced 4,937 differences of 21,682. They distinguish contracts, not observed silicon inaccuracies. I5.5 introduces an optional local GPR-only 32-instruction candidate; no general EE CPU engine, trapping operations, HI/LO, memory or timing. Existing FP/VU models unchanged. No new physical hardware or actual external emulator execution; peer source observations and previously run compiler/decoder tools are different evidence. [Peer feasibility](../analysis/phase-i-peer-execution.md) transfers actual external executions and matched captures to I6; physical precision, EFU, exception and cycle uncertainties remain open. No private retail replay or production repository change. Package and version-1 interface/interchange contracts unchanged.
