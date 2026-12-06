# COP2 / VU0 macro-mode: initial audit

Evidence class: source-inspected (2026-12-06). This is an encoding-set comparison, not a hardware or IDA runtime validation.

## Encoding coverage

The original [plugin](https://github.com/oct0xor/ida-emotionengine/blob/baadfaa6908b2b7981240af9e6f0ba19ce023427/ida-emotionengine.py) lists 118 unique macro instruction encodings. The [Goatman13 fork](https://github.com/Goatman13/ida-emotionengine/blob/659b0d8ce0d44244ace9bf6debf57c0069f089a2/ida-emotionengine.py) lists 120, adding VCALLMS (function 0x38) and VCALLMSR (0x39).

Our [decoder regression](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/tests/decoder/decoder_test.cpp) defines 120 macro leaf encodings, excluding SPECIAL2 dispatch selectors as distinct leaves. All 118 original entries match the legal-encoding set used by that test. This does not validate operand semantics or prove the hardware has no additional encodings. Verify the fork's entire table independently before treating it as an oracle.

SPECIAL2 index is formed from the five-bit sa field and low two function bits. The main decoder distinguishes transfers, BC2, and macro mode. Transfer interlock bits, reserved encodings and microprogram launch instructions warrant separate tests.

## Formatting and semantic gaps

- Our decoder names many macro operations generically; the disassembler should render exact mnemonics, VF/VI operands, destination masks, broadcasts, ACC and scalar registers.
- The fork adds explicit pre-decrement/post-increment display, control register names, microprogram launch operands, ordinary flow references, and COP0/CACHE formatting.
- Both inspected plugins extract VIADDI's immediate as unsigned; our runtime sign-extends its five-bit immediate. Add an independent signed-immediate regression.
- Review BC0 positive-offset scaling (fork masks scaled displacement to 16 bits), branch-likely annulment, and signed CACHE displacement. These are candidate defects, not executed test results.
- VCALLMS uses a microinstruction address unit; distinguish its encoded immediate from the byte address in VU memory. VCALLMSR is register-directed.
- Keep macro mode, micro mode, GPR transfers and VU control-register accesses distinct. Do not infer timing or arithmetic accuracy from disassembly.

## Implementation references

- [Decoder detail](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/include/ee/ee_decoder_detail.h)
- [Disassembler](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/ee/opcode_tables.cpp)
- [VU0 runtime](https://github.com/twist84/R5900-LLVM-IR/blob/5493a60a04d8483de0f90c64d47806e4b40bc755/src/runtime/ee_vu0.cpp)

## Next work

Produce original, specification-backed machine-readable encoding records; exhaustively test selector fields and operand formatting; link existing arithmetic and interlock evidence without importing unlicensed plugin source.

## Full fork cross-check

The pinned PCSX2 selector inventory contains 55 SPECIAL1 leaves and 65 SPECIAL2 leaves. Rechecking all 120 fork entries against those leaves produced zero missing and zero extra encodings. One label differs: SPECIAL2 index 31 is named vclipw by PCSX2 and vclip by the fork. The [mask/value observations](../../data/isa/cop2-macro.json) contain 120 non-overlapping selector patterns; they deliberately do not assert complete operand-field legality.
