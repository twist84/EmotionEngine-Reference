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
