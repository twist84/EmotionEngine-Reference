# Calling convention reference observations

## Scoped models

The pinned [Ghidra compiler model](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/data/languages/r5900.cspec)
and the generic [MIPS EABI description](https://github.com/chaoticgd/ccc/blob/359f25a77819099db4ee37ceccf584aeeccd93a5/docs/mirror/mips_eabi.txt)
agree on integer argument slots r4–r11, float slots f12–f19, and
eight-byte stack parameter alignment. The latter describes independent
integer and floating-point allocation, signed/unsigned extension,
aggregate passing/returns and soft-float alternatives. These rules
are not automatically a Sony EE ABI specification.

| Type | Ghidra EE model (bytes) | Generic EABI 32/64-bit mode (bytes) |
| --- | ---: | ---: |
| pointer | 4 | 4 / 8 |
| short | 2 | 2 / 2 |
| int | 4 | 4 / 4 |
| long | 8 | 4 / 8 |
| long long | 8 | 8 / 8 |
| float | 4 | 4 / 4 |
| double | 8 | 8 / 8 |
| long double | 16 | not specified |
| wchar | 2 | not specified |

Ghidra's default prototype models eight GPR argument slots up to eight
bytes each with sign extension, and eight four-byte floating slots.
Its return locations are v0/f0. The unaffected set is r16–r23,
r28–r30, and even f20–f30. VF1–VF31 are marked killed by call.
These are decompiler assumptions, not proven callee-save or aggregate
return rules. Its pointer/long combination is not either generic
EABI data model verbatim.

## Discovery and GP

The pinned [Ghidra analyzer](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/MipsR5900AddressAnalyzer.java)
uses loader/global symbols and discovered GP values as propagation
seeds. Record candidates from .reginfo, _gp/_GP and explicit LUI/ADDIU
setup separately. Do not assume one process-wide GP across modules,
conflicting observations, or unresolved control-flow merges.
Compiler ABI verification needs independently compiled fixtures
covering signed and unsigned args, mixed float/integer allocation,
64-bit args, aggregates, stack slots, varargs and return conventions.
No compiler behaviour or runtime calls were newly tested here.

CCC's [debug register mapper](https://github.com/chaoticgd/ccc/blob/359f25a77819099db4ee37ceccf584aeeccd93a5/src/ccc/registers.cpp)
maps DBX 0–31 to GPR and 38–69 to FPR; it rejects other indices in that
function. Debug numbering is not instruction encoding or COP0 slot
numbering. Keep it separate from architectural register metadata.
