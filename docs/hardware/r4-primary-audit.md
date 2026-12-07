# R4 — Primary hardware interface audit

Separate primary documented fields from existing source-observed policies and physical timing. The accepted F3 bounded models remain intact.

| Batch | Scope | State |
| --- | --- | --- |
| R4.1 | INTC, timer registers and caller event boundaries | Accepted (47804964540) |
| R4.2 | DMAC global and channel registers, chain/tag restrictions | Linux passed; Windows passed (47807347011) |
| R4.3 | VIF register, command and transfer boundaries | Accepted (47809352693) |
| R4.4 | GIF/GS path, packet and transfer constraints | GIF register and packed batches implemented |
| R4.5 | IPU/SIF documented fields and explicit residuals | Pending |
| R4.6 | Inventory, native/CLI interchange, CI and private regression | Pending |

## R4.1 — INTC and timer fields

EE-HW v6.0 printed pp.28–31 and 34–39 (HTML transcription, source catalogue). No rendered diagram review claimed.

- INTC: 15 documented source bits; independent status W1C and mask toggle; an already latched event does not create a second latch. Caller supplies edges. Pending projection uses the documented fields only. Non-documented write bits are returned separately, not declared ignored by hardware.
- Timers: four 16-bit counters, 14 register instances (COUNT/MODE/COMP for each, HOLD only for timers 0/1), timer interrupt source 9–12. Mode field inventory, clock divisors, HBLANK selection exclusion, caller-supplied SBUS hold event and counter sample.
- Timer write: controls and flag observations separate. OVFF clearing prose is ambiguous; primary-only result withheld if its write bit is set; explicit same-flag candidate matches the existing peer write-mask observation.
- No reset-state, bus-width legality, prescaler phase, clock or gate event scheduling, interrupt delivery or physical timing claims.

Native tests enumerate all 32 source indices, all 32768 documented INTC write patterns for each of two registers, four timer register selections across valid and invalid indices, all 4096 mode patterns and 16384 mode/flag combinations. [Library CI 47804964540](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47804964540) passed Linux and Windows; [reference CI 47804964557](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47804964557) passed. Existing source-observed helpers unchanged.

## R4.2 — DMAC register fields

Initial DMAC register batch: EE-HW v6.0 HTML transcription pp.63–80 reviewed, not rendered diagrams. Nine global and 44 channel register instances, documented masks/access directions, D_CTRL selectors/release cycles, D_STAT documented status clear/mask toggle with stall/MFIFO/bus-error causes, D_PCR CPCOND0 and channel-enable predicate, MFIFO power-of-two size and alignment, CHCR mode/stack and normal/interleave nonzero-QWC observations. Primary projection separate from source-observed helpers; no DMA execution/arbitration/exception delivery. Tests cover 1,048,576 CPCOND0 pairs, 2048 control words, 176 channel predicate cases, 77 channel register queries, 640 start-field combinations, 28 ring sizes and directed status/invalid cases. R4.1 reference CI 47804964557 and library 47804964540 passed both platforms. [Library CI 47805890938](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47805890938): Linux: Passed; Windows: Passed at the 2026-12-07 review. Next source/destination chain restrictions, suspend/restart, and event boundary audit. No local or hardware execution claimed.

## R4.2 — Chain and transfer boundaries

EE-HW v6.0 HTML transcription pp.42–62,67,73–74 reviewed. Source and destination IDs, channel-specific REFS/CNTS/CALL/RET, priority selector 01, qword alignment and SPR fields are reported separately. The source channel set is corroborated by TADR presence (p.73); destination IDs follow p.61 and SIF0/fromSPR restrictions. CALL stack overflow/undefined IDs terminate before payload; empty-stack RET, terminal tags and enabled tag IRQ terminate afterward. MFIFO permits only CNT/REF/REFS/REFE/END on VIF1/GIF; external-reference tags at producer packet end are separately flagged (p.57), not treated as a generic MFIFO-empty event.

Interleave geometry is restricted to complete nonzero rows on SPR channels; memory span excludes a trailing skip. Stall checks use byte addresses and the documented eight-qword comparison, only for a caller-supplied targeted slice; SIF0→SIF1 excluded. Caller-supplied events project STR and D_STAT independently of scheduling. Stall/MFIFO empty preserve STR; resume preserves latched flags. The stop-sequence query checks the supplied interrupt-disabled, hold-write, two uncached reads and restore checkpoints; it does not establish actual bus quiescence or validate every register write. No tag fetch, memory transfer, physical scheduling or exception delivery.

Native tests add 30,720 tag cases, 65,280 interleave geometries, 1,600 stall combinations, 80 event combinations and directed suspension cases. Earlier register batch CI 47805890938 passed both platforms. Transfer batch CI 47807347011: Linux passed; Windows passed at inspection. No rendered diagrams or new physical observations claimed.

## R4.3 — Command framing and status fields

EE-HW v6.0 HTML transcription pp.87–89,93–94,103–123,129,140–146. Independent command observations cover 20 named selectors and 26 UNPACK selectors (13 formats with either mask flag). Distinguish unavailable unit, unestablished selector and explicit conflict (MSCALF on VIF0: summary p.87 versus p.116). MARK interrupt-stall result is withheld for the conflicting p.110 table/prose. Immediate-use masks do not assert that other bits must be zero. MPG address units are eight bytes, DIRECT/DIRECTHL counts are quadwords; alignment uses the caller's logical packet offset. MSCNT does not invent a continuation address. FLUSHE/FLUSH/FLUSHA and launch/transfer wait predicates are descriptive requirements only. UNPACK count projection uses ordinary nonzero CL/WL, explicit element widths including V4-5, NUM zero as 256; no zero-cycle convention, physical decompression or VU-memory wrap inferred. VIF0/VIF1 STAT fields, FQC capacities and writable FDR are separately reported. FBRST requests remain independent; only lone STC gets a flag-clear projection, without scheduling or implicit FIFO reset. MODE 3 is undefined in p.129; existing historical evidence is not erased.

Fixtures cover 8,192 selector/unit/alignment combinations, 64 FQC observations, 12,288 UNPACK payload combinations, 16 FBRST patterns and directed boundaries. Command/status library CI 47808135486: Linux and Windows passed; reference 47808135522 passed. No local or physical run claimed.

## R4.3 — Register access, mask selection and explicit launch observations

EE-HW pp.95–99,124–146 HTML transcription reviewed. 42 VIF register instances (19 VIF0, 23 VIF1); access direction, documented mask, write-field mask, stopped-state requirement and representative page. VIF1 NUM diagram width conflict is explicit; no inferred 16-bit readback. MARK EE write clears MRK only with supplied stopped context; caller-observed MARK detection sets MRK. Mask selection uses one-based cycle with fourth row saturation, ROW by lane, COL by cycle; no fabricated decompression of unspecified V2/V3 lanes. Error masks expose MII/ME0/ME1 plus manual configuration warnings, not error generation. Explicit launch boundary copies ITOPS, projects VU0 XITOP low eight bits, VIF1 TOP from supplied TOPS and switches DBF with a bounded next-buffer address. Post-toggle DBF interpretation supported by p.99 and p.143; out-of-range sum is withheld. No launch, FIFO advancement, IRQ delivery or hardware timing. OFFSET TOP/TOPS wording and VIF1 NUM width conflicts recorded separately.

Native fixtures enumerate 72 register queries, 252 access-context checks, 4096 mask selector cases (active and disabled), 16 ERR combinations, 65536 MARK values (two events each) and 1048576 BASE/OFFSET pairs (two launches each). Directed malformed inputs included. Final CI 47808797090 Linux passed; Windows Build failed on C4456 (test-local resume shadows prior command fixture). Reference 47808797267 passed. Test-only rename applied; corrected CI pending. R4.3 implementation complete within scoped evidence; next R4.4. No local execution or rendered page review claimed.

## R4.4 — GIF register and packet constraints

EE-HW v6.0 HTML transcription pp.148–153,159–171 reviewed. Ten control/status/debug registers, direction and explicit PSE pause requirements, documented masks including undefined TAG save bits. STAT FQC maximum 16; raw values outside fields preserved. M3R/M3P remain independent; a register mask requested mid-transmission is pending until an explicit transmission-end observation. Packet-boundary path priority and intermittent IMAGE eight-qword slice priority are separate; DIRECTHL does not preempt active PATH3 at a slice. XGKICK queue/stall candidates depend on supplied active path and queue state. No actual scheduler, clock or physical FIFO progression.

Tag framing distinguishes FLG=3 disabled designation from image-equivalent operation, NREG=0 expansion, odd REGLIST padding, zero-NLOOP suppression of PRIM, and descriptor classes including reserved B and REGLIST A+D as no-output. Existing source-observed gif_execution.hpp preserved. New native tests enumerate 11 register queries, 60 access contexts, 131072 status combinations, 32 mask sequences, 192 packet/slice request contexts, 10 XGKICK contexts, 2097152 tag patterns and 68 descriptor queries. Test-only R4.3 repair 6883d3d, corrected CI 47809352693 Linux passed; Windows in_progress. New GIF CI pending. No local, rendered-page or hardware validation claimed. Next packed data projections and GS primary interfaces.

### R4.4 — Packed data projection

EE-HW v6.0 [HTML transcription](https://studylib.net/doc/25813272/emotion-engine-user-s-manual), printed pp.153–155, inspected 2026-12-07. Native `specified_gif_packed` separately projects documented significant data bits, raw GS destination, Q state and optional drawing-kick selector. Explicit `specified_gif_tag_q` establishes the 0x3f800000 latch on an observed tag load. ST copies S/T bits and updates Q without host floating-point conversion. RGBAQ uses caller-supplied Q; absent Q leaves upper output bits unknown. ADC selects XYZF2/3 and XYZ2/3; FOG and XYZF extract their documented subfields. A+D returns the raw 8-bit address, without inferring register validity, and flags the documented parallel PATH1/PATH3 warning when the caller supplies that context. Reserved descriptor B differs from NOP. No physical GS side effects, primitive rasterization, packet scheduling or per-path Q storage policy inferred.

Native fixtures add 2048 single-bit routing cases across all descriptors, 256 Q/RGBA sequences, 2048 A+D address/context cases and directed malformed cases. Corrected VIF CI 47809352693 passed both platforms. Initial GIF CI 47809681367 Linux passed, Windows passed; reference 47809681518 passed. Packed batch CI pending. No rendered page or local/physical validation claimed.

### R4.4 — GS transfer and event request fields

GS-HW v6.0 HTML transcription pp.73–78,94–95,101,111–112,122,132–134,144–146,154,156. Primary transfer format inventory independently covers thirteen PSMs; report documented active-side format, matching local-copy pixel depth, start-X and width multiples, logical payload bits and download DMA/IO size multiples (128/16 bytes). Four-bit download excluded; logical payload size alone does not authorize a transfer. Coordinates wrap at 2048; no physical VRAM layout rederived. Five A+D transfer register masks with printed pages; HWREG activation is caller context. TRXDIR requests restart/deactivation, BUSDIR switch requires FIFO empty; general-purpose port unavailable during reverse transfer. CSR acknowledgement/flush/reset requests, IMR pending projection and masked event ID update separate from actual event state. Preserve p.77 versus p.145 FINISH clearing ambiguity. Existing F3 models unchanged; no rendering, physical transfer, FIFO progression or second-SIGNAL scheduling. Tests enumerate 64 PSMs, 86528 transfer combinations, 8388608 coordinate projections, 6 register queries, 16 control contexts, 12 BUSDIR contexts, 1024 IRQ mask pairs, 32 ID-bit cases and 1024 CSR words. Packed GIF CI 47810546683 Linux passed, Windows passed at inspection; GS CI pending. Next GS privileged register/event boundary review.
