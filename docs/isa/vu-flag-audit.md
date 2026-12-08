# VU flag timing audit (F2.15)

Scope: nominal reference retirement and explicit evidence limits, not a physical timing oracle. Primary source: Sony VU User's Manual v6.0 April 2002, rendered pp.39–43,45,150,157 reviewed at 02dcb68; historical CLIP source and expected identities are enforced by the existing checker. Combined F2.15 CI 47688470995 at 304fc65 passed both platforms (63/63 CTest and both package consumers). No new hardware runs.

| Case | Reference disposition | Evidence |
|---|---|---|
| FMAC final MAC/current STATUS and product sticky contributions | Four-cycle publication; sticky merged into live STATUS | Primary flag tables, synthetic lane and MADD fixtures |
| FMAC plus same-pair FSSET | Reject both APIs transactionally | General lower flag-set priority vs specific sticky-only FSSET rule; current STATUS unresolved |
| FMAC adjacent to FSSET | Chronological retirement; clear sticky before/after distinct FMAC effects | Primary flag fields and nominal latency; synthetic directed fixtures |
| FDIV coincident with later FSSET | Query coincidence; provisional Q-before-FSSET | Distinct resource retirement, not same-pair upper/lower conflict |
| CLIP plus FCSET | Same-pair replacement; adjacent cases retain chronological history | Primary flag-set rule and synthetic fixtures |
| Flag reads | No separate flag RAW wait; other stalls shift common T | Historical CLIP/FCGET 28/28 exact on both platforms (47687745148); synthetic FSAND RAW/WAITQ checks |

The 28 historical words were already included in the independent historical corpus. Do not add them again. FDIV historical 1284 lane words do not independently verify STATUS conflicts.

## Minimal residual hardware probes

Use real raw pairs, record console revision/unit and exact initial MAC/STATUS/CLIP, raw VF/Q/VI values, lower flag-read words and timing/order. Test VU0 and VU1 separately. No expected hardware verdict is supplied.

| Residual | Minimal experiment |
|---|---|
| Same-pair FMAC/FSSET | SUB.x of equal nonzero operands with FSSET zero, then FSAND/FMAND after four cycles; repeat sign and nonzero result with nonzero initial current/sticky bits. Compare current, sticky and MAC separately. |
| FDIV/FSSET independent S coincidence | DIV 1/0 at T=0; FSSET zero at T=2,3,4; inspect STATUS after each relevant S stage. Nominal adjacent cases give sticky D set/cleared chronologically; same S candidate yields 0x020 vs 0x820 if precedence reversed. Repeat invalid and nonexception FDIV. |
| CLIP/FCSET | Known history and single six-bit judgment, same pair and both adjacent orders; read FCGET and use FCEQ for full history. |
| Product versus final | MADD.x 2 * -1 + 4; separate cancellation/overflow cases; record current/sticky and lane MAC, not just VF output. |
| Flag visibility through stalls | FSAND/FMAND/FCGET immediately before and at nominal S, with and without independent VF operand stalls; repeat through WAITQ, record first read and subsequent reads. |

Unresolved same-pair writes must not be made executable solely to satisfy coverage. Hardware-probe absence does not authorize changing an expected result or silently choosing a competing model.


## Phase N1.2 follow-up — 2026-12-08

Direct rendered primary recheck (EE-VU v6.0 printed pp.40,45,75,150) supports nominal S-stage four-cycle FCSET and CLIP publication and same-pair lower flag-set precedence. Pinned old/new web-recomp isolated history comparison (110 samples, 21 old/new differences, native/old 25, native/new 36) is actual implementation evidence, not a physical timing verdict. Retain native nominal model and historical 28/28. [Phase N audit](../analysis/phase-n-upstream-refresh.md#n12--scoped-acceptance-and-primary-reconciliation) records verified remote/local report parity and adapter limits.
