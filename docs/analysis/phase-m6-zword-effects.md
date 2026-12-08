# Phase M6.1 — Preliminary Zword effects screen

2026-12-08. Independent work during the final M5 test-only CI. No native effect code or peer source changed, no new peer execution. The existing M4 actual decoder artifact provides GPR hazard mask observations; it does not contain complete architectural effects.

## Exact source scope

Pinned Zword 13399e63690f8a15fdede1657a841b2aa420dcf6:

- [src/mips.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/mips.rs), blob f5e9bf0cf403e99fc415fca14041a217b334ef30, lines 167–225: reads/writes are GPR bit sets, zero excluded by register_mask; delayed_write refers to R3000 availability, not EE pipeline semantics; transfer writes link bit.
- [src/r5900.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/r5900.rs), blob 6754c89c665a60b5862899fa84daa50ac194e8f7, lines 63–88, 273–359: opaque operation effects, GPR inputs/outputs, partial-load old destination inputs, COP branch and register-transfer masks. Zero masks on COP arithmetic/control do not establish absence of FPR, COP0 or other effects.
- [src/r5900/vector.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/r5900/vector.rs), blob ff06e54f668b72d561afada98fc749c3b2b6e508, lines 93–157,203–246: MMI explicit GPR masks, opaque HI/LO effects, COP2 transfer GPR direction. Macro VU register effects require separate bank evidence.

Existing native explicit operand access, implicit operands and effect hints are distinct metadata fields. They are not a full execution model. Reuse existing EE dataflow, integer, COP0/COP1, VU and memory reference interfaces where applicable; don't interpret a register-index bit as a width, lane mask, preservation or actual read/write.

## Preliminary local projection

Reused authenticated original M4.2 artifact 16190294978 SHA-256 d112897bf0e9292639cfff7b639f4869e91fe5556080bad50e24ddfa472eb68f, ZIP CRC reverified. Original native.jsonl and peer.jsonl matched by raw word. Original native metadata precedes the M4.3 packed-variable-shift order correction; this preliminary projection is order-independent and the correction changed neither GPR field coordinates nor access roles. Durable comparator should use the corrected exact native stream and retain original baseline.

Scope: all 8697 common recognized rows with reviewed primary fixed-field match; not exhaustive legality or context. Construct explicit read/write bit sets from GPR operands with nonzero raw index, read/read_write and write/read_write respectively. Compare peer numeric reads/writes.

| Relation | Count |
| --- | ---: |
| Exact explicit read and write projections | 8541 |
| Reads match, write masks differ | 156 |
| Read mismatch | 0 |

All 156 differences fit the following independently separate projection policies: JAL 42 and BLTZAL/BGEZAL/BLTZALL/BGEZALL 26 each (146 implicit link-write bits), MOVZ and MOVN five each (ten explicit conditional destination write bits). When projecting potential write hazards, include GPR31 for those five link mnemonics and nonzero explicit conditional_write destination. Recomputed 8697/8697 read and potential-write mask equality. No peer delayed_write value present in these 8697 rows. Twenty-two rows have at least one outside contextual constraint: CTC1 11, CFC1 five, four REGIMM link source cases, PSRLH and PSRAH one each. Keep them marked; the hazard comparison does not assert execution legality. This is a local exploratory Python calculation from retained observations, not yet a committed reproducible comparator or accepted effect model.

## Next discriminators

1. Implement bounded reproducible report with exact inputs, original explicit masks, separate implicit link and conditional-write projections, contextual statuses, selector and support. Test negative changed masks and zero register policy; preserve unrecognized and outside-field observations without assigning effects.
2. Compare scalar/MMI storage and effective widths, HI/LO/SA, old-destination merge and GPR preservation against primary specifications and existing native execution/effect models. Do not equate GPR mask equality with width or upper-bit semantics.
3. Separate COP0 specialized fields, COP1 FPR/FCR/ACC and COP2 VF/VI/CCR, interlock, destination masks and implicit Q/P effects. Zero GPR mask or opaque operation leaves other banks unknown. Distinguish memory address input, size, read/write, merge, alignment and possible fault; use original directed fixtures.
4. Retain uncertainty and evidence types, record exact primary pages for any correction, add regressions, run native/peer gates only as required. M6 acceptance must explicitly limit observed dimensions; no new execution equivalence or hardware claim.

No production changes, third-party implementation copying, new mandatory dependency, or inferred complete effects.
