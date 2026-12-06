# Ghidra selector and register-model reports

Local reports only, prepared 2026-12-06. Target revision
`4c787f8adcfa426031bd892c76ffc68368d3894e`; comparison PCSX2
`ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880`. No upstream
submission, live Ghidra build or console execution was performed.
The reports are independent: a mnemonic correction does not establish
correct p-code, register semantics or instruction legality.

## EE-018 — BC0 true-likely mnemonic

**Disposition:** source-confirmed mnemonic inconsistency; proposed
narrow display correction.

**Source:** [COP0 constructors, lines 77–109](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/cop0.sinc#L77-L109).
The two likely forms have different selectors (2 and 3), but both
display BC0FL. The comment and condition at selector 3 describe the
true-likely form. [PCSX2 selector table](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/R5900OpcodeTables.cpp#L582)
distinguishes the four forms.

**Synthetic reproduction:** disassemble the following little-endian
words individually at 0x1000; use a zero word for the delay slot if
the disassembler requires it. The common displacement is +1,
giving branch destination 0x1008.

| Word | Source-observed mnemonic | Expected comparison mnemonic |
| --- | --- | --- |
| 0x41000001 | bc0f | bc0f |
| 0x41010001 | bc0t | bc0t |
| 0x41020001 | bc0fl | bc0fl |
| 0x41030001 | bc0fl | bc0tl |

Run `python tools/compare_ghidra_cop.py` on the retained selector
observations, optionally supplying the exact pinned SLEIGH tree with
`--sources PATH` as documented by the tool. The local comparison
recognizes selector 3 as `r5900:cop0_branch:3`.

**Correction:** change only the displayed mnemonic of selector 3 to
BC0TL. Preserve selector, condition, branch operands and delay-slot
behaviour unless independently tested. The separate BC0T constructor
at line 95 merits operand-display review; it is not part of this fix.
The earlier BC2 likely delay-order allegation is withdrawn.
Evidence: source-inspected, cross-implementation naming agreement and [EE-ISA p.293](https://docs.alexrp.com/mips/ee_insns.pdf#page=293);
not a live disassembler or architectural behaviour test.

## EE-019 — TLBR PageMask dependency

**Disposition:** source-confirmed dependency mismatch; distinct helper
recommended.

**Source:** [helper declarations](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/cop0.sinc#L50-L55)
and [TLBR/TLBWI](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/cop0.sinc#L232-L243).
TLBR assigns both EntryLo1 and PageMask from the same EntryLo1 helper
with the same Index argument. No dedicated PageMask read helper is
declared there. [PCSX2 TLBR](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/COP0.cpp#L397-L419)
uses separate TLB fields for PageMask and EntryLo1.

**Synthetic reproduction:** decode word 0x42000001 (TLBR) and examine
the symbolic output dependencies. Use a hypothetical TLB entry with
Index 0, EntryLo1 0x00000102 and PageMask 0x00006000. These are
distinguishable example field values, not a console fixture. The
pinned SLEIGH assigns the same helper expression to both outputs;
the expected model retains independent values/dependencies.
An opaque helper is not an executed TLB implementation.

**Correction:** introduce a distinct PageMask read operation and use
it for PageMask, keeping the remaining TLBR assignments unchanged.
Do not infer full masks, G-bit rules, index behaviour or timing
from this report. Verify generated p-code in the target Ghidra
version before external submission. Evidence: source-inspected,
with separate-field corroboration in PCSX2 and [EE-ISA p.338](https://docs.alexrp.com/mips/ee_insns.pdf#page=338); no compiled SLEIGH test.

## EE-017 — PHMSDH versus PHMSBH

**Disposition:** primary-manual-confirmed mnemonic discrepancy; naming-only correction justified.

**Source:** [MMI macro declaration, line 344](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/eecore.sinc#L344)
and [PCSX2 MMI2 table](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/R5900OpcodeTables.cpp#L555).
The pinned macro calls the selector PHMSDH. The reference and PCSX2
name it PHMSBH. The retained selector mask is 0xfc0007ff and value
0x70000549 (MMI2 selector 21). The mask excludes register fields.

**Synthetic reproduction:** disassemble 0x70430549 with nonzero
source registers (rs=2, rt=3, rd=0), or the bare selector
0x70000549. The former differs only in register bits.
`python tools/compare_ghidra_mmi.py` checks the retained 91
declarations and reports the naming difference. With independently
obtained pinned files, the tool also supports `--source` and
`--tokens` for re-extraction.

**Expected/observed:** same selector, different mnemonic. [EE-ISA v6.0 p.211](https://docs.alexrp.com/mips/ee_insns.pdf#page=211) confirms PHMSBH and the selector. Rename only; no selector or arithmetic change justified. No live upstream execution test.

## EE-022 — VF/ACC storage aliases

**Disposition:** source-confirmed storage-layout difference, not a
confirmed lane-semantics bug.

**Source:** [VF declarations](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/cop2.sinc#L28-L73),
[ACC declarations](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/cop2.sinc#L110-L111),
and [PCSX2 VECTOR storage](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/VU.h#L35-L48).

**Synthetic reproduction:** assign four distinguishable 32-bit
values 0x11111111, 0x22222222, 0x33333333, 0x44444444 to
successive offsets 0, 4, 8, 12 of a 16-byte storage object.
Read named lanes under each source-declared alias layout.

| Model | x | y | z | w |
| --- | --- | --- | --- | --- |
| Ghidra VF | 0x44444444 | 0x22222222 | 0x33333333 | 0x11111111 |
| Ghidra ACC | 0x44444444 | 0x33333333 | 0x22222222 | 0x11111111 |
| PCSX2 VECTOR | 0x11111111 | 0x22222222 | 0x33333333 | 0x44444444 |

Run `python tools/compare_ghidra_registers.py` to check retained
layouts; `--sources PATH` rechecks the pinned source observations.
This synthetic alias interpretation tests storage offsets, not
the architecture. Test a distinct-lane VF load/store and
ACC-producing operation with architectural lane labels before
proposing a change. Ghidra's internal storage can legitimately
differ if every mapping and operation is consistent.

The COP0 slot-23/24 name differences in the broader ledger entry
are likewise storage/model observations: Ghidra names BadPAddr/Debug
([declarations](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/cop0.sinc#L3-L13)).
Do not treat generic peer storage labels as architectural proof.
No automatic correction is proposed for EE-022.
