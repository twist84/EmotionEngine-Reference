# Machine-readable observations

These JSON files record architecture facts observed in pinned implementation sources, not executable source code. They are provisional comparison inventories, not a normative ISA specification. Null means unknown in the source, not proven reserved.

- R5900: 19 tables, 928 slots.
- VU: 11 tables, 512 slots.
- MMIO: 194 named address observations.
- VIF: 20 named command codes plus UNPACK family.

Slots are not unique instructions: dispatch selectors, aliases and unknowns are included. Shared VU tables do not imply identical VU0/VU1 availability. Access widths, reset values, operand constraints and semantics need independent verification.

Extraction omissions: none from the selected tables. Do not generate production code from these observations alone.

## Additional inventories

- [COP2 macro selector masks](isa/cop2-macro.json): 120 leaves, pairwise non-overlap checked; source names and selector semantics only.
- [Sony/MIPS ELF constants](formats/elf-values.json): 13 field-qualified values. Identical values in different ELF fields are not interchangeable.

## Validation

Run `python tools/validate_reference.py` from the repository root. It checks the internal JSON structure, table slots, distinct names, VIF command values, selector-mask overlap and field-qualified ELF values. It does not prove source fidelity, operand validity or hardware behaviour.

## Operand and layout observations

- [COP2 operands](isa/cop2-operands.json): 120 selector-associated operand descriptions and effect hints, not exhaustive dependencies.
- [VU register indices](isa/vu-registers.json): known integer/control names, unspecified widths left null.
- [Hardware bitfields](hardware/bitfields.json): 19 non-overlapping field layouts.
- [ELF layouts](formats/elf-layouts.json): 8 fixed prefixes with variable-name offsets where applicable.

The validation workflow runs only the standard-library Python validator, with no LLVM, SDK, emulator or third-party Python dependencies. Pushes and pull requests that change data or validation code run the check; documentation-only commits do not trigger it. The gate checks structure and a small directed operand regression set, not architectural accuracy.

## Leaf selector observations

- [R5900 non-macro leaves](isa/r5900-leaves.json): 267 patterns, excluding COP2 macro leaves already stored separately.
- [VU micro leaves](isa/vu-micro-leaves.json): 164 patterns (95 upper, 69 lower). Upper and lower masks are checked in separate word domains. Upper I-bit literal selection must occur before lower opcode interpretation.

Both datasets carry provisional operand descriptions and effect hints. They do not establish exact reserved operand fields, register write widths, per-unit instruction legality or timing. Treat all records as reviewable, even when no specific review flag is set.

Run `python tools/test_selectors.py` for 20 directed synthetic examples covering scalar, MMI, COP0/1/2 and upper/lower micro selectors. The examples establish expected name selection from the current provisional masks, not architectural execution or complete operand legality.

## Support constraints and coprocessor state

- [Pinned R5900 support constraints](isa/r5900-support-constraints.json): 71 explicit rule records, including register field checks, performance aliases and COP2 interlock. These describe the pinned recompiler, not a complete architecture legality specification.
- [Coprocessor registers](isa/coprocessor-registers.json): 32 COP0 slots, eight selected COP0/COP1 bitfield layouts.
- [Performance events](isa/cop0-performance-events.json): 64 counter-qualified selector entries.
- [Level 1 exceptions](isa/cop0-exceptions.json): 14 identities and three vector classes, not a full exception model.

## Writeback, lanes and timing

- [GPR writeback observations](isa/r5900-writeback.json): 128 selected instruction records, with preserved upper bits explicit.
- [MMI lane operations](isa/mmi-lanes.json): 61 operations, including explicit permutation maps.
- [EE timing candidates](isa/r5900-timing-candidates.json): ten inherited manual-cache-hit categories.
- [VU dependency observations](isa/vu-dependency-observations.json): 13 scoped model rules.

These are partial source-derived descriptions, not hardware measurements or a complete semantic oracle.

## Packed accumulators and relocation types

- [Packed HI/LO](isa/mmi-hilo.json): 19 instruction descriptions, with scoped evidence from 320 existing hardware-recorded vectors.
- [MIPS/Sony relocation identifiers](formats/mips-relocations.json): 23 SDK identifiers, including two Sony extensions unsupported by the pinned module loader.

Run `python tools/test_reference_cases.py` for directed synthetic lane and relocation examples. These are reference-model regressions, not production-loader tests or new hardware measurements.

## Device stream metadata

- [VIF UNPACK](hardware/vif-unpack.json): 16 selector slots, 13 defined formats in the peer table.
- [DMA source chains](hardware/dma-chain.json): eight tag IDs and ten channels.
- [GIF packet types](hardware/gif-packets.json): four packet formats.
- [MMIO access observations](hardware/mmio-access-observations.json): 29 runtime write policies.

Run `python tools/test_device_cases.py` for synthetic packet-size, chain-address and register-mask examples. These are metadata/model regressions, not production device tests.

## Additional device metadata

- [IPU](hardware/ipu.json): ten command identities, seven layouts.
- [SIF](hardware/sif.json): four mailbox identities, eight software command IDs and command header layout.
- [EE timers](hardware/ee-timers.json): four counter blocks and mode fields.
- [GS registers](hardware/gs-registers.json): 68 A+D names including aliases, 19 privileged addresses, 46 selected SDK packing layouts and 14 peer PSM IDs.

## Historical test corpus index

- [Pinned ps2autotests inventory](validation/ps2autotests-index.json): 78 expected-output entries, paired with existing source and executable paths and Git blob identities. Metadata only, not an imported or newly run suite. The structural validator checks path relationships, targets, uniqueness and hash syntax; it does not download or execute upstream artifacts.

- [Test disposition map](validation/ps2autotests-coverage.json): all 78 indexed tests assigned explicit scope and limit; 47 architectural/device/interrupt/memory scopes reviewed, 31 IOP or EE thread-service cases deferred by domain. Run `python tools/verify_historical.py --self-test` for original synthetic checker fixtures, or `python tools/verify_historical.py PATH_TO_PINNED_CHECKOUT` to verify blob identities and reevaluate 1273 selected historical values (1272 expected matches and one explicitly tracked RSQRT candidate discrepancy). No network or third-party dependency.

The [I8 historical integer reconciliation](../docs/validation/phase-i8-acceptance.md) separately uses 816 result/readback rows from three of the existing 78 indexed transcripts. The exact pinned source and transcript checks and native grouping run in the standalone Linux and Windows workflows; no corpus pin change, newly captured console result or redistributed upstream transcript.
