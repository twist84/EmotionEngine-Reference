# Standalone C++23 interface, version 1

The JSON observations remain canonical. The generated header is a deterministic
projection, not an architectural specification. Consumers need only a C++23
compiler; no LLVM, IDA, emulator or runtime JSON parser is required.

## Identity and provenance

An identity is `domain:table:selector` (decimal selector), independent of table
ordering or display mnemonic. Domains are r5900, cop2_macro, vu_upper and vu_lower.
Source schema version 1 is required. The generator joins COP2 operands by
family, selector and mnemonic and validates identity and selector overlap,
including across the two EE domains. The source JSON paths returned by
instruction_source() lead to pinned source revisions. The zero-mask hints
come from data/isa/r5900-support-constraints.json.

The recognition status is not an architectural legality verdict. In particular,
recognized means only a matching source-inspected selector and no violation of
an exposed zero-mask hint. All 71 source-inspected support-rule records are now evaluated, including
alternative rules, additional masks, allowed field values and range restrictions.
The zero-mask field remains a partial summary. The observed_support() API
explicitly distinguishes no observed rule, matching rules and rule violations;
none of these statuses establish architectural legality. All hardware legality and execution semantics remain
unverified by this API. review_required preserves source review hints, not a
certification (COP2 records are all provisional).

Operand ranges are (least significant bit, width); a second range contributes
higher bits of a split field. VI fields are narrowed to four bits. Dynamic
component fields are separate from fixed broadcast labels. Immediate values
are in encoded units with source-described shift bias; effective_width is a
hint, not applied to raw values. Implicit registers have no bit field. Effect
hints are comma-separated observations, not complete dependency sets.

VU pairs use lower-then-upper memory order and preserve the raw words. Upper
bit 31 selects literal data. Control bits are returned raw; the API makes no
claim about execution availability or timing.

## Building and regenerating

```sh
python tools/generate_reference.py
python tools/generate_reference.py --check
python tools/generate_metadata.py
python tools/generate_metadata.py --check
python tools/generate_support.py
python tools/generate_support.py --check
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Include `<ee_reference/reference.hpp>`, or use CMake target
`ee_reference::ee_reference` via add_subdirectory. This initial interface is
header-only, with constexpr lookup and extraction. Tests check synthetic selector
and bit arithmetic invariants, not hardware execution.

See the current [roadmap](roadmap.md) and the later API sections for formatting, ABI, register and analysis coverage. No production recompiler integration is implied. Linux and Windows are active CI gates. Optional peer execution, sanitizer and coverage-guided fuzz workflows are Linux-only. See the [current handover](../CONTINUATION.md) and [validation ledger](validation/index.md) for verified platform and package-consumer outcomes.

## Additional metadata

Include `<ee_reference/metadata.hpp>` for 128 GPR writeback descriptions,
61 MMI lane records (including explicit lane permutations),
32 COP0 slots, 27 named VU control registers,
193 MMIO addresses, and 81 layouts containing
404 bitfields. Writeback and lane lookup is restricted to the R5900
domain. Layout identity is the source path relative to data/ plus its name,
which preserves distinct device namespaces. No writable masks or reset values
are inferred from layouts. The 128-bit field extractor accepts explicitly
ordered low and high words and returns an optional 64-bit value. Unnamed or
unestablished register widths are represented explicitly. No execution
semantics or timing are implied by metadata lookup.

The packed HI/LO records expose all 19 source observations, including lane
selection, bank ordering, PMFHL layouts, optional signedness/review information
and counts of existing hardware-recorded vectors. These are descriptions, not
an arithmetic implementation. Numeric GPR/FPR/VF/VI names, component
selection, raw destination masks and VU0/VU1 byte-address branch wrap are
available from the core header. The VU branch helper is source-inspected;
no new console test was performed.

## Initial standalone disassembly

The `ee-disasm` target accepts numeric EE words or lower/upper VU pairs:

```sh
ee-disasm --pc 0x1000 ee 0x1043ffff
ee-disasm --json vu1 0x12345678 0x800002ff
```

Include `<ee_reference/disassembly.hpp>` to use the rendering API directly.
The current renderer produces assembly-like, source-inspected operand text,
not an assembler round-trip guarantee. It preserves unknown and unsupported
words, literal lower words, source effect hints, destination masks, broadcast
components, address updates and immediate values. Direct targets are
calculated only when a byte PC is supplied. Numeric register names avoid ABI
aliases, control bits are returned raw, and source-described implicit scalar
control operands are shown separately. Some VU control operands, mnemonic
aliases, special immediate syntax and reserved-field checks still need
independent formatting/architectural review. The JSON output preserves raw
words and operand metadata for inspection. No execution or timing is implied.

## ELF32 inspection foundation

Include `<ee_reference/elf.hpp>` for a non-owning, read-only ELF32 MIPS
view. Input must remain alive and unchanged. Header and table bounds are
checked before construction; symbol/relocation/string/metadata contents are
checked on demand. The reader supports sectionless files, NOBITS without file
backing, ordinary REL/RELA, Sony IRX/ERX types, module metadata and MIPS
reginfo. Extended numbering is explicitly rejected rather than misparsed.
The raw relocation high bits are not treated as symbol indices for Sony
modules; MHI16 and ADDEND are identified but never executed. File classification
and the R5900 flag do not establish loadability. GP is not required to fall
inside a segment. All offsets are byte offsets; no native struct casts.
The parser uses strict header sizes and table strides (larger strides are
accepted as opaque extensions). Import/export tables and DVP overlays remain
outstanding. Generate relocation names with tools/generate_formats.py.

The `ee-elf FILE` CLI enumerates program and section headers, symbols,
relocations, IOPMOD/EEMOD and REGINFO records. It prints raw Sony relocation
high bits separately from normal symbol indices, and reports pinned IRX
loader support only for IRX classifications. Non-printable name bytes are
escaped; no untrusted string is used as a format string. The command has
explicit limits of 256 MiB file size and one million combined symbol and
relocation entries, and returns nonzero on invalid metadata. Output is
plain text; duplicate program/section metadata is intentionally enumerated
rather than silently reconciled. The limits are tool policy, not ELF rules.

Optional `ee-elf --irx-libraries FILE` scans executable IRX sections
(or executable PT_LOAD ranges if sections are unavailable) for bounded
static library candidates. The header is 20 bytes, with a fixed 8-byte
name; imports use 8-byte stub pairs and a zero pair terminator, exports use
4-byte entries and a zero word terminator. The parser requires nonempty
printable names and nonempty tables, and conservatively recognizes JR RA
or J with ADDIU zero,zero,ordinal. These are candidate filters, not
complete runtime legality rules. Next pointers and export addresses are
raw and never followed; no symbol binding occurs. A scan is capped at
4096 candidate magic words, 4096 entries per candidate and 256 MiB of
combined scanned ranges. ERX-specific libraries are not inferred from IRX
signatures. See the pinned source observations in docs/formats/elf.md.

`ee-elf --sony-chains FILE` additionally inspects adjacent Sony REL MHI16
and ADDEND records. ADDEND's offset is printed as raw addend data, not
an address. The chain walker requires an explicit file-backed target
section via sh_info and follows signed low-16-bit word-relative steps
within that section; zero terminates. Cycles, unaligned/out-of-range
addresses, integer wrap and resource limits are rejected. The tool does
not guess a mapping if sh_info is absent, patch instructions, infer a
loader's full acceptance rules or claim compatibility with all modules.
The cap is 4096 links per chain and one million total links per inspection.

The generated format tables also expose all eight recorded serialized
layouts and 13 field-scoped ELF identifiers. DVP overlay-table and overlay
section types are recognized by name only; their payloads are not parsed.

## Hardware inspection library

Include `<ee_reference/devices.hpp>` for typed DMA source tags, flat
source-chain address arithmetic, VIF command and UNPACK payload lengths,
GIF tags and packet lengths, IPU command identities, SIF software headers,
timer mode fields and distinct GS A+D, privileged and pixel-format namespaces.
Generated tables retain the source-inspected support and alias information.
DMA address arithmetic does not access memory, map SPR, simulate stalls or
establish channel legality. VIF lengths use the pinned model (including
literal CL=0), require explicit cycle state for UNPACK, and do not decode
the payload or establish hardware timing. GIF length excludes the tag.
The high DMA/GIF word is preserved. SIF header fields are software protocol,
not mailbox MMIO. Timer flags are decoded, not simulated.
Regenerate with tools/generate_devices.py. No hardware tests were run.

The `ee-hw` executable provides read-only numeric inspection. Examples:

```sh
ee-hw dma 0x0000080050000002 0
ee-hw vif 0x6c000000 1 1
ee-hw gif 2 0
ee-hw gs-ad 7 0
ee-hw gs-priv 0x120000a0 0
ee-hw ipu 0x80000000
ee-hw sif 0x12345610 0 0x8000000a 0
ee-hw timer 0xfc3
ee-hw mmio 0x1000e010
ee-hw layout hardware/bitfields.json vif_stat 0
```

The CLI uses explicit unsigned word inputs (low before high) and does not
access actual hardware. GS context aliases share observed base layouts where
available; unmapped registers remain visible with no layout. All 29 observed
MMIO write policies are exposed separately from field descriptions and
include optional masks and split policies. They are pinned implementation
observations, not general writable masks. IPU PACK remains identified but
unimplemented in the pinned runtime. Unknown commands and absent layouts
are reported rather than synthesized.

Contiguous little-endian packet framing is available from
`<ee_reference/device_streams.hpp>`, and from the numeric inspector:

```sh
ee-hw vif-stream FILE
ee-hw vif-stream FILE 1 1
ee-hw gif-stream FILE
```

The VIF framer tracks STCYCL locally and requires known initial cycle state
before an UNPACK (either a preceding STCYCL or explicit CL/WL). It stops
at unknown command lengths or truncated payloads rather than guessing the
next boundary. The GIF framer preserves EOP and skips the calculated payload
including REGLIST padding, continuing at the next tag. Neither utility
executes commands or interprets DMA tag transfer, interleaving, path
arbitration, VIF interrupts or hardware state. Inputs are capped at 64 MiB
and one million framed entries; library functions parse one entry at a time.

`ee-hw dma-chain FILE BASE TADR [TIE]` follows a source chain in an immutable
flat memory capture. BASE is the byte address corresponding to file offset
zero; TADR is the first tag address. It verifies tag and nonempty payload
bounds, preserves the two-entry CALL stack, and rejects repeated tag/stack
states or more than 65536 entries. REFS stall metadata is reported but not
simulated; SPR address mappings, MFIFO, destination chains and dynamic
memory changes are outside the model. The optional TIE value is 0 or 1.
The capture is limited to 64 MiB. All addresses are raw model addresses;
the tool does not translate guest virtual addresses or publish terminal
TADR. The library exposes read_dma_capture_entry for independent callers.

## Downstream package use

The initial package version is 0.1.0; the C++ interface contract and JSON
interchange version are independently declared in `ee_reference/version.hpp`.
This is a pre-1.0 source interface, not a binary ABI or a promise that
provisional reference observations will never change. Package version matching
is restricted to the same minor series.

```sh
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release
cmake --install build --config Release --prefix /path/to/prefix
```

Downstream CMake:
```cmake
find_package(EmotionEngineReference 0.1 CONFIG REQUIRED)
target_link_libraries(my_target PRIVATE ee_reference::ee_reference)
```

Set CMAKE_PREFIX_PATH to the install prefix. The exported header-only target
propagates C++23 and its installed include directory. Tools are installed
only when enabled. add_subdirectory defaults to library-only, with tests,
tools and install rules disabled; EE_REFERENCE_BUILD_TESTS,
EE_REFERENCE_BUILD_TOOLS and EE_REFERENCE_INSTALL allow explicit opt-in.
Standalone builds retain the previous defaults. CI compiles a separate
consumer using both a relocated installation and the embedded target.
No source tree, Python, LLVM or external SDK is required by the installed
consumer. Installation is a local build facility, not a licence grant.

## Versioned disassembly interchange

`ee-disasm --json` emits interchange version 1. The C++ helpers are
`disassembly_json` and `vu_pair_json`. See [interchange contract](interchange.md).
Raw words and stable instruction identities are retained, including unknown
selectors and literal VU lower words. All metadata is provisional
source-inspected information; it does not imply execution or legality.

For raw byte ranges, batch disassembly avoids a process per instruction:

```sh
ee-disasm --jsonl --pc 0x100000 ee --file text.bin
ee-disasm --jsonl --pc 0 vu1 --file micro.bin
```
The CLI checks alignment, complete records, address boundaries and a
65536-record batch limit. Output is JSON Lines, using the same
interchange record shape. Unknown selectors are preserved.

An optional [read-only IDAPython bridge](../integrations/ida/README.md)
uses the JSON Lines CLI for explicit byte ranges. It also accepts plain
immutable bytes without IDA. CI tests the actual CLI and a synthetic
database byte provider; no live IDA environment is asserted or required.

The optional [native IDA 9.4 integration](../integrations/ida_native/README.md) consumes C++23 interfaces directly, independently of the CLI bridge. It provides discovery, flow, indirect, instruction, hardware/ABI and cross-build browsers, plus explicitly confirmed single-function creation and donor ELF naming. See [qualification evidence](validation/ida-native.md); no live compatibility guarantee or mandatory SDK dependency.

## Static VU upload inspection

`<ee_reference/vu_uploads.hpp>` reconstructs the final sparse micro-memory
image implied by a contiguous VIF stream. Use `ee-hw mpg-stream FILE vu0`
or `vu1`, optionally followed by CL WL for initial cycle state.
Only framed MPG payloads are considered writes. The model expands NUM=0
to 256 pairs, wraps at the selected micro-memory size and records last
writer file offsets and overwrite counts per slot. Unknown initial
memory is not zero-filled. Launch commands are counted but not executed
or used to declare a program boundary. No DMA traversal, execution,
dynamic upload, overlay interpretation or full per-unit command legality
is implied. See the [discovery notes](analysis/discovery.md).

The historical DVP format is now available in `<ee_reference/dvp.hpp>`
and `ee-elf --dvp FILE`. The parser checks 12-byte record boundaries,
resolves linked name references within a bounded string section where
possible, and preserves raw LMA/VMA. It does not locate actual upload
payloads, apply relocations or create memory mappings. Historical DVP
relocation labels reuse the generated ELF relocation inventory; full
symbol-other labels are available separately.
See [the DVP source comparison](formats/elf.md#dvp-overlay-payload-historical-emitter-and-reader-comparison).

`<ee_reference/mdebug.hpp>` and `ee-elf --mdebug FILE` expose the
little-endian MIPS symbolic header, table ranges, raw symbol fields and
selected procedure descriptor fields. Offsets are absolute file offsets.
The parser intentionally does not guess a correction for a moved debug
section, resolve local file/string ownership, import STABS types, or
treat procedure addresses as validated code entries. The optimization
table's byte extent is not established; its offset alone is checked.
See [CCC and vutrace audit](analysis/ccc-vutrace.md).

`<ee_reference/vutrace.hpp>` and `ee-hw vutrace FILE` inspect the
documented VUTR v3 interchange. The streaming reader retains only the
current reconstructed snapshot (67 raw 128-bit register slots, 16 KiB
data, 16 KiB microcode), validates packet lengths, register indices,
patch ranges and recorded TPC, and reports the most recent L/S markers
per snapshot. It requires complete initial state and a final P packet.
Legacy native-struct formats v1/v2 are rejected. Snapshot PC is a recorded
byte address, not proof of the instruction just executed. The model
does not simulate VU execution or infer memory accesses from instructions.
CLI limits remain 64 MiB and one million snapshots.

A scoped [Ghidra MMI selector comparison](analysis/ghidra-reloaded.md#scoped-mmi-sleigh-comparison)
retains 91 source-inspected mask observations and is checked by
`tools/compare_ghidra_mmi.py`. It is independent comparison evidence,
not a replacement decoder or semantic test.

## ABI observations and CCC discovery hints

`<ee_reference/abi.hpp>` exposes scoped decompiler data-model and
register observations plus CCC's supported DBX numbering subset.
See [ABI comparison](analysis/abi.md); it is not a universal EE ABI.

```sh
python integrations/ccc/function_hints.py --elf game.elf --ccc symbols.json
```

The optional standard-library adapter consumes CCC v15 JSON and a
caller-paired linked little-endian MIPS ELF. It accepts only aligned
candidate entries/ranges contained in a unique executable file-backed
PT_LOAD mapping, preserves aliases and raw module indices, and emits
input SHA-256 identities and rejected counts. Pairing is explicitly
unverified; no function ownership, STABS type recovery, or execution
claim is made. No external executable is invoked.

`ee-hw mpg-launches FILE vu0|vu1 [CL WL]` reports the sparse
micro-memory state at each static launch marker. Library callers can
use observe_mpg with a borrowed-image callback; no historical copies
are accumulated. The candidate entry uses the pair-based immediate
masked to the selected model's micro-memory; MSCNT has no static PC.
The FNV-1a 64-bit fingerprint includes unit, known/unknown slots and
known words, not provenance. It is not a cryptographic code identity,
and unknown slots remain unknown. The CLI caps reports at 4096 markers;
errors can follow earlier reports, so require a successful exit.
No launch execution, ordering or cancellation is established.

## Straight-line analysis candidates

`<ee_reference/analysis.hpp>` exposes little-endian complementary
unaligned load/store pairing and a small low-32-bit address propagation
model. The caller must supply an actual straight-line block with no
alternate entry or delay-slot boundaries. Pair candidates require the
same register/base/width/access kind, opposite sides, the signed
left-minus-right displacement (3 or 7), and only exact NOPs between
them (at most five instruction positions). Loads with base equal to
destination or destination zero are conservatively excluded. No
memory operations are fused.

The address model starts with r0 and an optional caller-provided GP,
tracks low-word LUI, immediate arithmetic/logic, ADDU/DADDU/OR,
and selected memory instructions; loads invalidate their destination,
including partial loads. Any unsupported instruction stops analysis.
Returned addresses are raw low-word observations, not canonical
physical addresses, execution results, valid memory accesses or
function targets. No implicit GP inference, memory reads, CFG joins,
delay-slot traversal or exception modelling is performed.

DVP linked payload candidates now resolve via `map_dvp_payload` and
are reported by `ee-elf --dvp` when a unique named overlay shadow
section supplies a positive size and a single PT_LOAD virtual-address
range contains the complete file-backed payload. No physical-address
fallback, segment-crossing, BSS, shadow-byte mapping or VU address
interpretation is performed. The CLI bounds total mapping traversal.
This is a historical linked-address interpretation, not proof of an
executed upload. The API returns a borrowed byte span.

`<ee_reference/discovery.hpp>` supplies linked executable mapping
and bounded entry discovery. `ee-elf --entries-json FILE` lists the ELF
entry and mapped STT_FUNC candidates; `ee-elf --calls-json FILE` adds
raw JAL observations from executable allocated PROGBITS sections with
matching segment/file mappings. Overlaps with all PT_LOAD memory
ranges (including non-executable/BSS) reject ambiguity. No CFG traversal,
function ownership or indirect target inference is performed.

Use the optional standard-library discovery bundle adapter to associate
native discovery results with SHA-256 of the exact inspected ELF bytes,
and optionally attach separately identified CCC v15 observations:

```sh
python integrations/discovery_bundle.py --elf-tool /path/to/ee-elf --elf game.elf --calls --ccc symbols.json
```

Omit --ccc or --calls to use only the evidence needed. Each row retains
its source index; aliases and conflicting hints are never coalesced.
The CCC association remains caller-supplied and unverified. The
adapter invokes a trusted local executable on a temporary byte snapshot,
with timeout and report-size checks. It is not a sandbox for untrusted
executables. No runtime code or database is modified.

`<ee_reference/vu_flow.hpp>` adds bounded, conservative VU
ordinary-entry flow candidates from a sparse MPG image or a raw
little-endian pair range. `ee-hw vu-flow FILE vu0|vu1 BASE ENTRY`
uses explicit byte addresses; `ee-hw mpg-flow FILE vu0|vu1 [CL WL]`
emits JSON Lines at static launch markers. Unknown pairs stay unknown,
delay observations are distinct from ordinary entries, and complex
control combinations and indirect targets terminate traversal. Limits
are 2048 nodes per image, 65536 aggregate nodes and 4096 markers for
the launch CLI. No actual reachability, execution or call-return
semantics are established.

For a selected linked DVP overlay with an executable shadow, use
`ee-elf --dvp-vu-json FILE TABLE RECORD vu0|vu1 BASE` to disassemble
the mapped pairs, or `ee-elf --dvp-flow-json FILE TABLE RECORD vu0|vu1 BASE ENTRY`
to inspect flow. TABLE and RECORD are zero-based indices. BASE and ENTRY
are explicitly supplied micro-memory byte addresses, not inferred
from the raw overlay VMA. The payload must fit within the selected
unit without wrapping, and flow entry must be inside the payload.
Neither command changes ELF bytes or assumes an upload ran.

`<ee_reference/ee_flow.hpp>` and `ee-elf --ee-flow-json FILE ENTRY [GP]`
provide bounded direct-edge EE flow observations. Delay words are
attached to transfers; likely branches mark the not-taken edge as
annulling the slot. Calls do not presume a return edge. Indirect
low-word candidates use at most 64 unique observed linear predecessors
and never become traversed edges. Optional GP is caller-supplied at
the entry only; it is not automatically selected from metadata.
Missing or unsupported transfers and complex delay slots stop the
walk. This is not a complete CFG, instruction execution or proof of
reachability; embedded data and unobserved predecessors remain risks.

`ee-elf --gp-json FILE` exposes independently retained GP observations
from PT_MIPS_REGINFO, SHT_MIPS_REGINFO and defined _gp/_GP symbols.
Duplicate equal values and conflicting values are retained; no seed
is selected automatically. The ELF flow adapter reports whether each
local indirect low-word candidate maps uniquely to an executable word,
without adding it to the traversed graph.

### Structured hardware output

Prefix the existing numeric hardware and stream inspection modes with
`--json` for version-1 JSON or JSON Lines: dma, gif, vif, dma-chain,
vif-stream, gif-stream, gs-ad, gs-priv, layout, ipu, sif, timer, mmio,
mpg-stream, mpg-launches and vutrace. Native serializers are available
in `ee_reference/device_json.hpp` and `ee_reference/vu_capture_json.hpp`.
Existing text modes and the already structured vu-flow/mpg-flow commands
remain unchanged. See [interchange](interchange.md) for units, bounds,
unknown fields, lossless raw values and completion requirements.

`ee-elf --jsonl FILE` provides structured ELF header, program/section,
symbol, ordinary/Sony relocation and REGINFO records with a final
summary. See [interchange](interchange.md); native entry point:
`ee_reference/elf_json.hpp`. This is inspection, not relocation or
GP selection.

Additional inspection JSON Lines modes are `ee-elf --irx-libraries-jsonl`,
`--sony-chains-jsonl`, `--mdebug-jsonl` and `--dvp-jsonl`, each followed
by FILE. The first two preserve static IRX candidates/rejections and
Sony chain observations; the latter two preserve raw debug records and
linked DVP descriptor/mapping observations. Native record serializers
are in `ee_reference/sony_json.hpp` and `ee_reference/debug_json.hpp`.
See [interchange](interchange.md) for completion summaries and limits.


### Bounded jump-table discovery

`ee-elf --jump-table-json FILE ADDRESS COUNT absolute|relative [BASE]`
inspects explicit linked table bytes. `ee-elf --indexed-switch-json FILE
ADDRESS [GP]` inspects a guarded indexed dispatch; `ee-elf
--scan-switches-jsonl FILE [GP]` scans consistently mapped executable
allocated PROGBITS sections for the same limited patterns.
Native APIs: `jump_tables.hpp`, `indexed_switch.hpp`,
`table_relocations.hpp`, `table_sections.hpp`, `table_data.hpp`
and `jump_table_json.hpp` under ee_reference.
Selected-table output retains independent mapping, selector, section,
relocation and lexical data evidence. See [interchange](interchange.md)
for exact schema and limits. No ownership, automatic GP selection,
relocation application or runtime reachability is claimed.


For a broader, independently scoped evidence envelope (without changing
the original discovery_bundle.py output), use:

```sh
python integrations/discovery_evidence.py --elf-tool /path/to/ee-elf --elf game.elf --calls --flow 0x100000 --switches --dvp
```

Repeat --flow for independent selected entry observations; --gp supplies
an explicit seed. --ccc attaches an independently identified database.
See [interchange](interchange.md) for the version-1 envelope.


Append --hw-tool /path/to/ee-hw --mpg capture.vif --vu-unit vu0 (or vu1)
to attach sparse launch images and scoped VU flow; optional --cycle CL WL
supplies an initial VIF cycle. The adapter preserves launch order and
unknown slots, and hashes canonical sparse image contents independently
of the stream hash and the existing non-cryptographic fingerprint.

Repeat `--dvp-flow TABLE RECORD vu0|vu1 BASE ENTRY` to attach selected
placed DVP flow and sparse identity. Placement is explicitly caller-supplied.

Use `--hw-tool /path/to/ee-hw --vutrace capture.vutr` to attach recorded
VU1 state and exact code identities independently of any static image.
The native `ee-hw --json vutrace-images FILE` mode preserves full code
bytes on changes; existing summary mode is unchanged.

Optional `--ee-transfers observations.json` attaches normalized indirect
transfer evidence; `--shared-bodies` derives overlap observations from
selected EE flow graphs. See the interchange contract for input fields
and limitations. Neither changes or infers actual ownership.

Validate a saved envelope with `python integrations/validate_discovery_evidence.py bundle.json --elf game.elf`.
Omit --elf for envelope-only validation; original input bytes are needed
for exact DVP payload revalidation.

`ee_reference/encoding_observations.hpp` exposes source-pinned fixed-field
constraints separately from selector recognition and decoder support.

`ee_reference/coprocessor_access.hpp` exposes separate scoped COP0 direct
write effects and PCSX2 FCR access observations; not architectural masks.

`ee_reference/vu_observations.hpp` exposes scoped unit-wrapper and
selected VU1 scoreboard lane observations, including per-half masks
and literal suppression. It is not a complete dependency or timing model.

`ee_reference/gs_address.hpp` exposes page-local and normalized surface pixel
locations, raw GS transfer descriptors, logical host extent and nominal local-copy
coordinates. `ee_reference/gs_transfer.hpp` adds exact payload access to caller-owned
4 MiB VRAM, bounded local-copy overlap planning, explicit comparison policies and
logical host transfer state. See the [GS transfer audit](hardware/gs-transfer-audit.md).
This is not a GS renderer or physical FIFO/arbitration model.

`ee_reference/ipu_observations.hpp` and `ee_reference/sif_observations.hpp`
provide bounded fixed-input and mailbox/reboot projections, not device emulation.

`ee_reference/irq_observations.hpp` describes scoped INTC/DMAC latch
and line updates and deferred VIF1 publication outcomes, independently
of scheduling and exception entry.

`ee_reference/vif_observations.hpp` exposes independent V3 W candidates
with explicit emitter alignment/iteration and bounded lookahead, plus
selected mask/mode lane observations. `ee_reference/vif_execution.hpp` adds
bounded framed UNPACK, local command context and MPG writes, with explicit
VIF1 start acknowledgment and rejection of external scheduling boundaries.
Neither is a hardware timing oracle.

`ee_reference/primary_constraints.hpp` exposes selected independently
checked manual constraints (FCR index, Wired range, VU unit, XITOP and
E-delay restrictions). See [primary audit](isa/primary-manual-audit.md).

The specified encoding query also checks twelve selected fixed-field
patterns without changing the existing decoder or support predicates.

## Numerical reference candidates

`ee_reference/vu_state.hpp` provides the mathematical vector, conversion, outer product and FDIV candidates. `ee_reference/vu_observed_fp.hpp` and `ee_reference/vu_observed_arithmetic.hpp` expose separate pinned source-model primitives, including explicit overflow/underflow and ACC overflow history and raw-sign FDIV flags. Neither is a physical ACC or silicon oracle. The default bounded micro executor uses the mathematical FMAC/FDIV model; observed EFU is separately selectable. `ee_vu_numeric_differential` (built with BUILD_TESTING) emits reproducible exact-word and selected flag differences, including raw operand tuples; run `ctest --test-dir build -C Release -V -R '^reference_vu_numeric_differential$'`. No dependency on the production runtime, no model agreement inferred to be hardware validation.

The numerical model differential and residual hardware-probe matrix is documented in [VU numerical audit](isa/vu-numerical-audit.md). The `ee_vu_clip_probe` test executable replays the historical CLIP/FCGET instruction order from prepared registers, with a separate exact pinned-transcript verifier. It is not an autonomous VU runtime.

`ee_reference/vif_transport.hpp` retains bounded fragmented logical bytes with
explicit external frame acceptance. `ee_reference/dma_execution.hpp` plans
complete immutable flat VIF1 source chains and candidate publication after
caller-supplied acceptance. See [device ordering notes](hardware/dma-vif-gif.md).
Neither implements physical FIFO, DMA scheduling or IRQ delivery.

`ee_reference/gif_execution.hpp` projects ordered raw GIF events and per-path
cursor acceptance with explicit tag/EOP boundary candidates, not an arbiter.

`ee_reference/ipu_stream.hpp` adds bounded fixed-command input retention,
transactional starvation, source-model status/drain projections and raw
transmitted parameter state. No IPU codec or physical FIFO emulation.

`ee_reference/sif_rpc.hpp` reads bounded raw 64-byte SDK RPC records and
correlates explicit END candidates without invoking services or dereferencing guest addresses.

`ee_reference/ipu_codec.hpp` adds caller-codebook VLC, raw DC/escape and source-model CSC/RGB16 candidates; no complete codec.

`ee_reference/cop0_transfer.hpp` classifies canonical COP0 ordinary/debug/performance transfer fields and projects local data values without inferring register masks or timing.

`ee_reference/cop0_breakpoint.hpp` projects bounded breakpoint recognition and disputed BED exception candidates separately from physical exception delivery.

`ee_reference/cop0_register_effects.hpp` provides selected specified register write and Count/Compare latch projections without a clock scheduler.

`ee_reference/cop1_execution.hpp` composes raw COP1 local retirement with the existing numerical candidate and explicit GPR/branch/memory boundaries.

`ee_reference/ee_encoding_audit.hpp` provides scalar bit-evidence accounting and selected PMFHL, SYNC, register jump and SA setup queries.

For opt-in EE entry pattern observations, include `<ee_reference/entry_patterns.hpp>` and call `discover_entry_patterns(file, limits)`, or run `ee-elf --entry-patterns-json FILE`. See [pattern boundaries](analysis/discovery.md#opt-in-stack-frame-and-leaf-entry-patterns); no change to legacy discovery defaults.

Opt-in raw pointer entry observations: `<ee_reference/pointer_entries.hpp>`, `discover_pointer_entries(file, limits)`, or `ee-elf --pointer-entries-json FILE`. Source and target mappings remain separate; contiguous runs are provisional array evidence, not registration semantics.

For the opt-in combined evidence audit use `<ee_reference/entry_audit.hpp>`, `audit_entry_candidates(file, limits)` or `ee-elf --entry-audit-json FILE`. It combines source counts and data/section evidence while retaining all unique addresses, including withheld and conflicting candidates. Original scan APIs remain independent.

Mixed-section pointer/audit scans use `e_pointer_scan_policy::include_mixed_wax` as the third argument to `discover_pointer_entries` / `audit_entry_candidates`, or `--mixed-pointer-entries-json` / `--mixed-entry-audit-json`. The default still excludes executable sections.

Stage 5 independent entry relationship observations: `<ee_reference/entry_relationships.hpp>`, `inspect_entry_relationships(file, audit, ...)` or `ee-elf --entry-relationships-json FILE` (mixed audit retained candidates, 256-node default). Shared ordinary/delay memberships and provisional short-jump thunk shapes are separate from discovery defaults.

Stage 6 linked indirect evidence: `<ee_reference/loaded_transfers.hpp>`, `inspect_loaded_transfer(file, start)` or `scan_indirect_evidence(file, gp, limits)`; CLI `--indirect-evidence-json FILE` (no GP seed). Static slot load and existing guarded-switch observations remain independent of entry ownership.

Use `<ee_reference/indirect_target_audit.hpp>` and `audit_indirect_targets(indirect, pointers, entries, ...)`, or `--indirect-target-audit-json FILE`, to correlate loaded/guarded-table target observations with mixed pointer arrays/families and entry dispositions. Entry relationships retain separate linked-slot evidence for exact static load thunks.

Private staged comparison: `python integrations/discovery_regression.py --help`. Explicit local tool, ELF, archived `discovered_entries` export, both SHA-256 pins and full caller-attested revision required. Seven native modes, aggregate default, opt-in residual addresses; no uploads. See [retail regression](analysis/sdbz-discovery-regression.md). CI uses only synthetic inputs.

Archive-independent consumer review: `python integrations/discovery_review.py --elf-tool PATH --elf PATH --elf-sha256 SHA256 --reference-revision FULL_COMMIT_SHA`. Exports every audit record and advisory source/review/context evidence, without an archived inventory. Keep private address-bearing reports outside the repository. See [interchange](interchange.md).

For disconnected private local validation, a manually dispatched library CI run or a main-branch workflow-triggering commit containing `[source-archive]` in its message uploads a Linux-only `reference-source-<commit>` artifact with a `git archive` ZIP of exact tracked HEAD. Retention is three days. The archive excludes untracked files, external corpus checkout and build products. Verify its ZIP commit comment and use private input files locally only; never upload retail inputs or address-bearing reports to CI.


## Discovery export and relocation observations

### Graphviz DOT discovery export

No Graphviz installation or Python package is required to generate DOT. Convert an existing version-1 native report using the standard-library adapter:

    ee-elf --ee-intraprocedural-json game.elf 0x1000 | python integrations/discovery_dot.py --output flow.dot
    ee-elf --vtable-families-json game.elf | python integrations/discovery_dot.py --receiver-offset 0 --slot-offset 0x2c --different-only --output methods.dot

Or use --input REPORT.json, --output FILE.dot (stdout by default). Graphviz is optional for rendering, e.g. dot -Tsvg flow.dot -o flow.svg. Supported report kinds: EE direct/intraprocedural flow, VU flow, entry relationships, object dispatch, vtable evidence/families, pointer assignments, indirect evidence, and normalized transfer evidence. Discovery evidence bundles may select a single supported record using --source-index. --focus accepts an entry (relationship one-hop graph), dependency/jump PC (object dispatch), jump PC (table evidence), installed base (families), slot or consumer PC (assignments), start/jump PC (indirect evidence), or transfer PC (runtime evidence). For flow, select entry in the native command. Family --slot-offset and --different-only select pairwise structural relations and annotate corresponding linked values, not inheritance. Input max 256 MiB; graph limits 100000 nodes / 250000 edges, lowerable via --max-nodes/--max-edges. A limit failure produces no graph. Large unfiltered graphs may be expensive for Graphviz to lay out. DOT files are address-bearing local projections: preserve underlying JSON for complete evidence and do not publish private graphs.

`--receiver-offset` additionally restricts a family relation to tables both observed at the selected signed receiver field. With `--slot-offset 0x2c --receiver-offset 0 --different-only`, this isolates the structural variation associated with the owner-specified dispatch shape, not a confirmed receiver type. Runtime evidence views also annotate retained static correlation checks and contradictions; input evidence remains unauthenticated.

Ordinary MIPS REL halfword observations: `<ee_reference/mips_relocations.hpp>`, `observe_mips_halves(file, max_entries)` and `ee-elf --mips-rel-halves-json FILE`. Separate pure `compose_mips_ahl` / `project_mips_halves` functions calculate the ordinary non-_gp_disp fields with caller-supplied S. Linked images and Sony modules are not accepted by this scanner.

R3.2 opt-in `observe_extended_mips_halves` / `--mips-rel-extended-halves-json FILE` preserves strict adjacent observations and adds bounded historical GNU consecutive-high and contextual orphan-low candidates. `project_mips_low(word, symbol_term)` projects just the low field independently of any high half.

GP relocation reference: `<ee_reference/mips_gp_relocations.hpp>`, `project_mips_gp_disp`, `project_mips_gprel16` with explicit local/external model, `project_mips_gprel32`, and `observe_gp_disp`. CLI: `ee-elf --mips-gp-disp-json FILE SECTION BASE GP`. BASE and GP are caller-supplied 32-bit values, SECTION is the target section index. No implicit GP selection.

Single-field reference: `<ee_reference/mips_field_relocations.hpp>`, `project_mips_field(type, raw, terms)`. CLI `ee-elf --mips-field-json TYPE RAW S P EA G L MODEL`; all terms are explicit, unused terms may be zero. Models local/external/pc16-scaled/pc16-unscaled. See formats and interchange docs for fit and region limitations. Local GOT16 requires separate association and placement evidence.

Local GOT pair reference: `<ee_reference/mips_got_relocations.hpp>`, `project_mips_local_got` and `observe_local_got_pair`; `ee-elf --mips-local-got-json FILE REL_SECTION INDEX DEST GP SLOT SLOT_VALUE` with explicit supplied terms.

ERX caller policy: `<ee_reference/erx_provider_policy.hpp>`, `observe_erx_provider_policy(stub, name, slot, providers, active_providers, policy, max_providers)`. Explicit active IDs and version comparison (`ignore`, `exact_low16`, `exact_raw`); no default policy, no binding or target validity inference. Native API only at initial R3.5 checkpoint.

ERX provider policy CLI: `ee-elf --erx-provider-policy-json REQUEST`; versioned request grammar in [interchange](interchange.md). No JSON parser dependency; output JSON preserves uint64 identities as decimal strings. Caller supplies complete or incomplete record observations explicitly.

## Primary specification projections

### Scalar encoding audit and inventory

Use `ee_reference/ee_encoding_audit.hpp` for `ee_primary_evidence`, `audit_ee_word_encoding`, `audit_ee_encoding_inventory` and `audit_ee_encoding_context`. JSON writers are in `ee_reference/ee_encoding_audit_json.hpp`.

```sh
ee-disasm --encoding-audit-json ee 0x00221820
ee-disasm --encoding-inventory-json
ee-disasm --encoding-context-json ee 0xd8220000 --base 17
```

These are observations, not an instruction-legality or execution oracle. See [interchange](interchange.md#scalar-encoding-audit-opt-in).

### Primary hardware register observations

`ee_reference/primary_device_constraints.hpp` provides separate primary documented field projections for INTC, timer and DMAC registers (R4.1 and initial R4.2). The original `irq_observations.hpp` and device models remain available and source-observed. The primary helpers report documented fields, outside-field bits and explicit unresolved or candidate cases, not bus access legality, physical arbitration or interrupt delivery. See the [R4 audit](hardware/r4-primary-audit.md) for source pages, exact scope and CI.

R4 primary register inventory: include `ee_reference/primary_hardware_inventory.hpp` and call `ee_reference::devices::primary_hardware_registers()` for scoped native rows. `primary_hardware_json.hpp` exposes the independent version-1 inventory writer. The optional `ee-hw --json primary-inventory` mode uses that writer directly; existing device/ELF modes are unaffected.

### Primary VU/COP2 context inventory

Include `ee_reference/primary_vu_inventory.hpp` and call `primary_vu_inventory()` for the finite CCR, memory, observed lifecycle, publication, flag and coincident-write inventory derived from the R2 primary queries. Arbitrary addresses, pair words and operand dependencies remain native contextual queries in `primary_vu_control.hpp`, `primary_vu_placement.hpp` and `primary_vu_dependencies.hpp`. The opt-in `ee-disasm --primary-vu-inventory-json` uses `primary_vu_json.hpp`. Existing encoding and execution inventories are independent.

## Phase G additive reference queries

These independent headers and optional CLI modes preserve existing default behavior and version-1 interchange. See the [domain index](analysis/phase-g-source-audit.md) for source provenance, validation and residuals.

### VU local storage overlap observations

Include `ee_reference/vu_memory_overlap.hpp` and call `observe_vu_local_overlap(unit, earlier, later, policy)` with caller-evaluated optional raw qword coordinates, lane masks and read/write direction. The result retains address projections, optional overlapping lanes and RAW/WAR/WAW/read-only/disjoint/unknown classification. Canonical local storage only by default; explicit observed-wrap remains source-observed. Apertures and unknown coordinates stay unresolved. This is not a safe instruction-reordering or forwarding predicate.

### CodeWarrior MWo3 overlays

`ee_reference/mwo3.hpp` provides `ee_reference::elf::read_mwo3` for the source-observed 64-byte header and exact text/data payload profile. `placement()` preserves candidate header-inclusive loaded intervals in widened coordinates with explicit BSS agreement/alignment/nonoverlap/address-space observations. No runtime loader, entry or owner inference. See [G6.1 audit](analysis/phase-g-ps2kit.md).

### Repeated GS storage capture comparison

`ee_reference/gs_capture_comparison.hpp` exposes `ee_reference::devices::compare_gs_captures` for one candidate and 2–64 equal-length samples (nonempty multiple of four bytes, up to 4 MiB). Four mutually exclusive raw-word classifications plus first-sample difference count. Caller supplies identical extent/origin and evidence provenance. No inferred colour accuracy, sample independence or physical mechanism. See [G5.1 audit](analysis/phase-g-gs.md).

The optional installed `ee-mwo3 <overlay-file>` tool emits version-1 JSON through `ee_reference/mwo3_json.hpp`. It is a separate executable, not a change to `ee-elf` discovery. See [interchange](interchange.md) for coordinates and limits.

### MDEBUG file-relative procedure associations

`ee_reference/mdebug_files.hpp` provides `ee_reference::elf::c_mdebug_files::open`, using strict existing absolute table offsets. `descriptor` exposes raw FDR bytes/fields; `file` validates FDR-local string, symbol and procedure intervals; `association(file_index,ordinal)` retains PDR/SYMR indices, raw addresses, bounded name bytes and widened relative-address candidate. High-bit procedure count is a disputed source interpretation, not silently unsigned. Does not infer exclusive ownership or verified executable entry. See [G6.2 audit](analysis/phase-g-ps2kit.md).

**MWo3 interpretation qualification:** the public `bss_start` and `bss_start_repeat` members and derived placement observations describe the ps2kit source profile. A separate Decompedia report identifies these raw words as static initializer bounds. Retain them as raw evidence; neither interpretation is universally established. [G3 audit](analysis/phase-g-mwcc.md).

`ee_reference/mwo_header.hpp` and `ee-mwo3 --observe-header <file>` are profile-neutral raw MWo header observations; unlike the strict default reader they do not require version byte '3' or matching candidate payload size. Preserve both disputed words and separate source hypotheses, without selecting either.

### ELF toolchain metadata

`ee_reference/toolchain_comments.hpp` and installed `ee-toolchain <elf-file>` inspect bounded file-backed `.comment` sections and named/mixed-WAX layout observations. Recognized marker syntax is linker provenance evidence only; compiler version and options are not inferred. See [G3 audit](analysis/phase-g-mwcc.md).

### DWARF 1 raw debug information

`ee_reference/dwarf1.hpp` exposes `read_dwarf1` and `observe_dwarf1` (explicit ELF32 little-endian profile); records and attributes borrow original bytes. `ee-toolchain --dwarf1 <elf>` emits opt-in JSON. Bounded raw parse only, no relocation or inferred hierarchy. See [G3 audit](analysis/phase-g-mwcc.md).

`ee_reference/dwarf1_associations.hpp` adds reference-coordinate and selected tag metadata observations for parsed DWARF1 sections; `ee-toolchain --dwarf1-associations <elf>` emits the optional report. No executable mapping or function ownership inferred.

Optional compiler research: `tools/collect_mwcc_codegen.py` compiles original source-only probes with caller-supplied compiler/runner and inspects unlinked objects using `ee-elf`. Records exact input/tool/output hashes and flags locally; does not download a compiler or identify a retail build. See [G3 audit](analysis/phase-g-mwcc.md).

### GS storage footprints

`ee_reference/gs_storage_overlap.hpp` builds exact sparse word-bit sets from normalized payload locations or bounded source-observed rectangles. Page/block summaries and conservative per-block union masks are distinct from exact intersections. Optional mask uses physical word coordinates; no FBMSK policy, cache effects or access-order guarantee inferred. See [G5 audit](analysis/phase-g-gs.md).

`ee_reference/mwo3_entries.hpp` adds bounded raw entry-shaped evidence for an explicitly selected MWo3 image. `ee-mwo3 --entries <file>` reports local observations, with optional caller-labelled external reference evidence in the native API. No inferred ownership or discovery default change.

### Differential checkpoint comparison

`ee_reference/checkpoint_comparison.hpp` compares three explicitly aligned raw observation streams by ordered ordinal/domain/field keys. Retains missing/unknown/unequal extents and exact pairwise byte differences, with separate reference-match relations. Caller establishes configuration and boundary equivalence; no hardware claim or safe execution inference. See [G7 audit](analysis/phase-g-differential.md).

### PS2 GDB payload observation

`ee_reference/ps2gdb_payload.hpp` provides `analysis::decode_ps2gdb_payload` and `analysis::ps2gdb_slot` for the explicitly selected pinned 90-slot debugger wire profile. It retains raw 64-bit wire values and separate source-width/slot-role metadata. See [G3.6 audit](analysis/phase-g-ps2gdb.md); it does not reconstruct a complete saved context or negotiate a target profile.

### Short-loop shape observations

`ee_reference/short_loop_observations.hpp` provides `analysis::observe_short_loop` for caller-selected mapped branch words. It reports static shapes described in the pinned GAS erratum workaround, without claiming physical erratum applicability or safe rewriting. See [G3.7 audit](analysis/phase-g-binutils.md).

### Wide pointer record observations

`ee_reference/wide_pointer_families.hpp` adds `analysis::observe_wide_pointer_families` over caller-supplied mapped raw pointer entries. The optional 36–64 byte stride scan leaves default discovery unchanged and does not prove callable entry, class identity or ownership. See [G6.4 audit](analysis/phase-g-recompilers.md).

### DVP shadow fill observations

`ee_reference/dvp_shadow_fill.hpp` adds `elf::observe_dvp_shadow_fill` for a caller-selected typed shadow section, separately from `map_dvp_payload`. It reports raw file-byte uniformity and provenance, never interprets shadow bytes as VU instructions. See [toolchain audit](analysis/phase-g-toolchains.md).

### Primary GIF PRE event candidate

`ee_reference/gif_primary_pre.hpp` adds `devices::plan_gif_batch_primary_pre` to retain existing ordered batch parsing and suppress only primitive events excluded by the primary GIF tag rule. Legacy `plan_gif_batch` remains unchanged. This does not imply primary-complete scheduling or arbitration. See [G2 audit](analysis/phase-g-emulators.md).

### Ordered GS storage dependencies

`ee_reference/gs_ordered_dependencies.hpp` adds `devices::observe_gs_ordered_dependencies` over caller-supplied borrowed read/write storage footprints. Reports ordered RAW/WAR/WAW exact physical bit and conservative block conflicts; bounded, no cache/timing or safe reordering inference. See [G5 audit](analysis/phase-g-gs.md).

### DMAC pending-cause comparison

`ee_reference/dmac_pending_comparison.hpp` adds `devices::compare_dmac_pending` over raw D_STAT, reporting independent primary, legacy and three peer-source cause masks without changing delivery or completion semantics. See [G2 audit](analysis/phase-g-emulators.md).

### Relocation-aware function range fingerprints

`ee_reference/function_fingerprint.hpp` provides `analysis::fingerprint_function_range` for an explicitly supplied executable PROGBITS section range in ordinary ET_REL ELF32, and `compare_function_fingerprints` for exact word and normalized shape comparisons. The API owns symbol name bytes. No function discovery, exclusive ownership, resolved targets, implicit addends or semantic equivalence inferred. `ee-fingerprint <elf-relocatable> <section-index> <byte-offset> <byte-size>` exposes the additive JSON report, decimal/0x numeric inputs, 256 MiB file limit. See [H4 audit](analysis/phase-h-static-analysis.md) and [interchange](interchange.md). Existing ee-elf and discovery modes unchanged.

### Symbol-derived ranges and overlay inventories

`ee_reference/symbol_ranges.hpp` exposes `analysis::observe_symbol_ranges` for ordinary ET_REL and ET_EXEC STT_FUNC evidence; declared ranges and zero-size entries, explicit coordinate checks, same-section pair relations and rejected records remain separate. `ee-fingerprint --symbols <elf-file>` emits JSON. `ee_reference/overlay_inventory.hpp` exposes `analysis::observe_overlay_inventory` for caller-keyed MWo3 files and candidate interval comparisons; `ee-mwo3 --overlays <overlay-file>...` uses input ordinals as keys. Both APIs are bounded, read-only and do not infer active placement, function ownership or identity from shared addresses. See [H4 audit](analysis/phase-h-static-analysis.md).

### Cross-object function matching

`ee_reference/function_matching.hpp` exposes `analysis::match_declared_functions` for two ordinary ET_REL objects. Only declared nonzero executable STT_FUNC ranges; bounded hash-indexed candidate selection with full normalized word comparison, retained fingerprint failures and external target-name/addend evidence. `ee-fingerprint --match <left-object> <right-object>` emits additive JSON; no inferred one-to-one match or semantic equivalence. H4.3 permits LO16 on LQ/SQ within the existing narrow field policy. See [H4 audit](analysis/phase-h-static-analysis.md).

### Bounded EE graph data-flow evidence

`ee_reference/ee_data_flow.hpp` provides `analysis::inspect_ee_data_flow` over a caller-supplied stable mapped-word reader and optional GP seed. Reuses the existing intraprocedural candidate graph; bounded fixed-point low-word propagation merges only equal values, discards ambiguous origins, handles likely delay flags and treats call return candidates and unsupported instructions conservatively. Ordinary and conditional-on-execution delay address hints are distinct. Default 4096 nodes, 65536 work visits; no partial report on exhaustion. No memory execution, full GPR values, inferred ownership, resolved relocations or demonstrated reachability. Existing flow modes unchanged. See [H4 audit](analysis/phase-h-static-analysis.md#h44--bounded-intraprocedural-low-word-data-flow-evidence).

`ee_reference/ee_linked_data_flow.hpp` adds `analysis::inspect_ee_linked_data_flow` for ordinary linked ET_EXEC, with a caller-selected mapped entry and optional GP. Cache each unique instruction read, charge one all-program-header scan per address, preserve failed reads (including non-X overlaps and unbacked storage). Return no partial report when any bound is exceeded. `ee_reference/ee_linked_data_flow_json.hpp` and the separate installed `ee-data-flow FILE ENTRY [GP]` CLI provide version-1 interchange; existing `ee-elf` modes are unchanged. Defaults: 4096 nodes, 65536 work visits, 16000000 mapping comparisons, CLI 256 MiB input. No applied relocation, runtime image, full GPR, memory contents or ownership claim.

`ee_reference/cop0_tlb_fields.hpp` adds `specified_tlb_write_fields`, `specified_tlb_read_fields` and `specified_tlb_probe`. The first two explicitly convert raw register values and existing extracted-mask ordinary entry representation; the latter accepts a complete ordered 48-slot ordinary snapshot, returning an Index value and known-bit mask. No committed writes, scratchpad readback, arbitrary reserved encodings, instruction scheduling or COP0 usability assertion. See [H5 audit](analysis/phase-h-kernel-mmu.md).

`specified_tlb_sequence` in the same header reports two independent primary constraint observations for exact TLB instruction words, caller-supplied adjacent successor and mapping placement. Unknown context and non-adjacent write synchronization remain unobserved; the result is not instruction legality or execution proof.

### Bounded runtime observations

`ee_reference/runtime_observations.hpp` exposes `observe_qword_progress` (whole-qword payload bounds from caller-supplied capacities and permission) and `audit_strict_weak_order` (finite binary relation audit with counterexample indices, maximum 64 elements). No scheduler, completion, hardware priority or timing inference. See [H6.3](analysis/phase-h-device-runtime.md#h63--bounded-independent-invariant-fixtures).

### Multi-oracle checkpoint grouping

`ee_reference/multi_oracle.hpp` provides `compare_oracles` for 1–8 caller-identified streams. Exact sorted checkpoint keys and raw byte equality yield deterministic equivalence groups with missing/unknown/extent distinctions and caller-declared lineage conflicts. Group labels are stream indices, not rankings. No automatic correctness decision or assumed independence. Existing three-stream API remains unchanged. See [H7.3](analysis/phase-h-validation.md#h73--bounded-multi-oracle-checkpoint-grouping).

### Candidate interval coverage

`interval_coverage.hpp` provides `observe_interval_coverage` over caller-supplied isolated coordinate-space IDs and nonempty half-open 32-bit byte intervals (64-bit exclusive endpoint). Produces endpoint-partitioned spans with input-index membership, internal gaps, per-space envelope, unique covered bytes, multiply-covered bytes and connected-component count. Bounds interval, span and membership retention; no partial result on error. `symbol_coverage.hpp` projects only valid declared nonzero symbol extents in section-relative coordinates and maps coverage members back to original record indices; does not guess entry-only extents or combine section identities. Not an ownership or occupancy assertion.

`ee-fingerprint --coverage <elf-file>` emits symbol interval coverage for ET_REL and ET_EXEC, retaining the complete existing symbol inventory as a nested report. `symbol_coverage_json.hpp` exposes the native writer. No change to --symbols, --match, positional range mode or ee-elf.

### Candidate dependency observations

`candidate_dependencies.hpp` provides `observe_candidate_dependencies` over explicit indexed candidates and required dependency alternatives. Caller-supplied closed lists may exclude candidates when all options are excluded; open and external dependencies retain unknown possibilities. Greatest surviving fixed point, deterministic first exclusion witness, sorted retained alternatives and possible-cycle membership via iterative SCC over surviving known edges. No assignment, uniqueness proof, ownership, actual reachability or automatic closure of a discovered list. Input, dependency and aggregate alternative limits; duplicate or invalid indexes rejected.

`indirect_provenance.hpp` exposes `inspect_indirect_provenance` for a selected linked ELF entry. Retains converged pre-transfer low-word facts and executable mapping outcomes, and optionally a two-load lexical receiver shape restricted to unique ordinary graph predecessors. If the root has a known low word, follows file-image receiver and method slots with explicit raw words, program/file offsets or mapping errors. No runtime object identity, memory immutability, proof of dominance outside the modeled graph, or inferred call edge. Aggregate mapping budget shared with linked data-flow; missing/complex delay and aliased JALR retained but not used for projections.

`indirect_dependencies.hpp` provides `observe_indirect_dependencies` over caller-identified images and selected linked provenance reports. Correlates executable mapped low-word or receiver projections with exact entry addresses only in the same image, keeps all matching input indices and separate evidence flags. Every dependency is open, even when exactly one candidate matches. Caller-established image identity and admissibility are not inferred. No target selection or inferred exclusion; aggregate candidate/dependency/alternative bounds.

`ee-data-flow --indirect FILE ENTRY [GP]` emits linked indirect provenance. `ee-data-flow --dependencies FILE ENTRY [ENTRY ...]` correlates up to 64 caller-selected entries in one linked image (no inferred GP); repeats remain distinct input identities. Both use `indirect_provenance_json.hpp`. Multi-entry analysis has aggregate 16384 graph nodes/sites, 262144 data-flow visits and 16000000 mapping-work limits in addition to existing per-entry and dependency limits. The original positional CLI is unchanged.

`integer_candidate.hpp`: optional untimed local GPR-only candidate for 32 nontrapping scalar and MMI arithmetic/logical operations. Explicit low/high 64-bit limbs, scalar high-limb preservation, immutable architectural GPR0, independent byte/half/word wrap or signed/unsigned saturation. Unsupported operations and invalid scalar reserved fields leave state unchanged. No general EE retirement, PC, memory, exceptions, HI/LO or timing.

### Phase J bounded analysis helpers

`<ee_reference/discovery_score.hpp>` provides `analysis::score_discovery_starts` for explicitly supplied image-key/address truth and reported starts. Duplicate entries do not increase denominators, empty denominators return `std::nullopt`, malformed alignment and aggregate size limits are rejected. Image keys must be assigned by the caller using verified identity; numeric equality is not byte verification. Alternate-entry completeness, extent and function ownership are outside this metric.

`<ee_reference/vu_schedule.hpp>` provides `analysis::check_vu_schedule` for at most 256 caller-described straight-line operations, with up to 32 reads and 32 writes each. Explicit resource identifiers and result availability, slot, emitted row, actual cycle, functional-unit mask, reservation duration and timing fences are model inputs. It checks source-order RAW/WAR/WAW constraints conservatively, row/cycle consistency and collisions. It does not decode VU operations, infer memory aliasing, model automatic stalls, schedule loops, or establish physical timing. There are no changes to existing CLI/interchange modes.

`<ee_reference/vu_modulo.hpp>` supplies `analysis::check_vu_modulo_schedule` for caller-provided kernel offsets, issue slots, exclusive unit masks and reservation durations, explicit dependence edges and iteration distances. Limits: 4096-cycle period, 256 operations, 4096 edges. It checks steady-state reservations and minimum edge delays, not inferred dataflow or finite-loop semantic equivalence. `analysis::vu_modulo_issue_window` reports first/last issue cycles for one operation and a finite nonzero trip count, without constructing prologues or epilogues.

`<ee_reference/fixed_stride_transfer.hpp>` provides `analysis::inspect_fixed_stride_transfer` for a narrow caller-selected direct computed JR idiom. Without an explicit positive count, it reports only the lexical shape. With one, it projects bounded code addresses and separately records their exact first-word mappings or errors. A count is caller evidence, not proved by the query. No implicit change to discovery or CLI behavior.

`<ee_reference/vu_finite_loop.hpp>` adds `analysis::check_vu_finite_loop` for an explicit finite unfolding of a caller-specified periodic kernel. It checks exact operation/iteration coverage and issue coordinates, finite resource intervals, explicit edge delays and caller-supplied live-in readiness. Bounds: 256 operations, 4096 edges, at most 65536 events and 16 million dynamic edge checks. No invented loop guards, arbitrary schedule equivalence or proof of register allocation.

`<ee_reference/replay_contract.hpp>` provides `analysis::audit_replay_contract`: checks supplied trace consistency for explicitly known memory bytes and ordered external calls with known arguments/results/effects. Requires caller completeness assertions and normalized address spaces; no guest execution, automatic alias mapping, actual trace coverage or final context proof. Bounds are 65536 aggregate records and known bytes, 1 MiB aggregate payload work. Separate from `compare_checkpoints`.

`<ee_reference/execution_feedback.hpp>` provides `analysis::match_execution_feedback` for an explicit image key, generation, PC and captured code window. Requires a unique binding, compares every supplied byte through the all-PT_LOAD executable mapping check and returns the exact PC file offset. Bounds 4096 bindings, 1 MiB captured bytes. Caller establishes actual residency and execution, identity and capture completeness; no function start or CFG edge inferred.

### Phase K guest evidence

`<ee_reference/guard_paths.hpp>` exposes `analysis::inspect_guard_paths` for caller-supplied bounded graph nodes, edge-specific index preservation and an explicit guard-success edge. Up to 4096 nodes and 16384 edges; visits consumer before outgoing effects, retaining guarded and unguarded reachability and reachable open boundaries. A guarded result is relative to supplied graph and predicate/effect assumptions, not decoded architectural proof, a discovered count or CFG completeness. No existing CLI or interchange changes.

`<ee_reference/ee_index_guard.hpp>` provides `analysis::observe_ee_index_guard`: three caller-supplied words and compare PC for adjacent SLTIU, BEQ/BNE or BEQL/BNEL and delay word. Positive signed 16-bit immediates only, distinct nonzero index/flag, zero comparison, nonwrapping PC coordinates. Distinguishes true-predicate branch outcome, delay execution/annulment and limited NOP/ADDIU/ORI effect classification. Other delay effects are unknown. No mapping, reaching-definition, CFG or architectural legality proof; combine with independently justified graph evidence, never a guessed bound.

`<ee_reference/ee_linked_guard.hpp>` exposes `analysis::observe_linked_index_guard` for ordinary ET_EXEC, an explicit entry, compare and consumer PC. Exact unique executable mappings retain guard/consumer words and file offsets; bounded direct graph is cut before consumer execution. The adjacent compare must be the only modeled incoming definition at the branch. Known linear and delay effects are limited to NOP/ADDIU/SLTIU/ORI; direct J and ordinary/likely BEQ/BNE are the supported control subset. Other effects or unresolved boundaries remain open; writes to index conservatively clear the guard. Optional path result is absent if selected guard or consumer is not in the graph. No inferred runtime reachability, exception, bound application or ownership. Default 4096 nodes, 16 million header-scan units. No CLI/interchange changes.

`<ee_reference/ee_memory_alias.hpp>` provides `analysis::observe_ee_memory_alias`: two explicit 1–16 byte access ranges in one supplied COP0 translation snapshot. Each byte retains the existing translation result and, only for caller-confirmed ordinary RAM or scratchpad, a storage coordinate. Cross-page noncontiguity, ASID/permission outcomes, unknown addresses and partial mappings are explicit; absent overlap masks mean unresolved, not disjoint. Physical MMIO is not RAM. Cache mode is retained separately; no instruction alignment, cache-coherence, timing, fusion or reordering claim. Mapped lookups require a caller-complete TLB; direct segments do not. No CLI changes.

`<ee_reference/execution_residency.hpp>` exposes `analysis::observe_execution_residency` for an explicitly complete ordered lifecycle starting with no active images, in one normalized virtual space. One supplied range per image/generation, explicit load/unload, monotonically increasing generations per key. Captures distinguish inactive or stale identities, range containment, any overlapping active range and exact executable-window feedback. Unknown lifecycle, malformed transitions and work exhaustion refuse the report; mismatched captures remain observations. At most 4096 bindings, 65536 events, 1 MiB per capture, 16 MiB aggregate capture bytes and 16 million overlap/header-scan units. No actual runtime loading, relocation, event authentication or inferred ownership; existing feedback and CLI contracts unchanged.

`<ee_reference/device_irq_sequence.hpp>` exposes `devices::observe_device_irq_event`, an explicitly ordered, caller-owned snapshot of INTC and DMAC latches, Count/Compare and COP0 eligibility. The documented DMAC policy and legacy ten-channel pending policy remain distinct. Status snapshots are not MTC0 writes; no automatic interrupt delivery, clock inference, arbitration or event coincidence. Documented D_STAT writes refuse outside fields. Existing interfaces unchanged.

`<ee_reference/vif_gif_boundary.hpp>` composes the existing VIF1 transport receipt with a fresh PATH2 GIF batch from current bytes and cursor. Explicit accepted disposition publishes the staged GIF cursor and retires exactly the frame; pending/rejected/cancelled, path conflicts and malformed or stale receipts do not. DIRECT/DIRECTHL identity remains visible; a VIF frame may end inside a GIF packet. Caller owns arbitration, GS effects and DMA completion.

`<ee_reference/sony_group_conflicts.hpp>` exposes `elf::observe_sony_group_conflicts` for a restricted Sony REL stream of MHI16/ADDEND groups and adjacent same-symbol LO16 records. Projects high halves against one immutable supplied window and common base, inventories low sites without applying their relocations, and refuses duplicate sites (including equal-value writes), malformed/unsupported records and exhausted aggregate budgets. ADDEND is raw data, not a site. No loader execution, ordinary ELF interpretation or symbol resolution.

`<ee_reference/sony_load_placement.hpp>` exposes `elf::observe_sony_load_placement` for an explicit additive base candidate on Sony IRX/ERX PT_LOAD virtual coordinates. Retains original program order/fields and file-backed versus memory ends, refuses overflow, misalignment and overlapping memory (including BSS), requires a complete aligned file-backed executable entry word. At most 4096 program headers. No PADDR, GP, module metadata, actual loader policy, allocation or relocation inference.

### Bounded ELF name lookup

`elf::c_name_lookup` is an optional per-operation resolver for immutable borrowed string-table spans. `c_file::symbol_with_lookup` and `section_name_with_lookup` preserve raw accessor validation, name bytes and borrowed view lifetime. A fixed sixteen-interval cache reuses known NUL endpoints (including suffix names), and a default 256 MiB logical byte-scan budget counts examined bytes including NUL. Explicit equal-length comparisons may share that budget. The raw single-access APIs and file view layout are unchanged. Keep lookup backing storage alive and immutable; the resolver owns no file bytes. Exhaustion is distinct from a malformed offset or unterminated name. Entry, GP, symbol range and ELF inspection operations use the bounded resolver and existing operation-level work-limit dispositions. Named MDEBUG, DWARF1 and ERX section scans and DVP linked string/shadow mapping share a resolver across each operation. DVP charges equally long distinct name comparisons and reports exhaustion explicitly; DWARF1 uses its existing byte-limit disposition. Raw DVP name access remains available.

### Cross-build discovered candidate comparison

`ee-compare-functions LEFT.elf RIGHT.elf [MORE.elf ...]` compares two to eight linked executable images using the existing mixed WAX entry audit and independent 256-node intraprocedural walks. The additive JSON report partitions eligible entries into groups by full normalised instruction/edge/delay sequence, then exact raw word variants. Only J/JAL absolute fields are masked; traversed edges are identified by deterministic walk ordinals and call targets are nontraversed placeholders. Other immediates and register operands remain unchanged. Indirect boundaries are not resolved; incomplete or node-limited walks are reported separately. Singleton, duplicate and short groups remain visible without inferred one-to-one assignments. Each input has an ordinal in argument order. Limits: aggregate input 256 MiB, mapping work 16 million per image and 32 million aggregate signature words charged before grouping. No raw code output, exclusive body ownership, callee equivalence or data/code verdict inferred. Keep retail inputs and address-bearing reports private.

Optional `ee-compare-functions --context LEFT RIGHT [MORE...]` adds a call-context section without changing the original groups. Fixed anchors have exactly one non-pointer-only member per image and at least four words. Within each original shape group, compare ordered (call ordinal, callee anchor group) and incoming (caller anchor group, call ordinal) evidence. Emit nonempty equal-evidence partitions spanning at least two images, with same-image multiplicities explicit. Unknown/indirect callees do not contribute; no iterative promotion, address ordering, or semantic equivalence inferred. Calls are bounded by the existing signature-work limit. Short groups remain separate by their original `short` flag.

Optional `--addresses` (combinable with `--context`) adds a separate linked-text comparison. Adjacent LUI and same-register ADDIU/ORI must be ordinary linear nodes with a single observed incoming edge to the low half, neither a delay PC nor a low-half walk entry. Resolve the computed aligned address to an unambiguous 128-byte file-backed window; require NUL-terminated printable ASCII (8–127 bytes, at least four letters), then compare exact text identity and pair ordinals alongside the otherwise unchanged shape. Charge lookup and signature budgets. This is a narrow linked-byte observation, not a relocation proof, runtime object identity or general constant masking. Text and raw words are not exported.

Optional `--similar` uses the same fixed anchor selection as `--context` but compares candidates across different original shape groups. Exclude complete unique base groups and pointer-only members; require identical nonempty observed incoming caller-anchor/call-ordinal vectors and one candidate per represented image. Compute longest common subsequence on observed walk-order ordinary/delay words, omitting zero NOP words and masking only direct J/JAL destination bits. Require at least eight common words and floor(100 * LCS / longer length) >= 80 for every pair. Aggregate DP limit 64 million cells; refuse before emitting JSON on exhaustion. No address-text normalization or iterative anchor promotion in this score. This is context-supported similarity, not CFG equivalence or semantic identity. Report may overlap other optional sections; retain ambiguity and compare before promotion.

Optional `--max-nodes=256|512|1024` selects the per-candidate ordinary-node limit; 256 is the unchanged default. Specify the option at most once, before input paths. The larger modes have explicit bounded mapping work (32 million per image), aggregate signature words (64 million) and similarity DP cells (256 million); aggregate input remains 256 MiB. Refuse on aggregate exhaustion before JSON output. The discovery audit and its original pointer-walk policy remain unchanged; only comparison walks expand. Larger modes recompute all grouping and anchor ordinals; compare by image/entry coordinate sets, not ordinal identity. No automatic claim of improved accuracy.

Optional `--iterate` enables all three earlier refinements and adds an iterative same-shape call-context pass. Each round partitions all original shape-group members using only the earlier-round anchors, with exact incoming and outgoing context vectors. Promote only non-short, non-pointer-only full unique groups covering every supplied image. Reserve complete unique base, linked-text, similarity and first-round context coordinates (including short context groups); never reuse those coordinates for new assignments. First-round eligible context matches are seeds, not additions. No partial-image promotion or similarity/address anchor promotion. Up to eight rounds and 32 million candidate/context observations, with no partial JSON on work exhaustion. A round with no promotions marks convergence; reaching the round cap without that observation does not. Earlier reports remain unchanged. Provisional anchors are not semantic proof; an initially wrong correspondence can propagate, and a later observation does not revoke an earlier assignment.

Optional `--neighbourhood` enables `--iterate` and compares remaining non-short original signature groups using the nearest strictly preceding and following **initial** fixed anchor entries in each image. Require the same ordered anchor IDs, at most 4096 bytes to either anchor, one member per represented image, and no pointer-only member. Partition before filtering by distance or reservation. No address ordering tie-break, iterative promotion or changed-body comparison. Reserve all prior complete assignments (including short groups); additionally emit separate partial unique original-signature groups and non-overlapping partial bracket partitions, preferring whole-signature groups within this new section. Partial observations are not exclusive assignments relative to earlier optional partial reports; absence of a full match does not imply a region-exclusive function. Bound the pass to one million non-short member observations; refuse before output on exhaustion. Earlier output remains unchanged.

### R5900 ELF profile observations (Phase M2)

`ee_reference/r5900_elf_profile.hpp` exposes `elf::observe_r5900_header` and `elf::observe_r5900_section`. The first retains raw flags, ISA/machine/ABI fields, ABI2 and link bits, residual bits and a narrow EABI64/ABI2 executable profile. It does not change the broader parser or existing `r5900_flag()`. The second preserves raw section metadata, bounded names, name/type hints, flags and independent executable mapping outcome with original and mapped offsets. Supply a shared `elf::c_name_lookup` and bound the number of calls for aggregate inspection. DVP typed sections, NOBITS, compressed, empty and non-allocated/non-executable sections are not examined for linked code mapping. A name or mapping does not establish actual instruction content or calling convention. Existing CLI unchanged; M2 native fixture passed integrated Linux and sanitizer gates (157/157 each); Windows deferred.

### Linked ELF32 unwind observations (Phase M3, initial slice)

`ee_reference/eh_frame.hpp` exposes `elf::observe_eh_frame` on an explicit caller-selected byte span with linked virtual address and file offset. It reports CIE/FDE coordinates, raw encodings, alignment metadata, declared half-open PC ranges, unexamined CFI extents, optional raw personality/LSDA values and terminator/trailing-byte information. Version 1, ordinary aligned 32-bit records, empty/zR/zPLR augmentation, fixed-width 0x00/0x03/0x0b/0x1b PC encodings only. Absolute 0x0b preserves ELF32 location bits; signed range magnitudes must be positive. Zero raw locations, zero/unaligned/overflowing ranges and unsupported records fail closed with a section-relative error coordinate. Duplicate and overlapping ranges retained. Section and record limits capped at 16 MiB/100000; caller can reduce them. No CFI execution, dereference, relocation, mapping or function confirmation. No CLI change yet; raw reader Linux/sanitizer gates passed (158/158 each).

`ee_reference/linked_eh_frame.hpp` adds `elf::observe_linked_eh_frame` over an existing parsed R5900 EABI64/ABI2 executable. It distinguishes unavailable section names, missing metadata, and observed frames; rejects duplicate/invalid/unmapped sections, file offset disagreement, nonempty section-targeted REL/RELA and parse failure. The existing unique all-PT_LOAD word mapping corroborates each declared range without discarding unmapped rows. Section overlap/hint observations remain separate from segment mapping and do not establish EE instruction content. Per-call aggregate work cap 16 million units (section visits and conservatively charged segment/section comparisons), shared bounded name lookup and existing frame caps; caller may reduce limits. No dynamic relocation interpretation or section ownership. M3.2 Linux/sanitizer passed 159/159 each.

`ee-elf --eh-frame-json FILE` is an additive opt-in report using `elf::write_linked_eh_frame_json` in `ee_reference/linked_eh_frame_json.hpp`. Missing/unavailable names are successful explicit states; malformed, unsupported or exhausted inputs fail with diagnostic on stderr and no successful JSON report. File-offset fields are lossless decimal strings; declared linked coordinates, including 2^32 exclusive end, are exact JSON integers. Existing successful modes unchanged; CLI test passed Linux/sanitizer and local GCC, 28/28 private legacy comparisons byte-identical.

M3.4: the raw reader's optional `e_eh_pointer_width` argument defaults to caller-established 32-bit native width for compatibility. The linked adapter requires ABI2 or the unambiguous `.gcc_compiled_long32` marker (without `.gcc_compiled_long64`) for native-width encodings. For EABI64 without that evidence, only `zR` with explicit supported fixed 32-bit encoding is admitted; empty augmentation, zPLR and encoding 0x00 fail as unsupported. ELF32 alone does not prove EABI64 ILP32. This is a conservative format qualification, not ABI identification. No relocation application; width fixtures passed both active gates. See [M3 scoped acceptance](validation/phase-m3-acceptance.md).

Optional M5.3 library policy: analysis::e_ee_flow_policy::intraprocedural_annulled_candidates can be passed to inspect_ee_flow or inspect_ee_elf_flow. It inherits intraprocedural call-candidate behavior and adds only a possible not_taken edge (no delay execution) for seven reviewed scalar likely forms with missing or complex slots. Unresolved boundary and raw delay evidence remain intact; continuation reads use existing mapping and node budgets. Existing default and intraprocedural modes, CLI switches and interchange remain unchanged. This is bounded candidate evidence, not proved reachability; no syscall resumption or function promotion. See [M5.3 audit](analysis/phase-m5-zword-flow.md).

M5.4 additive startup evidence (ee_flow.hpp): observe_ee_startup_syscalls(flow) produces graph-local, nontraversed s_ee_startup_syscall_observation records for three exact PS2SDK startup conventions with unique observed ordinary predecessor and no known competing entry or slot context. observe_ee_elf_startup_syscalls(file, flow, max_mapping_work) requires an executable ELF, rechecks the pair and sets the optional continuation_executable_mapping flag. The supplied graph must come from the same image for linked qualification; the adapter verifies the pair, not the whole graph. No successor is added, and mapping does not establish BIOS return or whole-program reachability. No new CLI or interchange format. See [M5.4](analysis/phase-m5-zword-flow.md).

Optional primary numerical helpers in `<ee_reference/ee_sa.hpp>`: `specified_sa_setup_bits(word, source_low)` yields the semantic bit count for MTSAB/MTSAH; `specified_qfsrv_value(rs, rt, semantic_bits)` projects the low 128 bits of the shifted numerical concatenation with explicit low/high limbs, accepting setup-derived counts only. These functions do not expose the encoded saved SA representation, model MFSA/MTSA, modify GPRs, schedule or retire instructions. See [M6.3](analysis/phase-m6-zword-effects.md).

Optional `<ee_reference/ee_hilo.hpp>`: `specified_scalar_hilo(word, rs, rt, hi, lo)` returns an expected numerical result for twelve scalar multiply, multiply-add and divide forms, with separately preserved bank and optional low64 GPR destination. Input HI/LO limbs represent logical banks 0/1; rs/rt are caller-supplied low64 snapshots. Canonical reserved fields, sign-extended input words and nonzero divisor are required; undefined cases return explicit errors, not simulated exceptions. No asynchronous retirement or packed bank operations. See [M6.4](analysis/phase-m6-zword-effects.md).

Optional `<ee_reference/ee_memory_effect.hpp>`: `specified_integer_memory_effect(word,base_low32,rt,memory)` returns a little-endian numerical byte projection for 21 integer memory forms. Caller provides successful-access selected bytes in the aligned 16-byte window and source/old-destination GPR limbs. `memory_mask` is relative to `window_base`, `gpr_write_mask` and `gpr_store_source_mask` to numerical GPR bytes. For stores only masked payload positions are meaningful; do not write zero placeholders outside the mask. Optional destination is absent for stores and GPR0 loads. Unsupported/alignment errors are explicit; no memory access, actual translation, cache, device, exception or ordering simulation. See [M6.5](analysis/phase-m6-zword-effects.md).

Optional `<ee_reference/cop_memory_effect.hpp>`: `specified_coprocessor_memory_effect(word,base_low32,source,memory)` projects LWC1/SWC1 and LQC2/SQC2 after a caller-established successful access. Returns FPR/VU0 VF bank and index, selected memory mask relative to window_base, width, optional destination (numerical low-to-high words; FPR uses only word zero) and masked store bytes. FPR0 writable, VF0 canonical constant. Alignment refusal, unsupported opcodes separate; no usability/translation arbitration, actual access or timing. See [M6.6](analysis/phase-m6-zword-effects.md).

Optional `<ee_reference/ps2_boot.hpp>`: `ps2_boot::inspect(span<const uint8_t>)` observes a caller-supplied cooked 2048-byte primary ISO9660 tree, root SYSTEM.CNF, unique BOOT2 cdrom0 declaration and a contiguous selected target. Returns explicit status, optional primary descriptor offset, config/target record and extent coordinates, raw declaration bytes with config-relative and image-relative offsets, normalized declaration path and actual record spelling. The caller must supply cooked geometry and independently qualify/hash the selected executable bytes; no ELF validation, BIOS execution, complete filesystem scan or disc extraction. Bounded descriptor, directory byte/record, config and path depth limits; no raw, XA, multi-extent or alternate-tree mapping. No existing interface or interchange changes. [M9 audit](analysis/phase-m9-boot-provenance.md).

M9 final scope: path-local primary hierarchy only; exact explicit version spelling, unique unversioned match, ASCII case-folded comparison, no inferred missing version. Status values: resolved, missing_config, missing_declaration, missing_target, malformed, ambiguous, unsupported, resource_limit. Selected target present only on resolved. Extent LBA and data LBA distinguish attribute blocks; byte_offset() and byte_length give a half-open cooked-image byte interval. Limits: 256 descriptors, 16 MiB cumulative directory bytes, 65536 records, 2048 configuration bytes and 32 path components. Early ambiguity can stop before later malformed records; selected mapping is not whole-disc allocation validation. No cryptographic digest returned. [Final acceptance](validation/phase-m-acceptance.md).

Optional `--structural` implies `--neighbourhood`. Partition all eligible observations by identical nearest initial-anchor bracket and exact projected walk topology (node order, boundary, delay presence, edge kinds, delay execution and target ordinals; omit instruction words only). Require exactly one member per supplied image, different original shape groups, no pointer-only members, at most 4096 bytes to each anchor, and no earlier complete or neighbourhood complete/partial reserved coordinate. Partition before all these filters. Compare original non-NOP, direct-transfer-normalised words using the existing all-pairs minimum eight common words and 80% longer-body threshold; no promotion or partial structural matches. Separate caps: one million observations, 32 million charged projected-key words and 64 million DP cells (256 million for 512/1024 nodes). Invalid projection or exhaustion refuses before output. No prior report changes. Layout/topology and LCS agreement are provisional, not proof of identity.


Optional `--linear` implies `--structural` and adds a separate bounded graph-change pass. For a complete serialized walk of at most 1024 original nodes, contract ordinary non-entry linear nodes with unique incoming and linear successor, retaining transfer/indirect nodes, joins, non-linear edge destinations, entry and back edges. Preserve ordered edge kinds, delay presence and execution, target ordinals and external call placeholders in canonical retained topology; record removed-node counts separately per edge. This cannot preserve an independently reached delay-slot address alias or establish actual callee identity. Partition every bracketed observation by original fixed-anchor pair and exact contracted topology before filtering reserved, pointer-only, short or distant members. Require exactly one per supplied image, no previous complete/short or neighbourhood complete/partial/structural reserved coordinate, distance at most 4096 bytes to each anchor, at least one pair with nonzero contracted length difference, all-pairs maximum four removed-node differences per edge and sixteen aggregate absolute differences, and all-pairs minimum eight common non-NOP words and 80% longer-body similarity. Identical-length pairs may coexist within a changed group. No partial matching or anchor promotion. Independent limits: one million observations; 32 million charged key words (twice retained key length plus chain-vector length for each bracketed observation); 64 million similarity cells at 256 nodes, 256 million at 512/1024. Invalid projection or budget exhaustion refuses before emitting JSON. Existing report sections remain unchanged. These are conservative investigation bounds, not instruction edit distance or calibrated semantic confidence. Keep private executable inputs and reports private.


Optional `--outgoing-observations` implies `--linear` and adds diagnostic-only observations. Exact original structural topology and fixed-anchor bracket are partitioned before filtering; only ambiguous all-image parents with nonempty, fully resolved ordered external direct-call slots can produce candidates. Require exactly one member per image in a child, distinct original normalized shapes across at least two members, all preceding reservations, nonpointer and 4096-byte distance, and eight common non-NOP words/80% similarity for every pair. Unknown slots block the parent. Report distinct anchor count separately from repeated call slots. No assignment or anchor promotion. Bounds: 1 million observations, 32 million topology words, 32 million traversed slots, 32 million charged call-key elements, 64/256 million similarity cells. Refuse before JSON. Serialized call order is not dynamic execution order; matching anchor IDs do not prove actual callee identity. Diagnostic candidates are not included in accepted correspondence counts.
