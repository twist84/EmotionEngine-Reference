# J7 — Additional assembler and format comparisons

Exact pins are in [J1 inventory](phase-j-source-audit.md). These are executable-format and encoding comparisons, not architectural execution evidence.

- [naken_asm documentation](https://github.com/mikeakohn/naken_asm/blob/247c23706909f09bac77c587780b8a826bbda27c/docs/Playstation_2.md) blob `1e6cbc2f559173f4d032a194bb1319023d212fea` reports EE and VU support. [Assembly CLI](https://github.com/mikeakohn/naken_asm/blob/247c23706909f09bac77c587780b8a826bbda27c/docs/assembling.md) blob `d93bf8d73e489d383d59fee35c42d5c058afa568` permits explicit binary output.
- [ps2build/tools README](https://github.com/ps2build/tools/blob/db8a599daf1d6e0af908bc1c1a42ab3fbc59306c/README.md) blob `0aee20e19b398d9887083ec8a41d05c96aa89b38` credits PS2SDK; DVP assembler writes ET_REL, srxfixup handles executable fixups. [CLI root](https://github.com/ps2build/tools/blob/db8a599daf1d6e0af908bc1c1a42ab3fbc59306c/internal/dvpas/cli/root.go) specifies positional source and required output. Go 1.26.5 in pinned go.mod. Distinct from earlier ps2build/vcl tool pin; shared lineage not an independent architectural vote.

Optional workflow builds both exact sources separately, then assembles three original four-pair inputs with matched mnemonics and tool-specific directives. The independent expected words use known upper register fields, destination masks and explicit lower opcode/immediate/branch fields. The adapter checks raw bytes of naken output and bounds-checks the unique ELF32 .vutext section of ps2build output, retaining metadata, raw source, objects, diagnostics and hashes. No emitted VU program is executed; no runtime placement or ELF equivalence inferred. [48031638982](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48031638982) passed. Artifact 16153963882 (5929 bytes), SHA-256 `c17398908b72fe42ae4e7953ac2e09511918e065093682833fb39854204bb5f3`, downloaded and CRC/digest verified. All six source/output digests and independently parsed ELF section bounds checked. All 24 pairs (48 raw 32-bit words) matched independently calculated expected words. Three DVP objects ET_REL, EM_MIPS, flags 0x20920024, .vutext offset 56, size 32, alignment 8. Reported executable digests: naken `bf5d4b1019622d9c5d67e336987e3f185c1786a2037a75773bd67dfc14c0c455`, dvp-as `c8ab7d16d014aaab34d6cd7395ca52c5c394d4fb666377cf6ee2b1aa50dd8104` (executables not archived). Next extend VU0/unit-specific legality, malformed operands, symbols/relocations, and srxfixup object controls.

## J7.2 — Native CLI and malformed operand controls

The optional assembler workflow now builds the existing native ee-elf and ee-disasm targets and checks every real output against independent ELF section bounds, raw words, section-relative PCs and interchange version. Native JSONL is retained alongside the source/object/binary artifacts. Five original malformed inputs (out-of-range VF, out-of-range VI, missing operand, undefined branch label, unknown mnemonic) run through both exact peers; exit status and residual file size are recorded as observations rather than silently treating a partially emitted file as valid. No change to native CLI. Fresh CI passed; see bounded acceptance below.

### J7.2 bounded acceptance

[48033250102](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48033250102) at a95e7a1 passed. Artifact 16156250310 (22594 bytes), SHA-256 `28179293a4cd355c85637c8afff89a4d335ba0b9d8770bbe8bb35d1d7fd1a129`; downloaded, digest and ZIP CRC checked. Separately recalculated all 24 valid pairs from field formulas, checked all six input/output hashes, independently parsed .vutext extents and compared native decoded raw words/PCs/version and ELF type/machine/flags/section offset/size/alignment. All ten malformed input hashes, output existence and sizes checked; seven rejected, three accepted.

| Input | naken_asm | ps2build/dvp-as |
| --- | --- | --- |
| add.xy vf32, vf01, vf02 | Accepted; upper 0x01820828, lower 0x8000033C | Rejected |
| iaddiu vi16, vi00, 1 | Accepted; lower 0x10100001, upper 0x000002FF | Accepted; same raw pair |
| Missing operand | Rejected | Rejected (empty object file) |
| Undefined label | Rejected | Rejected (empty object file) |
| Unknown mnemonic | Rejected | Rejected (empty object file) |

naken [asm/ps2_ee_vu.cpp](https://github.com/mikeakohn/naken_asm/blob/247c23706909f09bac77c587780b8a826bbda27c/asm/ps2_ee_vu.cpp) blob `b3f5ec70f0f2df261f2840bff03842ab57c65ac4`, lines 61–114, parses a decimal register number without a range check in this helper; emitted VF32 destination spills beyond the destination field, yielding fd=0. ps2build [encode/vu.go](https://github.com/ps2build/tools/blob/db8a599daf1d6e0af908bc1c1a42ab3fbc59306c/internal/dvpas/encode/vu.go) blob `57cff8e2104661021feef50df7c64c81a609cdb7`, parseIReg accepts 0–31, parseVFReg limits 0–31. Ordinary VI range is documented as 0–15 (see [primary VU encoding audit](../isa/vu-encoding-audit.md)); noncanonical fifth-bit physical behavior remains unknown. These are assembler input-policy observations, not new hardware or execution conclusions. The valid-output gate does not count malformed acceptance as a valid match.

## J7.3 — SRX source screen

Pinned ps2build/tool source observations only, actual conversion still pending:

- [CLI root](https://github.com/ps2build/tools/blob/db8a599daf1d6e0af908bc1c1a42ab3fbc59306c/internal/srxfixup/cli/root.go), blob `0d56e1e38c2330139c933bb2f7801ecd8cde6ae1`, lines 16–40, 56–80, 86–135: executable basename controls strip mode; EE selection needs both R5900 machine and MIPS3 architecture flags; distinct relocatable, stripped and fixed-location outputs. Do not infer identical layout or entry semantics across the variants.
- [convert.go](https://github.com/ps2build/tools/blob/db8a599daf1d6e0af908bc1c1a42ab3fbc59306c/internal/srxfixup/convert/convert.go), blob `2c7a058d3ea30e9f94bd69ef4751220169ddb3ea`, lines 14–63, 65–96: inserts target-specific module information, reorders sections, lays out memory, resolves symbols, rebuilds relocations, chooses entry and fills module metadata. Missing entry handling differs by target.
- [reloc.go](https://github.com/ps2build/tools/blob/db8a599daf1d6e0af908bc1c1a42ab3fbc59306c/internal/srxfixup/convert/reloc.go), blob `06ee514a29a31a7ea29f6aa3c96b7721afc0577a`, lines 10–33, 35–66, 76–100: out-of-range 32-bit debug reads/writes use zero/drop policy; HI/LO pairing scans by symbol identity, and nonadjacent/standalone LO or Sony relocation types select version-2 policy. Need ordinary/relocated/stripped output comparison and malformed file-backed extent controls before acceptance.
- [elf/read.go](https://github.com/ps2build/tools/blob/db8a599daf1d6e0af908bc1c1a42ab3fbc59306c/internal/srxfixup/elf/read.go), blob `68d1a7bbf3d2885aebb038406b0a6a314b63cc43`, lines 21–38, 40–74, 76–95: validates ELF class/data/machine and header strides, but header-offset slicing and section-link indexing are not range-guarded in the shown code. Keep as a source-level concern; next use tiny original malformed offsets/links and record diagnostic versus panic separately. No upstream report or claim of exploitability.

### J7.3 executable fixture batch

Original ELF32/MIPS relocatable input contains two text symbols, a data word with R_MIPS_32 against the second symbol plus nonzero addend, unchanged surrounding data and NOBITS. Both EE and IOP flags are tested in relocatable, stripped and fixed-location output modes. Compare the raw pointer against the output text address plus 12; require preserved code/data, expected type, entry and module section, retained relocation in relocatable outputs, removal in fixed output, and existing native ELF JSONL header agreement. Four tiny malformed files record exit and panic separately. Raw inputs, outputs, diagnostics and native JSONL retained. CI pending; no actual module loading.

Initial [48034407158](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48034407158) built both tools, but all six positive invocations hit the converter's deliberate zero-text symbol guard, not a relocation failure. Original fixture intentionally has start at section offset zero and no export table; retry with documented --allow-zero-text option, leaving object bytes and expectations unchanged. Artifact 16156461516, SHA-256 `1fd993f4331a3f7cef22bed7b34667e6b26fae20cf875658658293a10f33f876`, downloaded digest/ZIP CRC verified. Three malformed files caused Go runtime panics (bad section-table offset, symbol-table link, relocation info); wrong machine rejected normally. No output files emitted. Positive comparison passed on corrected retry; see below.

### J7.3 bounded SRX acceptance

Corrected [48034801552](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48034801552) at 449c2a8 passed six conversions. Artifact 16155704397 (17712 bytes), SHA-256 `97283affb6f5873732aaaafc6e031196f7a2e0228c099bbbb43fd994cb83ca01`; downloaded digest and CRC verified. All six input/output SHA-256 values checked; independent ELF section table walk verified emitted text bytes and unaffected data against original object, pointer=output text address+12, entry and relocation-section presence/removal, and native JSONL type/entry/version. Reported executable SHA-256 `a81721a80e570f2644b55df9b5fd52349e76ae57d5e0e8c01f6b8df6c850f743` (binary not archived).

| Target/output | e_type | Entry | Data VA | Relocated pointer | Bytes |
| --- | --- | --- | --- | --- | --- | ---: |
| IOP relocatable | 0xFF80 | 0 | 0x10 | 0xC | 905 |
| IOP stripped | 0xFF80 | 0 | 0x10 | 0xC | 625 |
| IOP fixed | 2 | 0x10000 | 0x10010 | 0x1000C | 845 |
| EE relocatable | 0xFF91 | 0 | 0x30 | 0xC | 1049 |
| EE stripped | 0xFF91 | 0 | 0x30 | 0xC | 769 |
| EE fixed | 2 | 0x10000 | 0x10030 | 0x1000C | 989 |

All four relocatable/stripped files retain an 8-byte .rel.data record; both fixed files have no SHT_REL sections. Four malformed inputs again produce three runtime panics and one clean rejection, no output. Original fixture and expectations unchanged from initial guard rejection. This is one R_MIPS_32 relocation with a nonzero addend per target and three output modes, not complete SRX format coverage, runtime loadability or Sony chain correctness. Next extend paired HI/LO, MHI16/ADDEND chains and unit-specific VU assembler controls.

### J7.4 — Original paired and chained relocation controls

Twelve additional conversions exercise single HI16/LO16, two consecutive HI16 records with common LO16, and reversed HI16 order, independently for EE and IOP and relocatable/fixed outputs. Nonzero signed low addend crosses the high-half carry boundary when combined with the target symbol. Compare ordinary relocation coordinates, Sony MHI16/ADDEND raw records and signed word-step link values separately; fixed outputs must resolve both high words and the low word, preserve unaffected words and remove relocations. No runtime loader or hardware claim. CI passed.

[48035658951](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48035658951) at e98144a passed all six baseline and twelve new conversions. Artifact 16156831621 (30802 bytes), SHA-256 `2cc06fbcce7def7fbbd954c79828b2c9d9ee9d9aa4af8556d21f25bb93052e72`, downloaded and CRC/digest checked. Independently walked the raw ELF section tables, checked all twelve source/output hashes, recomputed all 48 output words from original object words and signed carry, and verified each raw relocation record. Both targets: ordinary relocatable high immediate 1 and low 0x8000; fixed high 2 and low 0x8000; forward chain links +1,0; reverse chain links -1,0. Sony raw type 250 at first high-word VA, type 251 with addend 0x8000 (not a patch VA), type 6 at low-word VA. IOP data VA 0x10, EE 0x30 before fixed placement. Both fixed chains produce high immediate 2 in both words and remove .rel.data. No general relocation or runtime-loader correctness claim.

### J7.5 — VU unit-specific assembly controls

Seven original lower words (XGKICK, XTOP, XITOP, WAITP, MFP, ESUM, NOP) compared across explicit naken VU0/VU1 modes and unit-unspecified ps2build DVP. Native primary audit independently classifies availability in both units and E-delay restriction for XGKICK/XTOP/XITOP. Accepted bytes must match expected field values; VU0 acceptance/rejection is an explicit observation, never proof of architectural legality. DVP mode has no explicit unit selection in this test. CI passed.

[48037490415](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48037490415) at d2b6f69 passed. Artifact 16155964964 (43024 bytes), SHA-256 `979771780ff01c12bb3efb3ffbfe9bfb764d907016cb60cf41399b00c9919325`; downloaded, digest/CRC checked. All 21 source hashes, 17 accepted output hashes, actual 34 words (raw binary or independently extracted ELF .vutext), and 14 native primary rows independently verified. Four explicit VU0 invocations reject. Existing baseline assembler controls also passed.

| Lower mnemonic | Primary VU0 available | naken VU0 | naken VU1 | DVP unspecified unit |
| --- | --- | --- | --- | --- |
| XGKICK | No | Reject | Accept | Accept |
| XTOP | No | Reject | Accept | Accept |
| XITOP | Yes | Reject | Accept | Accept |
| WAITP | No | Accept | Accept | Accept |
| MFP | No | Accept | Accept | Accept |
| ESUM | No | Reject | Accept | Accept |
| NOP | Yes | Accept | Accept | Accept |

Primary availability per [VU encoding audit](../isa/vu-encoding-audit.md), EE-VU pp.20,37–38,197; XGKICK/XTOP/XITOP prohibited in E-delay per p.54. Native audit preserves separate unit and E-delay constraints. Pinned naken [table/ps2_ee_vu.cpp](https://github.com/mikeakohn/naken_asm/blob/247c23706909f09bac77c587780b8a826bbda27c/table/ps2_ee_vu.cpp), blob `39015846a9202fcf411cbcf84b833c647f0e9e75`, flags XITOP VU1-only, while MFP and WAITP lack that flag. These three explicit-unit input-policy differences are scoped source and executable observations, not physical trapping or runtime legality findings. The DVP invocations have no specified VU unit, so their acceptance is not a VU0 policy discrepancy.
