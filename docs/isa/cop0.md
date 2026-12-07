# COP0, exceptions, memory and timing

Separate translation, privilege, cacheability, fault classification, interrupts and cycle accounting. TLB records need ASID/global matching, page masks, valid/dirty bits, scratchpad special mapping and exact fault effects. The prior TLB audit identifies a 16 KiB scratchpad region with mask zero, equal V/D halves, ignored PFN/cache fields and a 14-bit offset; the alignment, mask and equal V/D restrictions and ignored PFN/cache inputs are now independently confirmed (EE-CORE v6.0 pp.67, 125, 140). The local constraint does not establish complete translation or exception behavior. See the [primary audit](primary-manual-audit.md#cop0-tlb-field-and-configuration-audit).

PCR0/PCR1 selector 2 distinguishes single/dual issue; issued and completed events are not interchangeable. ERL/EXL/CTE and privilege gating, counter overflow and exception delivery need separate evidence. The compatibility clock is not calibrated R5900 timing. Instruction latency, throughput, dynamic pairing, hazards and cache misses are distinct.

References: [EE Core User Manual v6.0](https://docs.alexrp.com/mips/ee.pdf) (prior citations: section 5.2.5, 6.4, Table 7-1 p.146); [TLB audit](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/EE_MEMORY_TLB_ACCURACY.md), [performance audit](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/COP0_PERFORMANCE_ACCURACY.md), [timing audit](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/M1_A_R5900_REFERENCE_AUDIT.md), [physical console benchmark](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/docs/R5900_HARDWARE_TIMING.md). No new physical timing measurements.

## Register, exception and counter inventories

[Register slots and bitfields](../../data/isa/coprocessor-registers.json) distinguish peer storage names from the runtime's named register subset. [Performance event selectors](../../data/isa/cop0-performance-events.json) enumerate both counters separately (32 selectors each). [Level 1 exceptions](../../data/isa/cop0-exceptions.json) record 14 codes and refill/common/interrupt vectors. The cause code alone cannot distinguish TLB invalid from refill; preserve EPC/BD on nested entry. ERET selects ErrorEPC with ERL set, otherwise EPC. Level 2 and debug/reset routing still require separate evidence. No calibrated timing is asserted.


## Scoped write-policy reference

[The pinned runtime write helper, lines 157–192](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_exceptions.cpp#L157-L192)
ignores writes to Random, BadVAddr, Cause and PRId, assigns Compare
with timer acknowledgment, resets Random to 47 for Wired values below
48, and otherwise assigns storage without additional audited masks.
`coprocessor_access.hpp` represents these source observations as a
pure local update description, including a Cause.IP7 clear mask and
optional Random update. Unknown register semantics are not made valid
by the fallback assignment. No complete TLB, exception, interrupt or
scheduler model follows; the clock-synchronized path at lines 199–253
is explicitly outside this query. Test all 32 indices, invalid indices,
and the Wired boundary independently. Primary manual claims in the
source comments have not been newly verified here.

## Independent specification checks

See [primary audit](primary-manual-audit.md#cop0-interrupt-and-exception-routing) for verified interrupt gates, effective modes, vector addresses, restart and return queries. Existing generic Status/Cause layout rows retain historical provenance; their full IM/IP fields do not establish implemented interrupt lines. BEM and reserved FR handling require separate register-layout work. See the manual-internal conflicts in the [ledger](../discrepancies.md).

The [address-fault and NMI audit](primary-manual-audit.md#cop0-address-fault-and-nmi-state) adds bounded state projections for recognized address faults and NMI. Undefined fields are not inferred to be preserved; reset and other level-2 recognition remain open.

The [virtual segment and ordinary lookup audit](primary-manual-audit.md#cop0-virtual-segment-and-ordinary-tlb-lookup) adds independent privilege/segment routing and an ordinary-entry-only associative lookup. Multiple matches and unsupported configuration are explicit; this is not a complete MMU or memory-access implementation.

The [scratchpad/Random audit](primary-manual-audit.md#cop0-selected-scratchpad-projection-and-randomwired) now includes local offsets and valid/dirty outcomes for a selected mapping, plus bounded Random progression. Mixed scratchpad/ordinary matching and table-wide restrictions are still outside the API.

The integrated `specified_ee_translate` query composes segment routing and mixed-entry lookup; `specified_tlb_table_status` checks overlapping match domains, and `specified_translation_fault` connects recognized faults to the existing register/vector projection. See [integrated audit](primary-manual-audit.md#integrated-bounded-ee-address-translation). This closes the bounded address-routing workstream, subject to CI, not the complete COP0 architecture.

Integrated exception entry and performance-counter control queries are now documented in the [primary audit](primary-manual-audit.md#integrated-exception-entry-and-performance-counter-control). Reset returns known fields only; actual pipeline and cache reset, breakpoint recognition and counter event generation remain outside the state projection.

## Specialized COP0 transfer fields

The independent `cop0_transfer.hpp` classifier distinguishes ordinary MFC0/MTC0 forms from the overlapping debug and performance banks under their broad decoder selectors. EE-ISA v6.0 (April 2002), printed pp.317–336, directly inspected as rendered pages: debug rd=24 selectors 0,2–7; performance rd=25, CCR selector 0 and counter selectors 1/3. The generic low eleven zero bits overlap the BPC/CCR aliases; classification retains their specialized meaning without changing the main decoder. Reads project signed low-64 writeback; writes project low 32 bits and explicit SYNC.P update-guarantee requirement. Usability is supplied by the caller; active counter writes are undefined rather than fabricated. Ordinary rd recognition is field-only, not complete register legality. No register writable masks, BTAC flush, pipeline timing, exception or breakpoint generation inferred. See primary audit.

## Breakpoint recognition

`cop0_breakpoint.hpp` independently projects virtual instruction/data address comparisons, optional normalized data value, mode and read/write gates, status flags and trigger output. The manual disagrees about BED polarity; default returns an unresolved exception decision, with explicit prose-disable and diagram-enable candidates. ERL suppresses matching, EXL uses separate gates. No asynchronous access, physical signal timing or exception delivery. BPC reserved writes refuse; IAB/IABM low two bits fixed zero. See primary audit and discrepancy ledger.

## Selected ordinary write and Count effects

`cop0_register_effects.hpp` independently projects selected ordinary register writes, separate from the pinned runtime raw write policy. EE-CORE v6.0 pp.66,68,70,72,75,78: Context PTEBase replaces only the software field, Wired resets Random or is undefined above 47, Compare clears IP7, Cause and Random are read-only, Config preserves hardware configuration and validates K0. Fixed-zero fields normalize in this projection, without asserting arbitrary reserved write behavior. Count advance is caller-clock-driven and observes positive-increment equality, including wrap; existing pending IP7 remains latched. Initial equality without a clock, concurrent writes, clock conversion and actual interrupt delivery are outside scope.

## Ordinary TLB register and probe fields

`cop0_tlb_fields.hpp` provides raw PageMask/EntryHi/EntryLo projections for canonical ordinary entries, reusing the extracted MASK representation in `primary_constraints.hpp`. G is combined on write and replicated on read; VPN2 is masked; PFN bits preserved. The bounded probe requires all 48 ordinary slots and distinguishes hit, miss with partially known Index, multiple and unspecified. Scratchpad readback/probe, reserved C-field writes, access usability, placement and synchronization effects are not inferred. See [H5 audit](../analysis/phase-h-kernel-mmu.md) for primary pages and kernel comparisons.
