# Direct primary manual audit

Version 6.0, April 2002; source IDs in [catalogue](../sources.md).
Inspected rendered pages on 2026-12-06. Only selected findings are
promoted to specified evidence; not a complete manual review or a new
hardware test.

## EE instruction reference

| Page | Finding | Consequence |
| --- | --- | --- |
| [211](https://docs.alexrp.com/mips/ee_insns.pdf#page=211) | PHMSBH selector agrees with reference | EE-017 mnemonic confirmed |
| [293](https://docs.alexrp.com/mips/ee_insns.pdf#page=293) | BC0TL selector and annul on false | EE-018 naming confirmed |
| [338](https://docs.alexrp.com/mips/ee_insns.pdf#page=338) | Separate PageMask and EntryLo1 sources | EE-019 helper correction supported |
| [353](https://docs.alexrp.com/mips/ee_insns.pdf#page=353) | CFC1 defined for indices 0 and 31 | Distinguish peer aliasing |
| [354](https://docs.alexrp.com/mips/ee_insns.pdf#page=354) | CTC1 defined for index 31 | Index 0 decoder support is not specification legality |

TLBR also has placement and synchronization restrictions; the helper
correction alone does not implement a TLB.

## EE core registers

- [p.68](https://docs.alexrp.com/mips/ee.pdf#page=68): Wired valid
  range 0–47 resets Random to 47; larger values undefined.
- [p.72](https://docs.alexrp.com/mips/ee.pdf#page=72): Compare write
  acknowledges timer interrupt.
- [pp.79–80](https://docs.alexrp.com/mips/ee.pdf#page=79): COP0 23 is
  BadPAddr; 24 multiplexes breakpoint registers via dedicated operations.
  EE-022 register nomenclature clarified, not a generic storage-layout
  compatibility claim.

## VU

- [p.20](https://docs.alexrp.com/mips/ee_vu.pdf#page=20): EFU and P
  belong to VU1; macro execution belongs to VU0.
- [pp.181,194](https://docs.alexrp.com/mips/ee_vu.pdf#page=181):
  MFP reads P without automatic dependency interlock; WAITP synchronizes.
  MFP's entire lower write loses to simultaneous upper write of the
  same VF register even on disjoint lanes.
- [pp.196–198](https://docs.alexrp.com/mips/ee_vu.pdf#page=196):
  XGKICK/XTOP VU1-only; XITOP both units with 8/10-bit readback.
  All three have E-delay placement restrictions.

See `primary_constraints.hpp` for limited independent queries. They
do not replace selector decode, observed implementation policy,
full context legality or physical measurements. Further audit:
remaining encoding diagrams, complete register semantics, VU latency/issue and hardware
test indexing. The three manuals do not constitute the entire EE/GS
device documentation set.


## Selected fixed fields and signed immediates

The independent specified encoding query now covers twelve selected
patterns. EE-ISA pp.51, 53, 78, 211, 293, 338, 342, 353, 354, 376
and EE-VU pp.159, 258 were visually checked. DIV and DIVU specify
the same zero field in bits 15–6; ABS.S and SQRT.S use distinct
source fields. This is a diagram match, not a trap prediction.
Tests independently mutate all 32 bits of each pattern. EE-VU
pp.159 and 258 confirm signed Imm5 at bits 10–6 for IADDI and
VIADDI. Both existing operand descriptions are exercised over all
32 values. EE-003's sign-extension discrepancy is now specified;
live IDA verification is still outstanding.

## COP0 TLB field and configuration audit

EE-CORE v6.0 (April 2002), printed pp.65–67, 71, 120, 124–125 and 140, inspected 2026-12-06. Compared the existing `coprocessor-registers.json` EntryLo0/1, PageMask and EntryHi layouts against pp.65, 67 and 71: all listed field positions and widths agree, including S only in EntryLo0. No schema change required.

The independent queries in `primary_constraints.hpp` cover ordinary page sizes (seven valid MASK fields), ordinary cache selector values, the combined global bit, and local scratchpad configuration constraints. The scratchpad requires a 16 KiB-aligned base, zero MASK and identical V/D fields across both halves. Its PFN and cache inputs are immaterial; scratchpad PageMask readback is unspecified (p.67), so do not require a zero readback. Multiple matching entries are undefined (p.120). The scratchpad's paired region restriction (p.125) is not checked by the local query. Invalid/clean/dirty access and exception delivery are not simulated. Tests cover every 12-bit MASK and all low-three-bit EntryLo pairs, plus alignment and mask boundaries. These are synthetic specification tests, not console measurements.

## VU micro-mode dependency and write priority

EE-VU v6.0 (April 2002), printed pp.44–47, sections 3.4.1–3.4.5, directly inspected 2026-12-06. Earlier `observe_vu_pair_lanes` returns an intersection of write masks, not an architectural winner. Same-register simultaneous writes have COP2-transfer, upper, then lower priority regardless of lane intersection. VF reads of earlier pending results interlock per component (VF0 excluded); same-pair dependencies do not cause that stall. Either half's hazard stalls the pair. ACC/I/Q/P/R are not ordinary VF scoreboard operands; use explicit Q/P synchronization where required. Macro VF hazard granularity differs (p.46).

The FMAC example (Fig.3-3, p.45) corroborates the independent source-model four-cycle VF readiness delay when measured between T-stage reads; DIV (Fig.3-7, p.47) shows a seven-cycle T-stage separation. These examples do not establish a full scheduler. Added separate pure queries accepting caller-supplied pending lanes and actual concurrent writer presence, with 8192 VF cases and all eight priority combinations. No change to the existing source-model lane projection or its evidence class. Physical timing remains untested.

## COP0 interrupt and exception routing

EE-CORE v6.0, April 2002, printed pp.73–75, 90–92, 94, 98–99, 101, 109–110; EE-ISA pp.314–316. Direct rendered-page inspection on 2026-12-06. All 14 level-1 codes in the existing source-inspected exception inventory agree with the Cause register and exception summary; the three vector pairs agree with Table 4-1. Keep the source inventory's evidence class. The existing generic eight-bit IM/IP layouts include reserved positions; Status.FR is not specified and BEM bit 12 is missing. Preserve that historical layout for compatibility and use the independent specified interrupt mask 0x8c00. No software IRQs. See EE-023 and EE-024 for manual inconsistencies.

Independent queries cover IRQ gating, effective privilege, EI/DI changes to EIE, six vector classes (BEV vs DEV selection), nested level-1 restart preservation and ERET return selection. EI/DI/ERET fixed fields are also checked. The nested-refill vector is common; interrupts are gated during EXL/ERL, so the vector lookup for an interrupt is not a claim that an interrupt can be recognized then. Only accepted exception restart fields and ERET PC/Status are modeled; reset side effects, level-2 cause writes, exact arbitration, bus errors, pending pipeline state, fault register writes and timing remain outside scope. Tests enumerate 1,048,576 IRQ gate/mask combinations, privilege and EDI combinations, all vector flag combinations and ERET levels. No hardware measurements.

## COP1 raw numeric format and control flags

EE-CORE v6.0, April 2002, printed pp.156, 158–159, 163 (sections 8.1, 8.3, 8.6); EE-ISA pp.356–357. Rendered pages inspected 2026-12-06. Existing nine FCR31 field positions match the specified writable fields; forced readback bits 24 and 0 match the pinned PCSX2 CFC1 mask/or for index 31. FCR0 implementation byte is 0x2e; revision is not a universal constant. Exponent zero represents signed zero, exponent 255 is finite. This does not imply IEEE host arithmetic compatibility.

Added independent raw-bit FCR queries, caller-selected cause/sticky transition, saturating truncation for CVT.W.S and DIV.S zero-divisor result/flag subset. The latter distinguishes zero/zero from nonzero/zero and preserves unaffected flags; nonzero divisor returns no observation. No general division, floating-point rounding, accumulator model or arithmetic timing is claimed. Tests compare all 32 single-bit FCR31 peer readbacks, enumerate flag transitions and revision bytes, and exercise conversion boundaries and zero/nonzero division pairs. CVT.W.S and DIV.S encoding diagrams checked too. No change to the existing implementation-observation API.

## COP0 address-fault and NMI state

EE-CORE v6.0, April 2002, printed pp.66,71,75,96,100–103 (sections 4.2.2, 4.2.6–4.2.9), rendered pages checked on 2026-12-06. Added an already-classified address-fault query: TLB refill and invalid share cause codes but not vector class; a modification fault requires a store. BadVAddr, Context.BadVPN2 and EntryHi.VPN2 are projected from the fault address, with PTEBase retained and ASID supplied explicitly. Address-error Context and EntryHi.VPN are undefined; the query withholds the entire EntryHi projection rather than asserting a complete value. EntryLo is outside the projection (undefined for these fault cases). Existing source-inspected exception records retain their identity and provenance. NMI entry is gated by ERL, saves ErrorEPC/BD2, sets BEV/ERL and updates EXC2=1 without changing unrelated state. Tests enumerate address one-hot bits, all four fault classes and access directions, and NMI status/cause bit inputs. No TLB search, reset-state synthesis, counter/debug recognition or arbitration is claimed.

## COP1 comparison instructions

EE-ISA v6.0 (April 2002), printed pp.349–352, rendered diagrams and operation sections inspected 2026-12-06. Existing c_eq/c_f/c_le/c_lt leaf selectors and two FPR read operands agree. Bits 10–6 must be zero in the specified patterns, unlike the broader selector masks. The four operations update only FCR31.C; signed zeros compare equal and exponent-255 inputs are finite in the EE format (EE-CORE p.156, previously verified). C.LE.S uses inclusive comparison despite imprecise wording in the prose (EE-025). Added an independent ordered-key comparison query, with 1,152 synthetic rank/flag cases, and independently compared 92 explicit hexadecimal historical comparisons via an exact scaled BigInt model; all matched. No host floating-point or new hardware execution. The comparison query assumes an executable instruction and does not model COP1 enablement or stalls.

## VU control-flow placement and FDIV synchronization

EE-VU v6.0, April 2002, printed pp.46–47,50–54,175–176,195. Rendered pages inspected 2026-12-06. The E-delay restrictions cover branches, VU memory operations, selected external-unit synchronization, XGKICK and repeated E bits. Expanded the existing independent lower-instruction placement query and applied it to the bounded VU flow inspector's existing complex_delay disposition; I-bit literals remain literals. JR/JALR/WAITQ fixed fields checked against the current selectors, without treating the five-bit register diagrams as proof of legal VI indices. The branch-operand placement gap is one intervening instruction for ordinary VI producers, zero for ten named flag-check operations (p.50); the caller must identify the actual producer of a conditional branch operand. No automatic branch stall or value forwarding is inferred.

The FDIV writeback spacing is seven T-stage cycles for DIV/SQRT and thirteen for RSQRT; FDIV resource contention and WAITQ can postpone issue until the previous result is available. Reading Q alone does not interlock; other hazards may still delay the pair. The query accepts the caller's remaining time to writeback; it does not schedule or compute Q. An E-bit stop does not cancel outstanding FDIV/EFU work (p.54). Added exhaustive selected lower-selector/remaining-time checks and a flow regression distinguishing a forbidden E-delay LQ from an immediate literal. Hardware FDIV timing and full context legality remain open.

## VU macro interlocks and EFU issue boundary

EE-VU v6.0 (April 2002), printed pp.48–49 (3.4.6), 194 (WAITP), 210–211 (5.4.2), 215–218 (5.4.5–5.4.8), rendered pages inspected 2026-12-06. Macro ordinary-register RAW/WAW checks use the register number rather than the VF component; equal VF/VI numbers may alias in the scoreboard, excluding register zero. The new predicate accepts the actual pending write and next read/write identity, and excludes VI indices outside 1–15 and VF indices outside 1–31. Special/control register dependencies are separate. Macro Q waiting and FDIV contention are distinct from ordinary Q reads. The EFU's final execution stage permits the next EFU/WAITP T stage one cycle before P writeback, so the bounded remaining-distance query differs by one from FDIV. MFP itself does not wait. WAITP fixed-field diagram independently checked; the query is VU1-only. No per-EFU arithmetic or calibrated latency table is inferred.

During a VU0 micro subroutine, interlocked reads wait for completion; interlocked writes can proceed after the microprogram releases transfers through M, and non-interlocked transfers do not wait for micro completion. Caller must establish the release state, not infer it from an arbitrary M bit. Repeated toggling after release is outside the manual's defined usage. Cache, transfer/register hazards and actual completion scheduling are not modeled. The manual also documents an unconditional one-cycle stall between adjacent EE-to-VU transfer and ordinary macro operation, an exception for VCALLMS on a cache hit, and FDIV continuation despite EE W-stage kill; these are recorded timing constraints, not implemented timing simulation. Tests cover 4356 ordinary register-bank/index combinations, selected operation/remaining distances and all 16 transfer gate combinations.

## VU control-register access and launch address units

EE-VU v6.0 (April 2002), printed pp.201–204 (5.1.3), p.250 (VCALLMSR), visually inspected 2026-12-06. All eleven named control indices in the historical inventory agree with the manual; slots 19, 23–25 and 30 are reserved in this CCR map. P is not an exposed VU0 CCR. Added independent queries for stopped/running access permissions, timing-sensitive flag accesses, ignored CMSAR1 writes while VU1 runs, specified read masks, sticky-only Status writes and FBRST command versus enable bits. VPU-STAT defined bit mask is 0x7faf, not a synthesis of live flags. The R readback exposes 23 mantissa bits, not a complete R float. CMSAR0 is a pair-address launch selector (VCALLMSR); CMSAR1 is a byte-address launch register. The independent address query deliberately accepts only aligned in-range inputs, leaving wrap/reserved values unspecified. VCALLMSR fixed field fs=27 verified; two VNOP instructions after CMSAR0 write are specified, concurrent VIF launch is undefined. No actual reset, force-break or microprogram launch scheduling is simulated. All 32 control indices plus out-of-range tested for both running states and directions; all 4096 FBRST low-field combinations and 65537 raw launch addresses checked. Historical inventory unchanged.

## COP0 virtual segment and ordinary TLB lookup

EE-CORE v6.0, April 2002, printed pp.65,67,114–117,119–125 (sections 5.1.4–5.2.5), rendered pages inspected 2026-12-06. Independent queries separate effective-mode segment classification from the ordinary associative lookup. Kernel ERL low-half direct accesses, kseg0 Config-dependent cache selection, kseg1 uncached accesses and user/supervisor range errors are explicit. The ordinary query takes a complete caller-supplied set of up to 48 entries represented as EntryHi/EntryLo0/1 plus extracted MASK. It uses both G bits and ASID, selects even/odd pages by page size, preserves invalid-before-modified priority, reports multiple matching entries instead of choosing one, and projects the upper PFN bits plus virtual page offset and selected cache mode. Invalid page masks, scratchpad configurations and reserved selected cache modes yield unspecified rather than an invented physical address. This is not an MMU or a full hardware TLB: the caller supplies an ordinary-only set and already classified mapped address; alignment, refill delivery, scratchpad matching/paired-region constraints, replacement and bus access remain separate. EE-026 records the reversed G-bit condition in the p.121 prose. Tests cover 128 segment combinations, 448 ordinary page/half/permission/ASID combinations and explicit multi-match, non-global, unsupported and miss cases.

## COP0 selected scratchpad projection and Random/Wired

EE-CORE v6.0 April 2002 printed pp.64–65,68,125,140; rendered pages checked 2026-12-06. A selected S=1 mapping with MASK=0, aligned 16 KiB VPN and equal V/D bits projects the low 14 virtual bits to a scratchpad-local offset, not a main-memory physical address. Both G bits and ASID follow the ordinary lookup rule; invalid and modified cases remain separate. The paired neighbouring 16 KiB region cannot be mapped using an overlapping 16 KiB ordinary page pair; four 4 KiB pages or another valid scratchpad mapping are documented alternatives. That table-wide legality and mixed-entry arbitration are not implemented by this single-entry helper. Cache readback is specified as uncached for scratchpad; PFN and C are ignored by mapping. Random cycles through Wired..47, resetting to 47 on a valid Wired write; caller supplies execution cycles, not a host time or retirement count. Invalid Wired/random inputs are outside this projection. Synthetic checks enumerate all 16 KiB offsets for 32 flag/ASID/access combinations (524288 cases), and compare modular Random advancement to an iterative model for all candidate register pairs and 0..96 execution cycles. No hardware timing or scheduler validation.

## Integrated bounded EE address translation

EE-CORE v6.0 April 2002 pp.121–125, especially Fig.5-8 and Fig.5-10, rechecked against rendered pages 2026-12-06. The new integrated query routes privilege/segment classification through a mixed ordinary/scratchpad TLB match, then permissions and memory target selection. Main-memory physical and scratchpad-local addresses are distinct; unsupported configurations, multi-match, refill, invalid, modification and address-error outcomes are explicit. A separate table inspection detects intersecting match domains independent of V/D, including the 16 KiB scratchpad paired-region restriction; distinct non-global ASIDs remain separate. Direct accesses bypass the table. Recognized fault outcomes can feed the existing fault-register/vector-class projection without inventing an exception for ambiguous or unsupported states. The fixture exercises every byte in a 32 KiB mixed region in both access directions (65536 checks), directed privilege/ASID/multi-match and fault chaining. The API is a bounded pure reference, not a TLB storage engine; it does not perform alignment, fetch, bus transactions, cache operations, register writes or exception delivery. It does not assert that a supported table is legal in all operating contexts.

## Integrated exception entry and performance-counter control

EE-CORE v6.0 April 2002 pp.73,78,90–92,95–98,144–146,150–151, rendered pages reviewed 2026-12-06. Added cohesive level-1 and recognized level-2 entry projections preserving EPC/ErrorEPC separation, BD/BD2, nested EXL restart, coprocessor CE, vector selection, ERL inhibition and NMI BEV. IRQ recognition uses the prior pending gate; other event recognition and pipeline cancellation are supplied by the caller. Reset exposes known initialization fields as mask/value pairs rather than zeroing undefined state (cache reset operations remain documentary). The new counter API checks counter-specific event selector, mode, CTE, EXL and ERL; advances one supplied event through first overflow and exposes the pending exception condition. It does not derive events, cycle timing or post-overflow counter behavior. EE-027 records the contradictory ERL expression. Config.K0=0 is valid for direct kseg0, unlike ordinary TLB C=0; corrected the integrated translation path and its fixture. ICE/DCE override of actual cache use remains outside the address-routing result. Added cross-state level-1/2 and performance-counter gating, overflow and reset tests.

## Integer-only COP1 arithmetic candidate

EE-CORE v6.0 April 2002 pp.156,162–163 and EE-ISA pp.343–344,355,357,364–366,371,373–376, rendered pages inspected 2026-12-06. Seven further fixed-field patterns verified (CVT.S.W, MFC1, MTC1, MOV, NEG, ADDA, MULA). A portable 64-bit candidate uses raw unpack, exponent alignment with discarded-tail indication, exact integer product, scaled quotient, signed saturation/flush and a nearest integer square-root projection. Flags use the existing affected/sticky helper; DIV/SQRT update I/D rather than O/U. The candidate deliberately separates mathematical truncation from silicon-specific internal rounding. Independent arbitrary-precision arithmetic evaluated all 141 explicit raw arithmetic words, 57 explicit DIV/MUL/MULA words, and 21 CVT.S.W values in the pinned corpus; all 219 matched truncation (nearest-even CVT.S.W matched only 17/21). The selected cases do not distinguish most arithmetic rounding policies. SQRT historical negative zero disagrees with p.376; model returns positive zero (EE-028). Other root rounding, MADD/MSUB accumulator saturation/internal state and RSQRT remain open. New synthetic native tests cover signs, all normal exponents, power-of-two roots, operand identities and boundary flags. No physical execution or exact silicon claim.

### Accumulator and root candidate extension

EE-ISA v6.0 pp.361–362,375–376 and EE-CORE p.163 reviewed. Independent BigInt staged multiplication/addition initially matched 114/128 explicit MADD/MSUB result words; prioritizing product overflow and retaining a saturated raw ACC maximum matched all 128. Raw maximum is not proof of hidden ACC overflow state, and exponent-255 is otherwise finite; retain this as a candidate rather than implementing the manual's ambiguous exponent test as universal legality. Product underflow sticky and rounded-result flags are candidate projections. For root arithmetic, nearest integer root matches all ten explicit SQRT words (including historical +0 for negative zero). RSQRT rounded-root then truncating division matches 21/22, with the specific 1/sqrt(25) discrepancy (0x3e4ccccc vs recorded 0x3e4ccccd); nearest rounding of an exact combined result instead matches 18/22. Do not select a rounding policy per input to conceal disagreement. RSQRT zero-denominator uses sign of numerator, and candidate I/D follows p.375; conflicting zero-zero flag evidence remains open. The independent Python checker retains these models and exact mismatch disposition. New native tests cover saturation precedence, ACC versus FPR destination, signed zero and the known mismatch. No full hardware rounding oracle.

## VU integer, flag, CLIP, random and conversion state

EE-VU v6.0 April 2002 pp.17,39–41,75,77,81,186–187, rendered pages inspected 2026-12-06. Added an independent bounded state interface: 16-bit VI wrap and zero-register suppression, architectural x/y/z/w masked VF writes, per-lane MAC plus current/sticky STATUS assembly (product flags contribute only sticky bits), FDIV I/D current/sticky updates, FSSET sticky replacement, CLIP six-bit history and FCGET low 12 bits, and RINIT/RXOR/RNEXT/RGET mantissa projections. RINIT/RNEXT additional encoding masks checked from diagrams. RNG left-shift orientation with taps 22 and 4 follows the stated polynomial and historical sequence; corpus alone does not distinguish all possible taps. Native fixtures include the full nonzero LFSR period, every VI word and signed Imm5, all 16 lane masks times all 65536 flag combinations, and fixed-point round trips for the four documented fractional widths. Fixed-point conversion uses the integer-only mathematical candidate, not a claim of exact arbitrary-input VU rounding. Flag assembly accepts already classified outcomes and does not infer negative-zero sign flags or model pipeline visibility. No physical hardware execution.

## VU outer product and bounded Q pair execution

EE-VU v6.0 April 2002, printed pp.116–117, 129, 188, 193 and section 2.3 p.28, pipeline figures pp.46–48. OPMULA/OPMSUB have fixed xyz destinations and identical cyclic input lane permutations; reversing the operands for OPMSUB gives the cross product. The reference composes the existing staged arithmetic candidate (not hardware multiply or hidden ACC precision). FDIV results carry explicit I/D classifications and T-to-publication distances of 7/13; zero-over-zero sets I rather than D. Root and quotient rounding reuse the mathematical candidate, with VU-specific exception projection. Negative-zero root handling, RSQRT zero-sign/flag edges and exact numerical precision remain provisional. The bounded Q pair interface advances elapsed cycles, stalls both halves for resource/WAITQ dependencies, and snapshots Q after the stall; it does not infer VF readiness or complete flag timing. The caller supplies other hazards and operand snapshots. No hardware execution.

## EFU arithmetic and external-pair clock candidate

EE-VU v6.0 April 2002 pp.130,132,134,136–145 (all thirteen operations), p.355 (EATAN nanocode), pp.48–49 (EFU issue and WAITP). Rendered pages reviewed. Implemented all thirteen staged mathematical candidates, explicitly labelled domain validity, and VU1-only acceptance. The EATANxy printed reduced numerator on p.132 is inconsistent with its y/x description and the analogous xz formula; use y-x as the algebraically consistent candidate, not y-1. Manual nanocode confirms constant insertion before the last term. ESIN uses the documented S4 word, not the previously rejected peer value. The numerical primitives are still the independent mathematical approximation, not the production asymmetric Booth/guard-bit model; no corpus equivalence is asserted. P publication retains the retiring result when the next EFU issues at the last execute stage. A common Q/P pair clock advances the other unit during stalls, including WAITP's one-cycle-early release. VF/VI timing and operand sampling are still external.

## Bounded local VU memory and branch execution

EE-VU v6.0 April 2002 pp.50,163,168,174–180,182,184,190–192 rendered pages reviewed. Local memory operations use 16-byte address units, signed Imm11 for offset forms, immutable VI0/VF0, pre/post VI updates, low-16 integer reads and zero-extended integer writes; integer loads require one lane. Same-register upper VF write discards the entire lower vector load even with disjoint lanes, while the address update is independent. SQD/SQI operation pseudo-code names VI[is] for address update despite the VI[it] mnemonic, prose and examples; use it. Branches use signed 16-bit conditions, one delay pair, byte PC and pair-index indirect/link values. The manual's JALR assignment order and byte/pair notation are clarified by the pinned VU0 historical branch source/transcript: distinct and aliased target/link registers both reach target 6, saving pair 4. Caller must establish VI operand readiness; adjacent producer hazards and branch delay control are not automatically executed. Reject local-memory addresses outside the supplied exact VU0/VU1 span and branch boundaries rather than treating unsupported apertures/wrap as aliases. No timing simulation or new hardware execution.

## Common ordinary-register and Q/P pair issue clock

EE-VU v6.0 April 2002 pp.44–45,49–50, rendered pipeline diagrams reviewed. Added explicit upper/lower lane effects and ordinary VI memory readiness to the existing external Q/P clock. Pending earlier VF writes interlock only on intersecting read lanes; VI memory interlocks are per register, VI/VF0 excluded. Same-pair reads do not interlock and whole-register upper priority discards lower writes even with disjoint lanes. A shared T-stage delay takes the maximum of ordinary and external hazards, then retires one issue cycle. Four-cycle VF/VI memory availability follows the scoped documented examples. The caller still supplies actual operand effects and T-stage snapshots; no complete decode, delayed VF/VI values, branch producer inference, full flags or COP2 external transfer scheduling. Conditional branch adjacency is a separate placement constraint, not an automatically inserted bubble.

## Decoded ordinary dependency projection and control cursor

Directly reviewed EE-VU v6.0 April 2002 printed pp.44–45,49–50 (sections 3.4.1–3.4.4 and 3.4.7–3.4.8). FMAC T-to-S availability is four cycles; IALU ordinary results forward after one cycle despite S-stage physical writeback, and conditional branch operands have the separate one-pair placement requirement except flag checks. The new projection derives ordinary VF/VI effects from the existing source-inspected typed operands, including broadcast/scalar lanes, MR32 permutation, implicit VI1, fixed xyz and EFU component sets; known unit/encoding/E-delay constraints reject out-of-scope inputs. This is not a complete primary operand audit. A bounded control cursor enforces exactly one ordinary delay pair before selected branch redirection or E termination, rejects nested branch/E combinations and does not cancel outstanding Q/P operations. Cursor receives caller-resolved control decisions, not a full execution engine. No hardware measurements.

## Scoped executable micro-pair composition

Direct review of EE-VU v6.0 April 2002 pp.33,66 confirmed I literal written at T for subsequent use and ABS masked VF output without flag changes, four-cycle latency. Compose decoded upper NOP/ABS/MAX/MINI families with lower IALU, local memory, transfer, FDIV/EFU, synchronization and branch operations through the shared timed value interface. Same-pair I load/consume, M/D/T, unsupported upper flags/ACC and external transfers are rejected rather than assigned speculative semantics. Memory stores stage a bounded local copy before commit; branch condition producer placement and one delay pair are explicit. The source-observed EFU candidate is optional; FDIV numerical candidate remains mathematical. No complete hardware scheduler or new hardware evidence.

## Integrated FMAC, ACC and flags

EE-VU v6.0 April 2002 printed pp.39–41,44–45 (sections 3.3.1–3.3.5, 3.4.1–3.4.4, figure 3-3), pp.146–157 reviewed as rendered pages. ACC forwarding does not use the ordinary VF hazard delay; consecutive MULA/MADDA/MADD can issue without a special-register interlock. The micro-visible rounded ACC candidate forwards at the next issue boundary; hidden precision/physical writeback are not established. FMAC MAC/current STATUS and sticky contributions publish four cycles after issue, with sticky contributions merged into live STATUS, not stale issue-time snapshots; Q status shares the same clock. CLIP publishes a six-bit judgment into the retiring history and FCSET replaces it at S. Lower flag tests consume currently published values without a flag RAW stall. FSSET replaces sticky bits at S; same-pair FMAC+FSSET is rejected pending precise current/sticky priority evidence, and simultaneous FDIV retirement/FSSET ordering is provisional (Q before FSSET). No new hardware execution or full FMAC accuracy claim.

## RNG, external VIF reads and fixed fields

EE-VU v6.0 April 2002 printed pp.146–157,185–187,189,196–198 rendered pages reviewed. Lower RNG instructions use the existing 23-bit R transition candidate; R is forwarded without a VF hazard and RNEXT advances even if its vector destination is discarded. Vector output remains four-cycle publication. XITOP and XTOP consume explicitly supplied T-stage VIF snapshots; XITOP applies unit-specific widths and XTOP is VU1-only. Missing context rejects execution. XGKICK remains outside execution because PATH1 arbitration and prior store publication need external evidence. Fixed-field projections expanded for flag/R/VIF/GIF instructions from diagrams; FSSET low immediate bits remain ignored per operation text, not classified illegal. These checks do not infer exceptions for noncanonical encodings.

## F2.10 address regions and external aperture

EE-VU v6.0 April 2002 printed pp.18,221–222 (sections 1.1.5,5.5.3–5.5.5) rendered diagrams reviewed. Canonical VU0 local data 256 qwords, VU1 1024; VU0 qwords 0x400–0x43f classify VU1 VF, VI, documented control or reserved slots. VF/VI require VU1 stopped; control snapshots additionally require GIF stopped. VF0/VI0 immutable. VI reads zero-extend and only x-selected low-half writes supported; padding/control writes rejected pending side effects. Source-derived local wrap is explicitly opt-in: pinned R5900 5493a60a04d8483de0f90c64d47806e4b40bc755 src/runtime/ee_vu0.cpp lines 1426–1465, 2034–2038 and src/runtime/ee_vu1.cpp lines 44–47. VU0 aliases with effective byte bit 14 set remain unresolved outside canonical mapping; VU1 masks to 1024 qwords. No primary claim for aliases or VI0 predecrement address behaviour. The canonical strict memory helper remains default. Aperture helpers consume external physical snapshots; integration with delayed store/control scheduling is separate.

## F2.10 store visibility candidate

EE-VU v6.0 April 2002 printed pp.173–174,190–192 and 196 reviewed rendered: store instructions specify throughput 1/latency 4; XGKICK warns that prior store visibility must be respected. The integrated reference now delays external masked qword publication by four T-relative cycles. For subsequent micro loads, an ordered source-observed view overlays older issued stores (pinned R5900 5493a60a src/runtime/ee_vu0.cpp lines 1449 onward, ee_vu1.cpp local stores); this is a compositional model, not a claim about physical LSU forwarding. Actual store writeback edge and overlapping load/store observations require hardware corroboration. Invalid pairs do not advance queues or mutate memory. Use advance_vu_micro_memory for external elapsed cycles, not register-only advance_vu_timed. Explicit local wrapping policy remains opt-in. Aperture control side effects and integrated nonlocal scheduling remain separate.

Canonical aperture access also composes through the untimed local transfer helper when an explicit caller-owned s_vu1_aperture is supplied; it reports physical qword/byte coordinates and region, supports masked VF/low-half VI transfers and read-only supplied control values. Failure to establish a stopped context or supported write leaves local registers/address auto-update untouched. No automatic external aperture writeback schedule or control side-effect inference in raw pair executor. This is a bounded transfer contract; physical asynchronous access and side effects remain F2.12/F2.16 evidence tasks.

Source-model VI0 predecrement distinction: pinned R5900 5493a60a04d8483de0f90c64d47806e4b40bc755 ee_vu0.cpp lines 1426–1446 calculates indexed -1 independent of discarded VI0 update (resulting noncanonical bit-14 window is rejected by the bounded wrap model); ee_vu1.cpp lines 712–753 computes address after store_vi, which ignores VI0. Preserve this distinction only for observed_wrap, not a hardware assertion. Canonical bounded helper retains the existing zero-address interpretation pending primary/hardware evidence. Exhaustively classify all 64 canonical aperture qwords. Pending-store queue validates unit/address/mask before mutation; same backing memory identity and coherent caller-owned snapshot lifetime remain caller obligations.

## F2.11 bounded XGKICK / PATH1 request projection

EE-VU v6.0 April 2002 printed p.196 (previously inspected rendered page), pp.50–54 restrictions: XGKICK is VU1-only and prior stores require visibility spacing. Reuse the existing GIFtag decoder and payload size rules. Pinned R5900 5493a60a04d8483de0f90c64d47806e4b40bc755 src/runtime/ee_vu1.cpp lines 44–117 describes 1024-qword wrapping/EOP-bounded capture; snapshot exact tag and payload words in architectural order, preserving caller-supplied monotonically increasing identity. This is a source-observed bounded packet snapshot, not proof of full hardware streaming. Raw XGKICK consumes the common T-stage VI and published memory; rejects remaining prior stores rather than invent software spacing. Explicit busy state rejects issue without mutation; external permission separately publishes a pending packet; matching cancellation only before publication; consumed identity cannot replay. No autonomous GIF scheduling, cycle duration, PATH arbitration, live memory changes during transmission, or hardware reset semantics inferred. F3 handles global GIF/IRQ scheduling.

Re-reviewed rendered EE-VU pp.52 and 196, figure 3-18 and XGKICK remarks, 2026-12-06. The corrected sixth-edition example establishes that the second XGKICK pair's upper half issues normally while its predecessor is active; the next pair is stalled. Replace initial busy rejection with an explicit one-successor hold: accept busy XGKICK, retain pending packet identity, block following pairs until caller acknowledges predecessor completion and grants successor publication. A pending request already occupying the slot rejects a third request; elapsed register/store clocks can advance during the hold. Published packet consumption is explicit ownership/completion acknowledgement, not inferred hardware timing. Bounded snapshot capture still occurs at issue (source model); caller must preserve live packet memory as required by the manual, and arbitrary concurrent mutation/streaming remains F3. Same-pair E/FLUSH hazard requires further control audit (F2.16). No fixed busy duration inferred.

## F2.12 physical VI/ACC publication

Direct rendered review EE-VU v6.0 April 2002 p.49 figure 3-13, pp.216–218 and 234–238. Ordinary IALU results forward to the subsequent T stage, but physical VI updates at S (four T-relative cycles); CFC2 observes physical data rather than bypass results. Extend the existing four-slot writeback queue to preserve every VI write and separately track the physical value while a forwarded result is pending. Older retirement cannot overwrite a younger forwarded result. Rounded ACC candidate uses analogous delayed publication; this is not an externally readable CCR or proof of hidden accumulator precision. Load/younger IALU WAW remains conservatively refused pending exact precedence evidence. Caller may initialize idle register snapshots directly; outstanding writes require coherent use of the queue. Consecutive forwarded VI and ACC values and staged physical observation tested, CI pending.
