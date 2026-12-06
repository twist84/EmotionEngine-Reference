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
