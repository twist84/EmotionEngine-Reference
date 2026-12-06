# Research roadmap

This roadmap is independent of the runtime migration. Do not replace production logic merely because another implementation differs.

| Stage | Work | Acceptance |
| --- | --- | --- |
| R0 | Source catalogue and evidence schema | Pinned source references, explicit rights and claim status |
| R1 | R5900 ISA and COP0/1/2 inventories | Encoding maps, operand types, reserved encodings, exhaustive selector tests |
| R2 | VU0/VU1 micro-mode ISA | Upper/lower decode, control bits, branch and address units, VU-specific availability |
| R3 | ELF/IRX/ERX and DVP formats | Field layouts, GP, relocations, synthetic valid/malformed samples |
| R4 | EE hardware interfaces | Register maps, masks, access widths, DMA/VIF/GIF/IPU/SIF/IRQ semantics |
| R5 | Behavioural evidence | Existing hardware tests indexed, independent differential fixtures, limitations |
| R6 | Static analysis | CFG, jump tables, function pointers, shared ownership and VU upload discovery |
| R7 | Consumer interfaces | Versioned data and optional generated C++/JSON/IDA adapters; no mandatory IDA dependency |

## Initial priority

Start with COP2 encoding metadata and MIPS ELF format facts, then use the existing VIF parser and VU execution evidence to design static microprogram discovery.

For VU discovery, compare DVP sections (if present), VIF MPG packets, DMA chain traversal, runtime upload records and code hashes. Keep VU0/VU1 address spaces distinct; model writes, overwrite order, wrap and program identity. File offsets and micro-memory addresses are not interchangeable. Dynamic uploads remain supported and static candidates require validation.

For function discovery, index the [existing overhaul](https://github.com/twist84/MIPS-To-LLVM-IR-To-C/blob/62b273f900c841460d09d9957284ef0d2cf19728/docs/ee-discovery-overhaul.md). Preserve ownership, delay slots, real runtime targets and fallback. Record accepted and rejected patterns without publishing retail executable contents.

## Non-goals for the foundation

No source copying, emulator rewrite, production dependency, licence selection, game-specific patch catalogue or upstream submission. No claim of complete hardware accuracy.

## Consolidation checkpoint (2026-12-06)

R0 foundation and provenance established. R1/R2 source-observation selector inventories are present; primary-spec verification and semantics remain open. R3 Sony type constants and format audit recorded, exact module layouts/relocation corpus incomplete. R4 MMIO address and VIF command inventories recorded; fields, access semantics and hardware validation open. R5 historical evidence indexed, not rerun. R6 initial discovery requirements consolidated; no production integration. R7 versioned observation data only; no consumer dependency or normative code generation. See the [discrepancy ledger](discrepancies.md).

## Operand and layout checkpoint

R1 now includes 120 COP2 operand descriptions with effect hints; R2 includes 27 VI/control index labels; R3 includes eight serialized structure layouts; R4 includes 19 bitfield layouts (113 fields). All remain source observations; the next independent step is primary-spec validation, not code generation. Automated structural validation is defined separately from hardware tests.

## Leaf selector checkpoint

R1/R2 now have 267 non-macro R5900 and 164 VU micro leaf descriptions, in addition to 120 COP2 macro leaves. Pairwise mask checks and directed synthetic selectors guard these observations. The first two structural CI runs passed (47639820502 and 47640142168). Primary specification verification, full semantics and hardware access rules remain open.

## Writeback and dependency checkpoint

Added 128 selected GPR writeback records, 61 packed lane descriptions, ten offline EE timing categories and 13 VU model observations. HI/LO banks, complete operand dependencies, physical timing and primary-spec verification remain open. No production consumer changes.

## Device stream checkpoint

Added source-chain tags and channel identities, the VIF UNPACK selector/payload model, GIF packet formats and 29 MMIO write observations. Full hardware access semantics, stall/IRQ timing, VIF V3 fourth-component behaviour and remaining IPU/SIF/GS/timer coverage are outstanding. Standalone tools remain separate from production consumers.

## Standalone tooling checkpoint

The initial reference implementation now includes generated C++23 selectors
and operands, structured metadata, disassembly, ELF/IRX/ERX inspection,
device packet inspection, bounded flat DMA capture traversal and static
contiguous VIF MPG reconstruction. R7 has a relocatable CMake package,
independent consumer builds, versioned JSON disassembly, batch JSON Lines
and an optional read-only IDAPython bridge tested with synthetic byte
providers. These are reference tools, not production integrations.
R0–R7 research goals are not all complete: primary manuals and console
validation, reserved fields, VU timing/availability, ERX libraries and
DVP payloads, real module/stream verification, per-launch VU snapshots,
function ownership and dynamic discovery evidence remain open. No external
submissions or licence decisions have been made.

## Current implementation checkpoint

| Stage | Implemented and structurally tested | Outstanding evidence / work |
| --- | --- | --- |
| R0 | Pinned source catalogue, comparison datasets, discrepancy ledger | Primary-document rights and provenance audit |
| R1 | 267 R5900 and 120 COP2 leaves, typed operands, support rules, GPR/MMI/HI-LO metadata | Full semantics, reserved encodings, primary verification |
| R2 | 164 micro leaves, sparse MPG launch images, VUTR v3 reader, bounded VU flow | Runtime identity/launch confirmation, timing, unit-specific legality |
| R3 | ELF32, IRX library candidates, Sony chains, mdebug, DVP linked payloads and explicit placement | Real module/overlay corpus, ERX-specific formats and relocations |
| R4 | 194 SDK addresses, device packet/stream decoders, GS/IPU/SIF/timer metadata | Hardware access behaviour, ordering, timing, unresolved MMIO labels |
| R5 | Historical test evidence and synthetic parser/analysis tests | New independent hardware and semantic differential tests |
| R6 | ELF entry/symbol/call hints, CCC bundle, EE/VU bounded flow and GP candidates | Jump tables, dynamic evidence, shared ownership and complete CFG |
| R7 | Relocatable C++23 package, read-only IDA bridge, versioned disassembly/discovery JSON | Complete structured device/ELF interchange and live integration validation |

All implemented entries are scoped reference features, not completion
of the full stage or hardware correctness. Synthetic testing and
cross-platform CI are distinct from console measurements. Current
priority is structured hardware/ELF exchange and independently
reproducible discrepancy reports; no production dependency or external
submission is authorized by this checkpoint alone.
