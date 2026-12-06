# Ghidra Emotion Engine: Reloaded — comparison audit

Pinned revision: [4c787f8adcfa426031bd892c76ffc68368d3894e](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/tree/4c787f8adcfa426031bd892c76ffc68368d3894e).
Root licence: Apache-2.0. No third-party implementation is imported.
This is source inspection, not a Ghidra execution or console test.

## Findings and next verification

| Area | Source observation | Reference follow-up |
| --- | --- | --- |
| DVP | Three 32-bit overlay fields, separate string table, historical assembler link | Raw parser implemented; linked LMA-to-file mapping and relocation evidence remain open |
| ISA | SLEIGH selectors and operands, COP2 interlock presentation; MMI and VU macro operations frequently use opaque pcodeops | Compare selector and operand encodings independently; do not treat opaque pcodeops as execution models |
| ABI | Compiler spec uses 32-bit pointers, 64-bit long, 8 integer argument slots (a0–a3, t0–t3), 8 float slots (f12–f19), eight-byte stack alignment, even f20–f30 preserved | Record as a Ghidra model; verify EABI variants, argument allocation and aggregate returns against toolchain evidence |
| GP discovery | Loader-provided _mips_gp_value, context, _gp/_GP, discovered GP values; assumes global GP only under selected conditions | Keep multiple conflicting GP candidates scoped; do not globally seed from an unproven value |
| Unaligned access | Pre-analysis pairs LWL/LWR, SWL/SWR, LDL/LDR, SDL/SDR to improve decompilation | Test register identity, offset difference, intervening clobbers and delay-slot control before promoting candidate pairs |
| Function patterns | Return/filler adjacency, stack allocation, GP setup, thunks, syscall stubs | Candidate-only evidence; require executable mapping and CFG ownership; syscall numbers are SDK-dependent |
| STABS | .mdebug recovery via external stdump and JSON override | Examine ccc/stdump's format and licence separately; extract function/type/global hints, without importing commercial debug data |
| Relocations | Deferred HI16/LO16 matching, signed low addends and GP/GOT handling | Differential synthetic cases; no relocation application in the current reference |
| Savestate | Script uses eeMemory.bin to update existing memory blocks | Capture format investigation only; no assumption of stable PCSX2 register serialization |
| MMIO | SLEIGH labels and label-import script | Compare exact addresses and aliases against existing inventories; no implicit writable-mask claims |

## Source entry points

All links are pinned to the audited revision.

- [Compiler specification](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/r5900.cspec)
- [EE instruction model](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/eecore.sinc)
- [COP2 definitions](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/cop2.sinc)
- [VU upper definitions](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/vuupper.sinc)
- [MMIO definitions](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/mmio.sinc)
- [Function patterns](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/patterns/r5900_LE_patterns.xml)
- [Address analysis](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/MipsR5900AddressAnalyzer.java)
- [Unaligned pair analysis](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/MipsR5900PreAnalyzer.java)
- [Relocation handling](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/relocation/EE_ElfRelocationHandler.java)
- [STABS analyzer](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/symboltable/StabsAnalyzer.java)
- [ELF extension](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/EE_ElfExtension.java)
- [Save-state importer](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/ghidra_scripts/PCSX2SaveStateImporter.java)
- [Changelog](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/CHANGELOG.md)

The changelog explicitly removes VU micro-mode disassembly in v2.0.0
and points to vutrace. It also disables DvpOverlayTable in v2.1.30.
The presence of SLEIGH files or an overlay class is not evidence of
currently functional VU microcode analysis. Further related sources:
[ccc](https://github.com/chaoticgd/ccc) and
[vutrace](https://github.com/chaoticgd/vutrace) (not yet audited).

## Scoped MMI SLEIGH comparison

The exact pinned token definition assigns prime to bits 26–31, fct to
bits 0–5 and mmiop to bits 6–10. The macro table in eecore.sinc
uses an enclosing prime=28 constraint. A directed extractor compares
the 91 single-line macro declarations, using only the constant fct and
optional mmiop fields. All 91 map uniquely to existing reference leaves;
84 have identical selector masks, seven are narrower (five PMFHL
layout variants, PMTHL.LW and PLZCW). Base mnemonics agree for 90.
At word 0x70000549, Ghidra line 344 labels the operation PHMSDH;
the reference MMI2 selector 21 is PHMSBH. No instruction was added or
renamed on this evidence. The difference may be nomenclature only.
This is not complete SLEIGH parsing, full R5900 coverage, operand
validation or execution comparison. Pseudo-instruction constructors
outside the selected macro table are intentionally excluded.

Run `python tools/compare_ghidra_mmi.py` to validate retained
observations, or pass `--source /path/eecore.sinc --tokens /path/base.sinc`
from the pinned revision to repeat extraction after checking Git blob
identities. No upstream code or p-code bodies are vendored. CI validates
the retained observation comparison without fetching external repositories.

## COP0, COP1 and COP2 selector comparison

The directed extractor now covers constant conjunctions from the pinned
cop0.sinc, cop1.sinc, cop2.sinc and vuupper.sinc. The latter is included
in COP2 macro mode; it is not a separate VU microcode decoder. Broadcast
constructors are expanded into four lane values. Parenthesized CFC1
alternatives are deliberately omitted, and clear/catch-all constructors
are excluded. The retained masks are sufficient to imply a unique
reference selector, not a complete SLEIGH legality predicate.

| Source | Observations | Normalized agreement | COP0 aliases | Mnemonic differences |
| --- | ---: | ---: | ---: | ---: |
| cop0 | 30 | 13 | 16 | 1 |
| cop1 | 34 | 34 | 0 | 0 |
| cop2 | 12 | 12 | 0 | 0 |
| vuupper (macro) | 118 | 114 | 0 | 4 |
| Total | 194 | 173 | 16 | 5 |

The COP0 aliases select debug/performance subregisters within MFC0/ MTC0,
not new instruction families. At 0x41030000 the peer displays BC0FL
for the true-likely branch. The VMINIBC broadcast spelling yields
vminibcx/y/z/w while the reference uses vminix/y/z/w. No decoder names
or masks were changed. Separately, source inspection shows BC2FL/BC2TL
execute their delay slot before testing the condition, unlike the
COP0/COP1 likely model. This is an implementation discrepancy, not
hardware testing. COP0 TLBR assigns PageMask from its EntryLo1 helper;
do not import that p-code as a semantic reference. VF component register
declarations also deserve a separate layout audit.

Run `python tools/compare_ghidra_cop.py` for the retained comparison
or add `--sources /path/to/data/languages` to reproduce it from
the exact source blobs. No SLEIGH bodies are copied.

## MMIO address comparison

The pinned [MMIO label file](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/mmio.sinc)
contains 173 single-register declarations. 165 addresses occur in our
inventory, eight are peer-only, and 28 reference addresses are not
labelled by this file. Peer-only addresses are review candidates, not
new register definitions.

| Address | Ghidra label |
| --- | --- |
| `0x100038e0` | REG_VIF0_TOP |
| `0x10003ca0` | REG_VIF1_BASE |
| `0x1000b030` | REG_DMAC_3_IPU_FROM_TADR |
| `0x1000c030` | REG_DMAC_5_SIF0_TADR |
| `0x1000c830` | REG_DMAC_7_SIF2_TADR |
| `0x1000d030` | REG_DMAC_8_SPR_FROM_TADR |
| `0x1000f430` | REG_MCH_RICM |
| `0x1000f440` | REG_MCH_DRD |

The file declares VIF0/VIF1 FIFO storage as eight bytes but GIF/IPU
FIFO storage as sixteen bytes. Its own comments qualify some sizes.
Do not infer physical bus transaction width, FIFO access policy,
writable masks or register existence from SLEIGH storage labels.
The MCH labels, VIF entries and DMA TADR differences require independent
source comparison. Run `python tools/compare_ghidra_mmio.py` (optionally
`--source` with the pinned local file) to reproduce the comparison.

### Follow-up MMIO resolution

The SDK's A_EE_VIF1_BASE constant at line 71 was omitted during our
initial inventory generation. Restored it, increasing SDK-scoped
observations to 194 and the Ghidra intersection to 166/173. An exact
address comparison against the pinned SDK's literal A_EE definitions
finds no additional missing distinct addresses. The remaining seven
labels have explicitly classified evidence in
[data/comparisons/ghidra-mmio-review.json](../../data/comparisons/ghidra-mmio-review.json).
VIF0 TOP has peer label evidence but conflicting unit scope. Four DMA
TADR labels lack both SDK and PCSX2 named channel entries; generic
DMA channel storage is insufficient. MCH RICM/DRD have PCSX2 handler
evidence but are outside the SDK inventory; PS2Tek's map swaps the
names relative to its own initialization pseudocode. No access policy
or hardware availability is inferred. PCSX2's VIF0 FIFO backing clears
two 64-bit halves; Ghidra's storage declarations are not bus widths.

## COP0 and VU register-storage comparison

[Retained observations](../../data/comparisons/ghidra-registers.json)
compare all 32 COP0 slots, all 32 VU control slots, 32 VF aliases and
ACC. Ghidra uses architectural-looking COP0 names BadPAddr at 23
and Debug at 24; PCSX2's CP0 storage union instead names these Debug
and DEPC. The existing reference explicitly classifies those names as
peer storage labels. Do not silently reinterpret the union as an EE
architectural map. PS2Tek's COP0 list agrees with the Ghidra naming
of these two slots; primary/console verification is still needed.

Ghidra's COP2 operand register file at 0x4000 names vi0–vi15
and vc0–vc15, while its separately declared 0x4300 block uses
control-specific names; their offsets are distinct in Ghidra's
register space. These offsets are not architectural register addresses.
The source declares each VF alias from low to high storage as w,y,z,x
where PCSX2's VECTOR union lays out x,y,z,w. ACC in Ghidra uses w,z,y,x.
Record this as storage-layout disagreement, not proven hardware lane
semantics or a working p-code equivalence.

The pinned own runtime's COP2 control handling returns 0x2e30
at index 19, zero at 23, and uses mask 0xc0c at 24. PCSX2 calls 19
and 24 dependency flags unrelated to the VI registers; Ghidra's
separate control declaration names 24 vf0_flag. Keep runtime readback
observations separate from dependency-analysis metadata. P at 23
is a micro-mode observation in PCSX2, not exposed COP2 macro support.

Run `python tools/compare_ghidra_registers.py` or pass
`--sources` pointing to the exact pinned language files. No
architectural register names or writable masks changed in this batch.
