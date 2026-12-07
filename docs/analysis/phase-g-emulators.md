# G2.1 — COP1 cross-emulator exceptional arithmetic

Source inspection at the G1 pins, 2026-12-07. No peer binary execution or new hardware recording. This is a scoped comparison of exceptional operand handling, not an exhaustive emulator audit.

## Inspected source provenance

| Peer | Exact source and blob | Scope |
| --- | --- | --- |
| Play! | [COP_FPU.cpp lines 304–389](https://github.com/jpd002/Play-/blob/1f27232772e484bfb79364b751b84f41f4c87481/Source/COP_FPU.cpp#L304-L389), blob `438943a2b7a7e74fbc272da3aa8f41ff050f85e4`; [FpUtils.cpp](https://github.com/jpd002/Play-/blob/1f27232772e484bfb79364b751b84f41f4c87481/Source/FpUtils.cpp), blob `5e4ab4850d134f7b77308db903e11350682368c2` | Generated DIV/SQRT/RSQRT, zero classification and signed saturation |
| DobieStation | [cop1.cpp lines 13–81](https://github.com/PSI-Rockin/DobieStation/blob/68dd073e751960fd01c839ac34ce6e056d70024a/src/core/ee/cop1.cpp#L13-L81), [258–307](https://github.com/PSI-Rockin/DobieStation/blob/68dd073e751960fd01c839ac34ce6e056d70024a/src/core/ee/cop1.cpp#L258-L307), [335–361](https://github.com/PSI-Rockin/DobieStation/blob/68dd073e751960fd01c839ac34ce6e056d70024a/src/core/ee/cop1.cpp#L335-L361), blob `fd9f515c9db16d8c0fcc7ff8dfe53656f4db0bce` | Interpreter operand conversion, exceptional results and flags |
| Iris | [ee_uncached.c lines 822–849](https://github.com/allkern/iris/blob/90dae6afaa055444bdf89fa04f14cffafc271f9f/src/ee/ee_uncached.c#L822-L849), [2477–2500](https://github.com/allkern/iris/blob/90dae6afaa055444bdf89fa04f14cffafc271f9f/src/ee/ee_uncached.c#L2477-L2500), [2560–2575](https://github.com/allkern/iris/blob/90dae6afaa055444bdf89fa04f14cffafc271f9f/src/ee/ee_uncached.c#L2560-L2575), blob `536635018a499c772cb243b6ba752db835133dff` | Uncached interpreter paths only |
| PCSX2 Reliquary | [FPU.cpp lines 12–16, 117–144, 356–370, 522–576](https://github.com/DiscoStarslayer/pcsx2-reliquary/blob/030ea8c733525306ba1cc7f836f933fc018b738a/pcsx2/FPU.cpp#L522-L576), blob `77d5c7ca944309b30bd1aabfaddd141a2d20d469`; [PS2Float.cpp lines 344–399](https://github.com/DiscoStarslayer/pcsx2-reliquary/blob/030ea8c733525306ba1cc7f836f933fc018b738a/pcsx2/PS2Float.cpp#L344-L399), blob `c7c0346808787a0e526518b95ff5ad525999780f`; [PS2Float.h](https://github.com/DiscoStarslayer/pcsx2-reliquary/blob/030ea8c733525306ba1cc7f836f933fc018b738a/pcsx2/PS2Float.h#L9-L14), blob `b73ae60a28b097fab521fe690e21b55a05ed0cc0` | Separate host and optional software paths |

Reliquary explicitly identifies itself as a PCSX2 fork ([README](https://github.com/DiscoStarslayer/pcsx2-reliquary/blob/030ea8c733525306ba1cc7f836f933fc018b738a/README.md#L1-L25), blob `ebd13545167d373a20ee4c1a59d66c9ba4ec614d`). DobieStation explicitly attributes its accurate ADD/SUB routine to the PCSX2 recompiler (cop1.cpp line 80). Do not count either inherited path as independent corroboration. Separate project identity does not establish independent origin of every arithmetic rule in Play! or Iris either. No attribution of independently measured console behavior to any of these source paths.

## Exceptional cases

All four inspected implementations distinguish exponent-zero divisors in the reviewed paths. Play! and DobieStation use host finite maximum magnitude (0x7f7fffff) for DIV zero saturation; Iris and Reliquary host paths likewise. The reference retains EE raw maximum (0x7fffffff), as established by the existing primary DIV projection. DobieStation's operand conversion also collapses exponent-255 inputs to host maximum, unlike the existing reference format. Reliquary's separate PS2Float type uses EE raw maximum. Do not treat host IEEE saturation as an architectural rule.

RSQRT zero-divisor signed saturation differs even among the host approximations:

| Model/path | Saturation magnitude | Sign source | Zero-case flag observation |
| --- | --- | --- | --- |
| Play! generated branch | 0x7f7fffff | FS xor FT | No explicit FCR31 update in reviewed branch/helper |
| DobieStation interpreter | 0x7f7fffff | FS | D and SD set, no explicit clearing of prior I in zero branch |
| Iris uncached interpreter | 0x7f7fffff | FT | Clears current I/D then sets D/SD |
| Reliquary host interpreter | 0x7f7fffff | FT | Clears current I/D then sets D/SD |
| Reliquary software interpreter | 0x7fffffff | FS | Exponent-zero FS selects I/SI rather than D/SD; wrapper also sets I/SI if FT sign set |
| Reference mathematical candidate | 0x7fffffff | FS | D/SD per existing EE-ISA p.375 interpretation; conflicting primary evidence retained |

The Reliquary VU-specific VuRsqrt path is a different interface (PS2Float.cpp lines 349–364); do not use that branch to infer COP1 behavior. Its software nonzero RSQRT fallback also uses Sqrt then Div (397–398), not evidence that the physical combined operation has that rounding.

### Directed candidate observations (not executed)

For initial FCR31 with I/D and SI/SD clear, three finite/zero operand pairs distinguish the sign and flag choices. Values below are inferred directly from the zero-divisor branches, not outputs from a run.

| FS | FT | Play! | DobieStation | Iris / Reliquary host | Reliquary software | Reference |
| --- | --- | --- | --- | --- | --- | --- |
| 3f800000 | 80000000 | ff7fffff | 7f7fffff | ff7fffff | 7fffffff | 7fffffff |
| bf800000 | 80000000 | 7f7fffff | ff7fffff | ff7fffff | ffffffff | ffffffff |
| 00000000 | 00000000 | 7f7fffff | 7f7fffff | 7f7fffff | 7fffffff | 7fffffff |

The third row distinguishes software invalid from the reference divide-by-zero choice, despite equal raw result. In the first two rows the software wrapper additionally sets invalid for negative FT. Repeat future probes with nonzero exponent-zero fractions and preloaded independent current/sticky flags; compare complete raw FCR31, not merely destination. SQRT negative zero: DobieStation, Iris and Reliquary host explicitly preserve sign in the reviewed paths; the reference follows the pinned historical +0 recording, already tracked in EE-028. Play! takes an absolute-value step, but no claim about every backend's handling of negative zero or denormals follows from that step alone.

## Disposition

Existing [COP1 audit](../isa/primary-manual-audit.md) and [discrepancies](../discrepancies.md) EE-028/029 already distinguish the primary manuals, historical recording and mathematical candidates. Existing [fpu_candidate.hpp lines 180–210](https://github.com/twist84/EmotionEngine-Reference/blob/557aab8ddea11cf851454dea6b7957cdab4e7200/include/ee_reference/fpu_candidate.hpp#L180-L210), blob `5fc0779498f6fc91c760f28e45cb2a46c5d47144`, covers the selected reference projection. No numerical or API change justified solely by the peer differences; do not create peer-specific arithmetic implementations merely to encode these observations. Actual raw result and FCR31 evidence is needed to reconcile remaining primary conflicts. Broader G2 device and execution-path comparisons remain open. No source code imported, no test or hardware pass claimed.

## G2.2 — GIF admission, tag output and SIGNAL boundaries

Pinned source-only comparisons; no emulator execution or physical timing measurement.

- Play!, [Source/ee/GIF.cpp](https://github.com/jpd002/Play-/blob/1f27232772e484bfb79364b751b84f41f4c87481/Source/ee/GIF.cpp), blob `f6e90ac92849df360cf65b0d4db79fbd53bf9636`: 197–214 second SIGNAL stops before accepting the current qword when a signal is already encountered/pending; 313–348 single active path and EOP boundary, PRE applied whenever format is not REGLIST (including zero-loop and IMAGE); 358–364 flush buffered register writes before image data. 426–445 masks new idle PATH3 admission and stops processing on pending SIGNAL; 610–622 unmask invokes bounded synchronous DMA resume. The 0x100 active-tick value at 433–438 is explicitly a compatibility choice, not measured physical timing.
- DobieStation, [src/core/gif.cpp](https://github.com/PSI-Rockin/DobieStation/blob/68dd073e751960fd01c839ac34ce6e056d70024a/src/core/gif.cpp), blob `dcb19a463624819e0dcf24edbe5b84b276520f3f`: 216–259 initializes Q and NREG, suppresses PRE for zero NLOOP and non-PACKED formats; 330–387 separate mode/VIF masks gate idle path and IMAGE interruption; 467–483 accepts up to 16 queued qwords even when masked, then removes DMA request. FIFO acceptance is not GS publication.
- Iris, [src/ee/gif.c](https://github.com/allkern/iris/blob/90dae6afaa055444bdf89fa04f14cffafc271f9f/src/ee/gif.c), blob `09ca0ad60858deb418193130e4081262ec8cc076`: 199–242 computes tag lengths and resets Q, direct PRE write commented out. PRIM extraction uses ten bits rather than documented eleven. 341–370 forwards buffered path data through a callback after the tag payload count reaches zero; zero-loop tag returns without that callback in this path. FQC is set to all five bits on writes, not evidence of a physical count of 31 qwords. Do not conclude backend PRE/zero-loop loss or timing without inspecting backend and executing fixtures.
- Reliquary (PCSX2-derived), [pcsx2/Gif_Unit.h](https://github.com/DiscoStarslayer/pcsx2-reliquary/blob/030ea8c733525306ba1cc7f836f933fc018b738a/pcsx2/Gif_Unit.h), blob `8c4ab77d4476c1f71d38d618a0b789677b199537`: 373–415 retains decoded tag across partial payload, increments offset after A+D handler even for second SIGNAL; 417–444 publishes EOP packet and rewinds unconsumed DMA suffix when PATH3 masked. 745–824 EOP/IMAGE-slice arbitration and ordered path preference; 882–890 masks idle/waiting PATH3 rather than active transmission; PSE, DIR, queued SIGNAL stop GIF. [Gif_Unit.cpp](https://github.com/DiscoStarslayer/pcsx2-reliquary/blob/030ea8c733525306ba1cc7f836f933fc018b738a/pcsx2/Gif_Unit.cpp), blob `eefdd51f601905f113c6156b8093e90d3b3702a6`, 49–68 captures queued second SIGNAL before stalling; 95–101 separate MTVU publication. Contrast Play!'s unconsumed second SIGNAL qword with Reliquary's consumed/queued representation. Neither proves bus-visible accepted DMA count or second SIGNAL publication timing.

Reference already has explicit primary boundary priority, independently sourced mask projections, GS SIGNAL request/ack projections and conservative caller-ordered batch admission. Preserve these distinctions. In particular, a masked PATH3 FIFO admission, parser consumption, GS publication and DMA completion are different observations.

The R4 zero-loop PRE discrepancy was previously retained in the legacy source-observed planner. DobieStation corroborates the primary EE-HW p.151 rule, Play! differs. Add optional `gif_primary_pre.hpp` / `plan_gif_batch_primary_pre`, reusing the legacy ordered parser and filtering only primitive events excluded by `specified_gif_tag`. Preserve the existing default, signature, cursor, packet_end, acceptance and error semantics; no scheduler, physical arbitration or full-primary legality claim. Test 384 combinations of paths, formats, loop count, NREG, PRE, EOP and boundary modes; split multi-tag sequence, rejection, budgets and stale acceptance. New standalone header/test only; no shared ELF/discovery changes. Linux CI pending, Windows deferred.

G2.2 exact tracked-source archive 16071718719 inner SHA 0d0125c8d27e9c48e5d31c94bb855966bfb23284 verified. GCC 14.2/Ninja Release strict targets ee_gif_primary_pre_tests and ee_device_stream_tests built and CTest 2/2 passed (0.01 s). Structural CI 47847786596 passed; Linux library CI 47847786701 in progress at inspection. Windows deferred. No actual peer run or private regression.

Final Linux library CI 47847786701 passed; scoped G2.2 accepted. Windows deferred.
