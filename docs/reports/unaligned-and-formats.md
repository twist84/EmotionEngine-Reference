# Unaligned analysis and format discrepancy reports

Local, source-pinned review packets, prepared 2026-12-06.
No external issue or PR submitted. Generate original minimal test files:

```sh
python tools/discrepancy_fixtures.py --output local-fixtures
python tools/discrepancy_fixtures.py --elf-tool /path/to/ee-elf --hw-tool /path/to/ee-hw
ctest --test-dir build -C Release -R "reference_analysis|reference_vutrace|reference_elf" --output-on-failure
```

The native verification does not run Ghidra, vutrace or IDA themselves.

## EE-020 — Conservative unaligned-pair recognition

**Target:** Ghidra Emotion Engine: Reloaded, revision
`4c787f8adcfa426031bd892c76ffc68368d3894e`.

**Source:** [MipsR5900PreAnalyzer.java, candidate opcodes](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/MipsR5900PreAnalyzer.java#L134-L143)
and [pair predicate](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/blob/4c787f8adcfa426031bd892c76ffc68368d3894e/src/main/java/ghidra/emotionengine/MipsR5900PreAnalyzer.java#L384-L420).
The predicate checks a mnemonic prefix, absolute displacement
difference and base/destination register matching. It does not
explicitly enforce opposite left/right sides or directional offsets.
The search also has move and flow handling, so predicate acceptance
alone is not proof of a full analyzer false positive.

**Synthetic cases:** interpret the following as little-endian words
in one caller-established straight-line block with r4 as base and
r5 as destination.

| Case | Words | Expected reference candidate |
| --- | --- | --- |
| LWL + LWR, correct direction | 88850003 98850000 | accept |
| LWL + LWL | 88850003 88850000 | reject |
| LWL + LWR, reversed offsets | 88850000 98850003 | reject |
| Base changed between halves | 88850003 24840001 98850000 | reject |

The first three cases have the same absolute displacement difference
and same base/destination registers. The source predicate can
therefore accept the second and third if reached by its caller.
The fourth requires actual flow/clobber analysis. Native
`tests/analysis.cpp` checks these patterns, opposite-side stores,
mixed access kinds and base-as-destination clobber; CTest name
`reference_analysis`. To reproduce upstream, load the binary files
at an aligned address, disassemble both halves, run the analyzer,
and inspect pair-context flags and generated p-code, not just the
disassembly listing.

**Recommendation:** require same access kind/width, complementary
left/right sides, direction-specific little-endian displacement,
stable effective address and register values across the interval,
and proven compatible control-flow/delay-slot conditions. Preserve
separate accesses, exception ordering and partial write semantics
unless fusion safety is independently established. The reference
uses a deliberately conservative NOP-only gap rule; it is not a
proof that all other gaps are invalid. Source-inspected predicate
weakness and synthetic native regressions, not a reproduced Ghidra
decompilation failure.

## EE-016 — VUTR final valid memory word

**Target:** vutrace revision
`2a4125abd64bbbe7d6a84c85637c9c2f78fe435b`.

**Source:** [reader memory-patch case](https://github.com/chaoticgd/vutrace/blob/2a4125abd64bbbe7d6a84c85637c9c2f78fe435b/vutrace.cpp#L878-L890);
[producer memory-difference loop](https://github.com/chaoticgd/vutrace/blob/2a4125abd64bbbe7d6a84c85637c9c2f78fe435b/pcsx2_e5bc1defa293524aa1da9cfbc568d5f986884801.patch#L433-L448).
The writer walks the complete 16 KiB memory range in four-byte
increments, including 0x3ffc. The reader's strict less-than check
against memory size minus four excludes that word.

**Synthetic reproduction:** generate VUTR v3 files with full zeroed
register/data/code initialization, an initial push, one four-byte
memory patch containing bytes 01 02 03 04, and a second push.

| Patch address | Pinned reader predicate | Complete range check |
| --- | --- | --- |
| 0x3ff8 | accepts | accepts |
| 0x3ffc | rejects | accepts |
| 0x3ffd | rejects | rejects |

Open memory-3ffc.vutr in a build of the pinned viewer. The source
predicts the memory-patch address error, not an EOF or bad-PC error.
The native reader accepts it and verifies the final byte in
`tests/vutrace.cpp` (`reference_vutrace`). The generated malformed
control must fail. The fixture generator also exercises actual
JSON CLI output. No proprietary trace is required.

**Correction:** allow the inclusive final valid start address
(memory size minus patch width), or check the complete range
without overflow. Retain the rejection for any patch that crosses
the end. Do not add an alignment restriction without format
evidence. This is a writer/reader format-boundary discrepancy,
not a hardware or retirement-semantics finding.

## EE-002 — Sony ELF type coverage in IDA SDK

**Target:** public IDA SDK revision
`04c0a982c80fd08388e7a3c26ff711fc1c38344d`.

**Source:** [MIPS ELF enum and program types](https://github.com/HexRaysSA/ida-sdk/blob/04c0a982c80fd08388e7a3c26ff711fc1c38344d/src/ldr/elf/elfr_mips.h#L230-L241),
[section types](https://github.com/HexRaysSA/ida-sdk/blob/04c0a982c80fd08388e7a3c26ff711fc1c38344d/src/ldr/elf/elfr_mips.h#L348-L352).
Comparison: PS2SDK revision
`50896537637a35f7df44585803bbbc5026e65b23`,
[SRX e_type definitions](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxfixup_internal.h#L511-L514)
and [generator selection](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c#L1511-L1515),
[IOP promotion](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c#L1560-L1573).

| e_type | PS2SDK definition | Public IDA enum |
| --- | --- | --- |
| 0xff80 | IOP relocatable | ET_IRX present |
| 0xff81 | IOP relocatable variant 2 | absent |
| 0xff90 | EE relocatable | absent |
| 0xff91 | EE relocatable variant 2 | absent |

Both IOP and EE module program types already exist in the SDK.
The header also lists the IOP module section and DVP overlay types;
do not conflate e_type, p_type, sh_type or relocation selectors.
The SRX generator emits 0xff91 for EE and may promote IOP
0xff80 to 0xff81. Definition of 0xff90 is not proof that current
SRX tooling emits it.

**Synthetic reproduction:** generate four 52-byte ELF32 little-endian
EM_MIPS header-only files, differing only at e_type offset 16.
The reference JSON inspector recognizes all four distinct kinds.
These fixtures test metadata identification only; they are not
valid loadable IRX/ERX modules and should not be used to claim
loader rejection. A complete synthetic module with relevant
program/section headers and scoped relocations is needed to test
a supported IDA loader. The native ELF and Sony-chain tests
cover independent reference parsing, not IDA behaviour.

**Recommendation:** consider additive public constants for the
missing Sony types, after reviewing naming conventions and
existing loader paths. Do not assert that the commercial loader
lacks support based on enum omission; do not treat all Sony
variants as ordinary ELF relocations. No unconditional loader
or relocation-semantic patch is justified. The pinned SDK
contribution policy does not accept external PRs at present;
a future issue report requires owner approval.
