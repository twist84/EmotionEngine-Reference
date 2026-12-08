# Disassembly interchange version 1

This is the read-only interchange contract emitted by ee-disasm --json.
It is independent of the C++ interface and repository release versions.
Consumers must reject unknown interchange versions and may ignore additional
fields. A selector identity is not an execution or legality claim.

## Common fields

- interchange_version: integer, currently 1.
- interface_version: integer, currently 1.
- source_schema_version: integer, currently 1.
- reference_version: package version string, currently 0.1.0.
- kind: instruction or vu_pair.
- pc: optional unsigned 32-bit byte address, null if absent. For VU
  pairs both words share the pair address.

## Instruction record

raw is an unsigned 32-bit word. status is recognized,
outside_observed_support, unknown or literal. identity, mnemonic,
domain and source are null when no selector matched. domain values are
r5900, cop2_macro, vu_upper and vu_lower. source is a source-inventory path
or semicolon-separated paths relative to the repository. support_status
is no_observed_rule, matches_observed_rules, outside_observed_rules,
or null for an unmatched selector. review_required and effect_hints
describe source observations; neither proves architectural legality.
destination_mask is a raw four-bit field or null. target is a direct
computed byte address or null, never an inferred indirect edge. text
and implicit_operands are display strings; not an assembler grammar.

operands is an ordered array of typed records. name, kind, access,
unit, components, address_update and text are strings. first, second
and component_bits each have integer lsb and width fields; zero width
means absent. raw is the extracted unsigned field (null if implicit).
immediate is a signed or unsigned encoded-unit value plus recorded
bias, or null. component is a fixed/extracted lane string or null.
width, effective_width and bias preserve reference metadata. Consumers
must not derive complete read/write sets from these partial observations.

Unknown and literal records retain raw, status, text and optional pc;
identity/mnemonic/domain/source/support/review/effects/mask are null
and operands is empty.

## VU pair record

unit is vu0 or vu1, control_bits is the raw upper word shifted right
27, upper and lower are nested instruction records (including their
version fields). The upper I bit selects literal data before lower
instruction decoding. VU PCs are byte addresses in the selected
micro-memory, not file offsets.

## Scope

This contract does not cover ELF and device inspector text output yet.
No IDA-specific types, SDK dependencies, database changes or execution
semantics are part of the interchange. The package is pre-1.0; pin the
reference revision for reproducibility. All numeric fields fit within
the exact integer range of ordinary JSON consumers.

## File batches

`ee-disasm --jsonl --pc ADDRESS ee|vu0|vu1 --file FILE` emits one
version-1 record per line, in file order. Input is raw little-endian
instruction bytes (EE words or VU lower/upper pairs), not an ELF
container. ADDRESS is required and aligned; the range must not cross
the EE 32-bit address limit or the selected VU micro-memory limit.
Incomplete words/pairs and batches above 65536 records are rejected
before output. On I/O failure a partial stream may have been emitted;
consumers must require a successful process exit. Empty files emit
zero records. No function discovery or instruction execution occurs.

## ELF function hints

`ee-elf --entries-json FILE` and `--calls-json` emit one object
with kind elf_function_hints, interchange_version 1, association
embedded_elf, hints and counters. Each hint includes evidence
(elf_entry, elf_function_symbol or direct_jal), address, optional
size (null means unknown), program_header, file_offset and name_hex
(raw ELF symbol bytes as lowercase hex, empty when absent).
Symbol hints preserve symbol_table and symbol_index; JAL hints
preserve source_pc and source_word. The counters rejected_entries,
rejected_calls, symbols_examined and words_examined describe the
bounded scan. No hash is emitted by the native CLI; a caller must
bind the result to its actual input image. A successful process exit
is required. This does not assert that a candidate is a function.

## Combined discovery bundle

The optional discovery_bundle.py adapter emits kind discovery_hints,
interchange_version 1, address_space ee_linked_virtual_byte, image_sha256
and image_size. Sources are indexed by each hint's source field. Source 0
contains native ELF evidence from a temporary file holding exactly the
hashed bytes. Optional source 1 retains CCC v15 evidence and its input
SHA-256, with caller_supplied_unverified association. Native names remain
name_hex (raw bytes); CCC names remain JSON text. All hints are sorted
by address and source, retaining separate aliases, sizes and evidence.
Neither a shared address nor the image hash proves ownership or that
the CCC database corresponds to this ELF. Consumers must reject unknown
versions and independently validate candidates before use.

## VU flow candidates

The two flow CLI modes emit version-1 JSON records of kind
vu_flow_candidates with unit, entry, optional launch_offset and
nodes. PC, delay_pc, direct_target and conditional_fallthrough are
micro-memory byte coordinates; words and delay_words contain lower
and upper unsigned raw words or null. boundary identifies the
reason traversal continues or stops. successors are candidate
ordinary-entry destinations, not proof of execution. An observed
direct_target can exist even when traversal stops at complex/missing
delay evidence. MSCNT emits kind vu_flow_unresolved_launch and
reason mscnt_requires_tpc. Require a successful process exit for the
complete stream. No input file hash is supplied by these CLI modes.

## DVP VU candidate

The selected-overlay modes emit a single version-1 object of kind
dvp_vu_candidate. It contains table_section, record_index, name_hex,
name_reference_raw, lma_raw, vma_raw, shadow_section, load_segment,
file_offset, size, unit, base and placement caller_supplied_byte_base.
Disassembly mode includes pairs (existing vu_pair records); flow mode
includes a nested vu_flow_candidates record. VMA is not normalized.
Input identity remains the caller's responsibility.

## EE flow candidates

`ee-elf --ee-flow-json FILE ENTRY [GP]` emits kind ee_flow_candidates,
version 1, entry, gp_seed (null if absent), and nodes. Nodes retain
pc, word, boundary, transfer, likely/link flags, delay_pc/delay_word,
direct_target, source_register, indirect_low_word_candidate,
defining_pc and successors. Each successor has target, kind and
executes_delay. Null means absent or unknown. An indirect candidate
is not a successor or verified transfer. No image hash is emitted;
bind the exact input externally. Addresses are linked EE virtual
byte coordinates, not physical addresses.

## GP candidates and mapped indirect hints

The ee_gp_candidates version-1 object contains conflicting_values,
symbols_examined and candidates with source (program_reginfo,
section_reginfo or symbol), value and table_index; symbol records
also carry symbol_index and name. Zero and duplicate values are
preserved. This is an inventory, not a selected GP. EE flow nodes
add indirect_executable_mapping (null when no candidate, otherwise
boolean for unique executable file backing). The candidate itself
remains untraversed and provisional.

## DMA, VIF and GIF interchange

`ee-hw --json dma|gif LOW64 HIGH64` and `ee-hw --json vif WORD [CL WL]`
emit a single object. With `--json`, the existing dma-chain, vif-stream and
gif-stream commands emit one object per entry in traversal order (JSON Lines),
then a device_stream_summary containing stream and entries. Require a
successful process exit and the final summary for streams; errors may leave
partial output without a summary. The existing input limits and text modes
are unchanged. All records have interchange_version 1 and evidence
reference_model: these are source-derived models, not hardware observations.

- dma_tag and dma_chain_entry: raw_low and raw_high are fixed-width
  lowercase 0x-prefixed 64-bit strings. id, name (nullable), qwc, pce,
  address, irq, spr and pinned_vif1_chain_supported retain decoded fields.
  Chain entries additionally preserve capture_base, tadr, tag_offset,
  payload_address, payload_size and payload_offset (null for zero bytes),
  next_tag (nullable), tie, terminal, stall_control and the active
  return_stack after the step. Addresses are byte addresses in the flat
  capture model; offsets and sizes are bytes. next_tag is arithmetic,
  not a guarantee of transfer or terminal TADR publication.
- vif_code and vif_stream_entry: raw, command, num, immediate, irq,
  name (nullable), unpack (nullable with id, name, source_bytes and
  defined_in_peer), cycle (null or raw CL/WL), payload (null or words and
  consumed_vectors). Stream entries add byte offset, next_offset and
  next_cycle. Unknown payload size is null, not zero.
- gif_tag and gif_stream_entry: raw_low/raw_high use the same lossless
  format; flg, name, nloop, prim, nreg_raw, nreg, eop, pre, payload_qwords
  and descriptors preserve the reference interpretation. Descriptors are
  in encoded order for PACKED and REGLIST; image modes have an empty array.
  Stream entries additionally carry byte offset and next_offset.

The reusable serializers are in `ee_reference/device_json.hpp`. No
hardware timing, arbitration, address translation or payload execution is
implied. The formats are additive to existing version-1 contracts.

## Register and device metadata interchange

`ee-hw --json` also accepts the existing gs-ad, gs-priv, layout, ipu,
sif, timer and mmio commands. Each emits one reference_model object
with interchange_version 1. Numeric 32-bit words and addresses are
unsigned JSON integers. The layout object is null when unavailable, or
contains source (relative to data/), name, width (bits), notes and fields.
Each field has name, lsb, width (bits) and value (fixed-width 0x-prefixed
64-bit hex, null if extraction is unsupported). All layouts are observations,
not assertions about hardware read/write legality.

- register_layout: requested_source, requested_name, raw_low, raw_high
  and layout. Unknown layouts return a nonzero exit even when a JSON
  record was emitted. Requested non-ASCII bytes are escaped individually
  as U+00xx, not interpreted as UTF-8; known identifiers are ASCII.
- gs_ad / gs_privileged: id (A+D selector or privileged byte address,
  respectively), value (64-bit hex), name (nullable), aliases and layout.
- ipu_command: raw, id, name, pinned_runtime_handler (nullable), layout.
- sif_header: raw (four 32-bit words in input order), psize, dsize, dest,
  cid, opt and name (nullable).
- timer_mode: raw and layout.
- mmio_address: address, name (nullable first SDK identity), names (all SDK
  matches), gs_privileged (nullable), observed_policy (nullable with name,
  policy, width_bytes, mask, notes and fields of mask/policy pairs),
  sif_mailboxes (matching name, side, ee_address, iop_address, syscall_id
  and observed_write). These policies describe pinned source observations,
  not complete hardware access semantics.

Unknown identities remain explicit. No register state is modified.

## Sparse MPG and VUTR capture interchange

`ee-hw --json mpg-stream FILE vu0|vu1 [CL WL]` emits a static_mpg_image.
`mpg-launches` with the same arguments emits static_mpg_launch records
in marker order, the final static_mpg_image and a device_stream_summary
whose entries count launch markers (not the final image). Both image
and launch records include unit, slot_count, commands, uploads,
written_pairs, known_pairs, overwritten_pairs, launch_markers,
sparse_fnv1a64 (non-cryptographic 64-bit hex), and slots. Each known
slot has pc (micro-memory byte address), lower, upper, command_offset,
payload_offset (capture byte offsets) and writes. Slots are in ascending
PC order; all omitted slots within slot_count are unknown, not zero.
The exact sparse content is the unit, slot_count and known PC/word tuples,
not the fingerprint alone. Launch records additionally include
command_offset, raw, command, immediate, name, candidate_pc and
entry_known. MSCNT has null candidate_pc and entry_known; it requires
runtime TPC evidence. Static markers are not proof of execution. JSON
launch output is bounded by the existing 4096 marker limit and a total
of 1048576 known slot records across launches; the final image is bounded
by the selected unit size. Failures may emit partial records.

`ee-hw --json vutrace FILE` emits vutrace_snapshot_summary records
with evidence trace_record, trace_version 3, unit vu1, index, packet_offset
(byte offset of P), pc (recorded micro-memory byte address),
tpc_raw_low and tpc_raw_high (64-bit hex), lower, upper, and nullable
load/store objects with address and size (raw recorded byte values).
A final device_stream_summary counts snapshots. The summary is not a
complete code or data identity and does not prove retired instructions,
hardware accuracy or control-flow edges. Only version 3 is supported.
Require successful exit and a final summary for all JSON Lines commands.

Native serializers: `ee_reference/vu_capture_json.hpp`.

## ELF inspection JSON Lines

`ee-elf --jsonl FILE` uses the strict ELF32 little-endian EM_MIPS
parser and emits an elf_header, program and section records (with
associated metadata, symbols or relocations immediately following),
then elf_inspection_summary. All records have interchange_version 1
and association embedded_elf. Require a successful exit and final
summary; malformed input may leave partial output. All serialized
ELF integers are exact JSON numbers; raw arbitrary name bytes and
the 16-byte identification array are lowercase hex without a prefix.

- elf_header: ident_hex, type, file_kind, machine, version, ehsize,
  entry, phoff, shoff, flags, phentsize, phnum, shentsize, shnum,
  shstrndx and r5900_flag. Version and header size reflect the strict
  parser's accepted values.
- elf_program_header: index, type, type_name (nullable observed label),
  offset, vaddr, paddr, filesz, memsz, flags, align.
- elf_section_header: index, name_offset, name_hex, type, type_name,
  flags, addr, offset, size, link, info, addralign, entsize, file_backed.
  NOBITS and NULL retain raw offset but are not file-backed.
- elf_symbol: section_index, index, file_offset (record location),
  name_offset, name_hex, value, size, info, other, shndx.
- elf_relocation: section_index, index, file_offset, domain
  (ordinary_elf or sony_module), offset_raw, info_raw, high24_raw,
  type, type_name, symbol_index, symbol_table and explicit_addend.
  Sony records never interpret high24_raw as a symbol index; both
  symbol fields are null in this domain. REL has null explicit_addend;
  RELA retains the signed addend. No relocations are applied.
- elf_reginfo: scope (program or section), index, file_offset,
  gprmask, cprmask (four raw words), gp_value. No GP is selected.
- elf_inspection_summary: programs, sections, symbols, relocations,
  reginfos, modules.

Offsets and sizes are byte quantities; virtual and physical addresses
are kept separate. Input is bounded by the CLI's 256 MiB limit; symbols
and relocations together are limited to 1000000 entries and repeated
section/symbol/module name bytes to 16 MiB before either text escaping or
hex encoding. Both text and JSONL inspection enforce the same aggregate
limits. A refusal returns nonzero; an earlier partial stream may exist.
The reusable
native entry point is `elf::write_elf_inspection_jsonl` in
`ee_reference/elf_json.hpp`. Ordinary text output and discovery/flow JSON
modes are unchanged. MDEBUG and DVP structured extensions follow separately.

## Sony module, IRX library and relocation-chain observations

The ELF inspection JSONL includes sony_module_metadata for each
recognized program/section module metadata record. Fields: scope,
index, file_offset, module_kind (ee or iop), name_hex, moduleinfo,
entry, gp_value, text_size, data_size, bss_size, version and erx.
erx is null for IOP or contains lib_addr, lib_size, stub_addr and
stub_size. Name bytes count toward the same inspection name budget.

`ee-elf --irx-libraries-jsonl FILE` scans the existing bounded executable
file-backed section ranges (or executable PT_LOAD ranges if no such
sections). It emits irx_library_candidate and irx_library_rejected
records, then irx_library_summary. This command requires IRX/IRX v2.
Every record includes interchange_version 1 and association embedded_elf.
A candidate has scope, range_index, file_offset, library_kind, magic,
name_hex, next_raw, version, mode, byte_size (including terminator),
entry_count and entries. Each entry has index, file_offset, ordinal
and either jump/delay_word (imports) or address_raw (exports).
Rejections preserve scope, range_index, file_offset, magic and reason.
The summary counts candidates, accepted, rejected and entries. It
counts each range observation separately; overlapping ranges are not
asserted to represent separate libraries. Existing per-candidate and
scan limits apply, plus 1000000 aggregate accepted entry records in both
text and JSONL scan modes. A refused candidate is not emitted; earlier
partial output may exist and the command returns nonzero.
Successful matches remain static candidates, not runtime resolution.

`ee-elf --sony-chains-jsonl FILE` emits sony_mhi16_chain for each
accepted Sony REL MHI16/ADDEND pair and a sony_chain_summary. A record
retains relocation_section, relocation_index, addend_index,
target_section, target_address, target_file_offset, first_address,
addend_raw and links (each address, word, file_offset, step_words).
The summary counts chains and links. Ordinary ELF produces zero chains.
A malformed pair, missing explicit file-backed target, cycle or work
limit fails without a final summary. No relocation is applied. Use
the base ELF JSONL to obtain the original relocation entries.

Native record serializers are in `ee_reference/sony_json.hpp`. Existing
human-readable scan and chain formats are unchanged within their limits.

## MDEBUG and DVP raw inspection

`ee-elf --mdebug-jsonl FILE` emits mdebug_header records for each
.mdebug section, then its procedure and local/external symbol records,
ending with mdebug_summary. Version 1 and association embedded_elf
apply throughout. Header fields: section_index, file_offset,
section_size, magic, version_stamp and tables (name, count,
file_offset, stride and bytes). Offsets are absolute file offsets;
unknown stride and unknown optimization byte size are null, not zero.
Procedures carry section_index, index, file_offset, address_raw,
symbol_index_raw, frame_size_raw, frame_register_raw,
return_register_raw and record_hex (the complete 52 bytes).
Symbols carry section_index, table (locals or externals), index,
file_offset, string_offset_raw, value_raw, bits_raw, type,
storage_class, index_raw, stabs_code (nullable) and record_hex
(12 or 16 complete bytes, including the uninterpreted external prefix).
The summary counts sections, procedures, locals and externals.
The combined record limit is 1000000; no stale-offset correction,
contextual string resolution or function ownership is inferred.

`ee-elf --dvp-jsonl FILE` emits dvp_overlay_table records
(section_index, file_offset, size and records), each followed by
dvp_overlay_record records, then dvp_overlay_summary. A record has
section_index, index, file_offset, name_reference, lma_raw, vma_raw,
strings_section (nullable), name_hex (nullable lossless bytes),
mapping_status and payload. A mapped candidate has payload with
shadow_section, load_segment, file_offset and size; otherwise payload
is null and mapping_status gives the reason. Linked-name and
file-backed mapping are separate: a known name can have no mapped
payload. Unlinked files never interpret raw references. Ambiguous,
missing or invalid string evidence is explicit; ambiguous or
non-file-backed mappings are not guessed. The summary counts tables,
records, mapped and unresolved. No VMA interpretation or VU placement
is inferred. Existing record/mapping work bounds apply with an
additional 16 MiB raw name output budget in text and JSONL, and shared
256 MiB logical name scan/comparison work accounting. Exhaustion returns
nonzero rather than misclassifying a candidate. Malformed tables and exceeded limits
fail without a summary. The existing explicit-placement DVP VU/flow
JSON commands and human-readable modes remain available.

Native serializers: `ee_reference/debug_json.hpp`.

## Explicit EE table candidates

`ee-elf --jump-table-json FILE ADDRESS COUNT absolute|relative [BASE]`
emits ee_jump_table_candidates with interchange_version 1,
association embedded_elf and evidence caller_selected_table.
ADDRESS and COUNT explicitly select a bounded word range; relative
requires the caller's BASE. Fields: encoding (absolute32 or
signed_relative32), table_address, table_program, table_file_offset,
relative_base (nullable) and entries. Every entry has slot_address,
slot_file_offset, raw (unsigned 32-bit), displacement (nullable signed
32-bit), target (nullable), status, target_program and
target_file_offset (both null without a successful target mapping).
Statuses are executable_mapping, address_overflow, invalid_range,
ambiguous and not_executable. Relative arithmetic rejects overflow
rather than silently wrapping; no architectural arithmetic is inferred.
All addresses and offsets are bytes; no table length, GP, function
ownership or actual JR/JALR use is inferred. Storage need not be
executable, but must be uniquely file-backed across all PT_LOAD
memory ranges. Each target is independently checked as executable.
The native API is `analysis::inspect_jump_table` in
`ee_reference/jump_tables.hpp`; default limits are 65536 entries
and 16000000 program-header mapping examinations.

### Guarded indexed switch candidates

`ee-elf --indexed-switch-json FILE ADDRESS [GP]` uses the same table
record with evidence indexed_guard_pattern and additional site_address,
site_file_offset, site_program, fallback, jump_pc, caller_gp (nullable),
and source_words (contiguous raw instructions in address order).
The narrow pattern requires SLTIU with positive signed immediate, BEQ
(either register order) to a separately mapped executable fallback outside the sequence, SLL
by two in the delay slot or after a NOP delay slot, LUI or ADDIU from
explicit caller GP, an optional same-register ADDIU after LUI, ADDU, LW,
an optional relative-target ADDU, JR/JALR and NOP. Register dependencies must
match, and the selected GP must not be overwritten by the guard or scale.
The count derives from SLTIU. This is a syntactic candidate, not dominance
or actual execution proof; individual invalid destinations remain visible.
The optional ADDU combines the loaded signed displacement with the original
still-live LUI/ADDIU or GP-derived base (not the address of the slot or the effective
table address); the result register must feed JR/JALR. The base may not be
clobbered by address calculation or load. The existing signed_relative32
interpretation rejects address overflow rather than modelling wraparound.
No inferred ownership, relocation application or GP selection is performed.

### Table data and relocation observations

Table reports additionally retain table_program_flags (raw ELF p_flags),
target_word and target_selector_status (nullable; selector status follows
instruction interchange). A decoded word is not proof that data is code.
Both explicit CLI table modes include relocation_status (complete, malformed,
work_limit), relocations_examined and relocations. Each observation
contains slot_address, relocation_section, relocation_index,
target_section, symbol_table, info, symbol_index, type (2, R_MIPS_32)
and explicit_addend (nullable). Only ordinary linked executable records
whose explicit allocated PROGBITS target section agrees with the
slot's file offset are correlated. Dynamic records without sh_info and out-of-range slots are not correlations.
The separate additive other_relocations array records all nonzero non-2
ordinary relocation types satisfying the same slot-address checks, including
REL32, GPREL32 and unknown selectors. It is a raw location correlation only:
no assumed field width, symbol resolution, pointer interpretation or
relocation application. Both arrays share the same limits and are cleared
on incomplete scans. R_MIPS_NONE is omitted.
The scan is bounded to one million examined records and 65536 matches;
failure clears partial observations, leaving the base table result intact.
Complete means the scoped scan finished, not that every possible
relocation or pointer was examined. Raw symbol indices remain unresolved;
no relocation is applied and no linked REL word is treated as an addend.


### Bounded switch scanning

`ee-elf --scan-switches-jsonl FILE [GP]` emits existing guarded indexed
switch candidate records followed by one `ee_switch_scan_summary` (version 1).
The scan visits only allocated executable PROGBITS sections with a consistent,
unique file-backed executable mapping; sectionless files yield no sites.
Duplicate site addresses are suppressed. The summary reports sections_examined,
sections_rejected, words_examined, sites, entries and complete. Complete means
the scoped scan finished, not that every switch or code region was recovered.
Default limits: 4 million scanned words, 4096 sites, 65536 total entries and
16 million conservative mapping-work units. A limit failure emits no records.
Per-site relocation correlation is deliberately omitted in the bulk scan;
use explicit site inspection to obtain it. Caller GP is never inferred.


### Section evidence for selected tables

Explicit table and switch inspection additionally report section_status
(complete or work_limit), sections_examined and section_observations.
Each observation contains slot_address (null for the complete table range,
otherwise the slot identifying a mapped destination), section index, raw
type, flags, address, size, offset and relation. All overlapping allocated
sections are considered, with consistent, partial_overlap,
file_disagreement, non_file_backed and invalid_range relations. SHF_EXECINSTR
and SHF_WRITE are raw metadata, not code or mutability proof. No section
match is not a rejection. The default aggregate limits are one million
section visits and 65536 observations; limit failure clears observations.
Bulk scans omit these optional observations to bound aggregate work.


### Target data observations

Selected-table modes additionally emit data_status (complete or work_limit)
and target_data_observations. Each representable target is independently
checked for a unique aligned file-backed mapping without an executable
requirement. Records contain slot_address, target, nullable mapping_error,
program, file_offset, program_flags, first_word and path_like_bytes.
The latter is the length excluding NUL of a restricted ASCII path-like
prefix (directory separator, alphanumeric extension, NUL within 128
bytes), or null. Its complete word-rounded byte range must map uniquely
to the same file bytes. The lexical hint may occur inside executable
storage; no target status is changed and no actual asset classification
is attempted. Limit: 16 million mapping-work units (two mappings charged
per representable target); exhaustion clears the optional observations.
Bulk scanning omits these additional per-table observations.


### Scoped discovery evidence envelope

The optional standard-library adapter integrations/discovery_evidence.py
produces a new kind discovery_evidence, interchange_version 1, without
changing discovery_hints or any native kind. The images array records
kind, exact input size and SHA-256. Sources have stable bundle-local id,
kind, image index (subject), input index (source bytes), address_space,
association, scope and records (original unmodified native or CCC report
objects). ELF sources are evaluated against one immutable temporary
snapshot: entry/call hints, GP observations, caller-selected EE flows,
optional switch scan and raw DVP descriptors. GP is caller-supplied or
null; metadata does not select it. DVP raw fields are not VU addresses.
CCC is independently hashed and caller_supplied_unverified. Duplicate
source scopes and conflicting records remain independent, including
ordinary/delay distinctions in original graphs. This is evidence
composition, not CFG or ownership fusion. The adapter trusts the
explicit local executable, checks native kind/version and JSONL summaries,
and limits source count, aggregate report size and per-process runtime.
A failed source aborts the bundle rather than silently omitting evidence.


The envelope additionally supports MPG launch snapshots and VU flow from
one separately hashed VIF stream. Source scope records the unit, initial
cycle, and image_records (image index, original report record index and
nullable launch byte offset). A final image has null launch_offset.
Each sparse_vu_image identity stores unit, slot_count, known_pairs and
SHA-256 of the ASCII domain tag ee-reference:sparse-vu:v1 followed by a
NUL, unit byte (0/1), little-endian uint32 slot count, then each slot in
ascending PC order: byte 0 for unknown, or byte 1 followed by lower and
upper uint32 little-endian words. Known zeros differ from unknown.
Equal sparse identities do not merge distinct launches. Original
snapshots retain upload provenance and overwrite counts. Flow reports
are associated by exact launch offset, selected entry and unit; known
ordinary/delay words must agree with that sparse image. MSCNT remains
unresolved. Static capture observations do not prove execution.


Selected placed DVP flows attach a sparse_vu_image identity using the
exact ELF payload bytes, caller unit and byte base. Source kind dvp_flow
references the derived sparse image and the original ELF input separately.
Scope retains table/record indices, unit, base, entry, file offset, size
and caller_supplied_byte_base placement; association is
caller_supplied_placement. Native ordinary/delay words are checked
against the payload; unknown slots remain unknown. Earlier development
commit a543531f accidentally encoded textual escape markers rather than
single-byte tags; canonical encoding is now covered by known-answer tests.


### Recorded VU code evidence

`ee-hw --json vutrace-images FILE` is a separate additive mode. It emits
vutrace_code_image records (trace_version 3, unit, image_index,
snapshot_index, full little-endian code_hex) only when the complete
recorded 16 KiB code image differs from the preceding snapshot.
Snapshot summaries add code_image_index in this mode only. Final
device_stream_summary counts snapshots, not image records. Limits:
one million snapshots, 4096 code-image changes including the first.
The discovery adapter attaches the input trace SHA-256 and canonical
fully-known VU1 identities, verifies ordering, packet offsets and
recorded words, and preserves recurring image identities as separate
occurrences. Recorded snapshot state does not imply retirement or
pairing with a static launch. Existing vutrace output remains unchanged.


### EE runtime transfer and shared-body observations

The optional --ee-transfers adapter accepts one normalized JSON object:
kind ee_transfer_observations, interchange_version 1, elf_sha256
(declared linked ELF subject), and transfers in input order. Each transfer
contains uint32 source_pc, source_word, source_register and nullable
uint32 target. Only exact JR/JALR selectors and matching source registers
are accepted. The adapter preserves duplicates, missing destinations,
unmapped/ambiguous targets and source-word disagreements; it independently
maps source and target against all linked PT_LOAD memory ranges. A matching
declared SHA-256 and source word are not proof of a complete runtime
image identity. The trace input is independently hashed, association is
caller_supplied_unverified, and no new transfer is executed or traversed.
This is a normalized consumer input, not a parser for any particular
emulator or recompiler log. The adapter rejects malformed selectors,
misaligned source PCs and mismatched declared ELF identities.

The optional --shared-bodies source records overlap between selected EE
flow graphs, using original source and node indices, selected entry,
ordinary/delay role and raw word. Records include distinct ordinary
entries, ordinary_delay_overlap and conflicting_words. Duplicate
observations remain visible; repeated analysis of one entry is not
evidence of multiple owners. Neither graph overlap nor the trace
adapter assigns ownership or promotes hints to accepted edges.


### Discovery envelope validation

The standard-library validator integrations/validate_discovery_evidence.py
checks the version-1 envelope, bounded image/source tables, source kinds,
association and coordinate spaces, native report kinds/versions and
summary counts, source/image references, retained MPG and VUTR sparse
identities, MPG flow association, DVP placement ranges, and shared-body
node references. Generation invokes the same validator before output.
Pass --elf FILE to verify the primary SHA-256 and recompute placed DVP
sparse identities and check flow words against the original ELF.
Without original input bytes, raw input digests remain claims. This is
envelope and selected cross-record validation, not a full validator of
every nested native format or proof of runtime identity/ownership.

### Selected ERX ranges

`--erx-ranges-json FILE section|program INDEX` emits one version-1
`erx_range_observations` record with embedded ELF association, scope/index,
library and stub objects containing address_raw, size, status, nullable
section and file_offset. Only section_match provides a file offset.
A match is not a runtime address or parsed library record. No implicit
selection between program and section metadata is made.

### Intraprocedural candidate flow

`ee-elf --ee-intraprocedural-json FILE ENTRY [GP]` emits `ee_intraprocedural_candidates`, interchange version 1. Node fields match `ee_flow_candidates`. Each successor additionally has `traversed` (false for call_target, true for walked edges). `call_return_candidate` is a possible PC+8 continuation after a linking transfer, not proof of a returning callee; `executes_delay` describes the associated call's original delay. Conditional calls retain separate not-taken and possible-return successors even if their target PCs coincide. Legacy `--ee-flow-json` output is unchanged. Neither kind claims exclusive ownership.

## EE entry pattern hints

`ee-elf --entry-patterns-json FILE` emits the distinct kind `ee_entry_pattern_hints`, interchange version 1, using the ELF function-hint field layout. Evidence is `stack_frame` (source PC/word is bounded in-frame RA save) or `leaf_return` (source PC/word is exact JR RA). Size is null, names empty, no symbol indices. The words counter counts mapped section words; rejected_entries counts eligible sections rejected for mapping, rejected_calls and symbols_examined are zero. No legacy ELF/symbol/JAL entries are included. A successful report is a bounded syntactic observation, not a function inventory.

## EE pointer entry hints

`--pointer-entries-json FILE` emits `ee_pointer_entry_hints`, interchange version 1. Each raw_pointer occurrence has address (raw 32-bit slot value), target program_header, file_offset and target_word, source_section, source_program, source_address and source_file_offset. Optional run_address and run_words describe a contiguous same-section accepted run of at least three slots containing at least two distinct target values. Counters sections_examined, sections_rejected, words_examined, mapping_rejected, selector_rejected and pointer_runs are separate; zero or unaligned source words do not count as mapping attempts. No implied function size, table consumption or validated registration. Legacy modes unchanged.

The pointer report also contains `families`, an array of fixed_stride_pointer_family records with source_section, source_program, first_slot, first_file_offset, stride_bytes and rows. Each chain is maximal for its stride and contains at least three accepted non-array slots and two distinct targets. Empty arrays are explicit. Overlapping interpretations are retained; no record origin is inferred.

## EE entry audit

`--entry-audit-json FILE` emits `ee_entry_audit`, interchange version 1, with address-sorted records and retained/withheld/conflicts counts. Records contain address, occurrence counts elf_entries, symbols, calls, frames, leaves, pointers, array_slots, family_memberships; section counts executable_sections, data_sections, section_conflicts; disposition (retain_candidate, withhold_data_hint or conflicting_evidence); mapped program_header/file_offset/first_word and optional path_bytes/text_bytes lengths (excluding NUL). All records remain present even when withheld; counts describe provisional evidence, not verified function boundaries. No raw text or ownership is inferred. Existing modes remain unchanged.

Mixed-section opt-in modes: `--mixed-pointer-entries-json` emits `ee_mixed_pointer_entry_hints` with the pointer report fields plus per-occurrence source_flags; `--mixed-entry-audit-json` emits `ee_mixed_entry_audit` with the audit fields plus mixed_pointers and boolean pointer_only. Both include the original non-executable sources and additionally WAX allocated PROGBITS, not plain AX. Version 1; legacy modes unchanged. Pointer-only means absence of other entry-evidence categories, not a rejection or proof of code.

The mixed audit additionally reports pointer_flow (not_examined, return_candidate, unresolved_transfer, incomplete_flow, node_limit or no_return) and pointer_flow_nodes (zero for unexamined or refused walks), with summary counts pointer_returns, pointer_unresolved, pointer_incomplete, pointer_node_limited and pointer_no_return. Only retained pointer-only candidates receive bounded intraprocedural inspection (64 nodes); original dispositions remain unchanged. This is corroborating structural evidence, not function acceptance.

Mixed audit records additionally contain `pointer_boundaries` with counts `returns`, `unresolved`, `unknown_selector`, `recognized_stop`, `missing`, `missing_delay`, `complex_delay`, `undefined_link` and optional `first_incomplete_pc`, `first_incomplete_word`. The first is the lowest incomplete node PC (transfer PC for delay failures); word omitted if missing. Counts are zero for unexamined/refused walks. Aggregate classes unchanged.

## EE entry relationships

`--entry-relationships-json FILE` emits `ee_entry_relationships` (version 1), with independent retained mixed-audit walks, entry, node_limited, ordinary, delays, shared_ordinary and shared_delays counts; optional thunk_transfer, thunk_indirect and mapped thunk_target. Relations contain from/to entry addresses and kind ordinary_entry or delay_entry. Summary counts ordinary_pcs, delay_pcs, combined_pcs, shared_ordinary_pcs, shared_delay_pcs and node_limited are separate. Node-limited walks have zero memberships. No ownership assignment, inferred function sizes or actual tail-call semantics. Global exhaustion fails rather than returning partial reports.

`--indirect-evidence-json FILE` emits `ee_indirect_evidence` version 1, loads (start/load_pc/jump_pc/link, source mapping, table program/flags, slot), switches (start/jump_pc/fallback/table address/encoding/optional relative_base/table mapping flags/slots), and scan counts. Slot records contain slot_address/file_offset, raw/status, optional target, target mapping/word/recognized_selector when available. All are linked-image observations, including invalid targets; no runtime edge or function acceptance implied. Existing switch/entry modes unchanged.

Entry relationship walks may additionally expose `thunk_slot`, `thunk_linked_raw` and `thunk_linked_target` (only mapped) for an exact pointer-load thunk; these do not imply a constant runtime register target. `--indirect-target-audit-json FILE` emits `ee_indirect_target_audit`, version 1, unique sorted address records with loaded_slots, switch_slots, relative_slots, raw_pointer_slots, array_slots, family_slots, first_word, recognized_selector and optional entry_disposition. Slot counters count occurrences; absolute corroboration requires the exact source slot/target pair. Summary mapped_slots, invalid_slots, existing_entries, retained_entries and additional_targets distinguish observations from accepted discovery candidates. No automatic seed changes.

The opt-in stack-frame evidence now includes bounded interleaved setup and normal conditional RA-save delay patterns; evidence names and field meanings remain unchanged. Existing legacy ELF/symbol/JAL scans unchanged.

The private regression runner reports review_profiles.selector_stop_only with review and remaining overlap summaries, selected from retained pointer-only incomplete flows whose sole recorded boundary reason is unknown_selector. This is an alternative comparison, not a change to the native audit or candidate acceptance. Optional private_residuals.selector_stop_review lists addresses locally. Nonrecognized selector does not prove architectural invalidity or data.

The entry-pattern mode adds the evidence value `tail_stub` for the narrow mapped argument-setup tail shape; source_pc/word identify the J instruction, size remains unknown. Audit records add `tail_stubs` as a distinct source count. Existing evidence values and legacy ELF/call modes unchanged.

The opt-in `leaf_return` evidence additionally includes bounded branch-free integer memory/shift leaf patterns at aligned padded return/jump boundaries. Same field semantics and source return PC/word; no ownership or ABI claim. Original ALU-only patterns preserved.

Entry audit records may also include `identifier_bytes` (length excluding NUL) for a restricted, independently mapped ASCII identifier-like prefix, with existing path/prose hints taking precedence; no disposition change. The private runner adds review profiles `identifier_stop` and `selector_or_identifier_stop`, with optional `private_residuals.identifier_stop_review` address list. These are alternative comparison sets, not authoritative filters or code/data verdicts. Existing selector review and native entry sets unchanged.

The private runner adds `pointer_storage_context` (any_slot, array_slot, family_slot overlap summaries), `independent_entry_context` (ordinary_entry and delay_entry observations from non-pointer-only retained walks), and review profiles `pointer_storage_stop`, `structured_pointer_storage_stop`, `combined_stop_review`. Optional local residuals include `pointer_storage_stop_review` and `combined_stop_review`. Source storage must match candidate program and file offset; family identity additionally matches section. Profiles are independent comparison sets, not changes to native discovery or ownership.

Mixed audit pointer_boundaries adds selector_unknown, selector_outside_support, selector_literal, stop_transfer_fields, stop_exception_effect, stop_system_context and stop_other. The three selector counts sum to unknown_selector, the four recognized reason counts sum to recognized_stop; candidate-level summaries can overlap. No aggregate semantics change. The private runner adds candidate_evidence_tiers (disjoint retained candidate groups) and unreviewed_incomplete_boundaries (overlapping reason groups). Tiers are evidence categories, not probabilities or a selection policy.

The audit may report small_scalar_words=8 for a uniquely mapped bounded small-integer prefix; existing dispositions and counts unchanged. The private runner adds extended_review_profiles.scalar_stop and combined_with_scalar, with optional local residual lists scalar_stop_review and combined_with_scalar_review. These are advisory alternatives; original review_profiles and candidate_evidence_tiers remain unchanged.

### Candidate review export (version 1)

`integrations/discovery_review.py` emits `ee_candidate_review` with linked virtual byte addresses, ELF size/SHA-256, executable SHA-256, caller-attested reference revision, sorted unique `records`, disposition/tier counts and original/extended review counts. Each record has address, disposition, review_flags (selector/identifier/storage/structured_storage/scalar), storage_context, incoming_context, source counts, pointer_flow, optional program_header/file_offset, and tier only for retained candidates. All native dispositions preserved. Original tiers use combined review without scalar; extended review includes scalar. No archived comparison input, raw instruction words, owner assignments or candidate deletions. Keep address-bearing private reports local.

### Object-dependent indirect dispatch observations

`--object-dispatch-json FILE` emits `ee_object_dispatch`, interchange version 1, separate from existing indirect and candidate reports. Sites contain jump_pc, jump_word, source_register, root_register, link, target (always null), and ordered dependencies (pc, word, base_register, result_register, signed offset, kind load32 or copy). Scan summary gives words_examined and sections_rejected. All PCs use linked virtual byte addresses. These lexical two-load slices are provisional and do not establish an object type, memory value or runtime destination.

### Table installation and offset-compatible dispatch

`--vtable-evidence-json FILE` emits `ee_vtable_evidence`, version 1. Stores include start/store_pc, receiver_register/receiver_offset, table_address, source_section/source_file_offset, table_section/table_program/table_file_offset, table_section_flags/table_program_flags, run_address/run_words and raw words. Shapes group jump_pcs by signed receiver_offset/table_offset. Slots reference zero-based store_index and shape_index, with slot_address, slot_file_offset, linked_target and runtime_target (always null). Offsets are byte offsets; addresses are linked virtual bytes. Summary words_examined, sections_rejected, ambiguous_bases, pointer_runs and pointer_families. Shape compatibility does not imply a common object, actual table layout, execution or a runtime edge. Writable flags describe linked mapping, not runtime mutability proof.

`ee_vtable_evidence` stores additionally report `prefix_words` (empty for exact/interior run bases; [0,0] for independently mapped prefix observations). `table_file_offset` refers to the actual materialised table base, not necessarily the run start. `words` includes every intervening word in the bounded SW value slice. Linked slot targets and unknown runtime targets are unchanged.

### Structural table-family observations

`--vtable-families-json FILE` emits `ee_vtable_families` version 1, layouts sorted by base, with run_address, section, store_indices (zero-based positions in the same-image default `ee_vtable_evidence` stores array), receiver_offsets and methods (nonnegative byte offset and linked_target). Relations reference zero-based first/second layout indices, shared, distinct_shared, different, shared_offsets and different_offsets; comparisons counts pairs examined after receiver-offset and same-run filtering. No runtime edges, object type or inheritance labels. Missing offsets do not count as differences. See discovery documentation for the bounded structural comparison criteria.

### Static pointer assignment observations

`--pointer-assignments-json FILE` emits `ee_pointer_assignments` version 1. Slots sorted by linked virtual byte address: address, program, optional file_offset/linked_raw (null for not fully file-backed), runtime_value (always null), jump_pcs (known indirect-load consumers), distinct_values, conflicting_values, unknown_values and stores. Store records carry pc, raw word, base and optional value constant records (low-word value and ordered definition_pcs), executable_candidate and target_word (null if unmapped). Linked bytes are not runtime assignments. Summary words_examined, sections_rejected, known_bases, stores (retained), indirect_slots (unique writable slots), nonwritable_indirect_slots (load occurrences rejected by writable mapping). Stores without mapped executable values remain in retained slots; unrelated non-code-only slots are omitted. No runtime target, registration execution, or completeness claim.

`ee_pointer_assignments` additionally reports `consumers` per slot: jump_pc/jump_word, load_pc/load_word, source_register, legacy (same slot/jump pair as original contiguous indirect scan), base constant record and ordered copy_pcs. `jump_pcs` now includes the union of legacy and bounded consumers; `indirect_slots` counts unique writable slots in that union, `legacy_indirect_slots` preserves the original count, `bounded_consumers` counts writable bounded lexical sites and `additional_consumers` excludes matching legacy pairs. Nonwritable_indirect_slots remains the original legacy rejection count. No runtime destination inference.

### Optional runtime transfer correlation

Version-1 `ee_transfer_observations` accepts optional per-event `receiver` (register 0–31 and nullable low-word value, sampled for the first load) and `memory_reads` (up to 16 ordered unique aligned load_pc, aligned address and nullable uint32 value records). These are caller-supplied observations; no actual runtime memory is read. Existing records without optional fields are unchanged. `--correlate-ee-transfers` requires `--ee-transfers` and runs four native scans on a single exact ELF snapshot: object dispatch, table installations, table families and pointer assignments. The transfer evidence record retains `static_reports` and per-event `static_correlation`. Correlation is gated on exact linked source PC/word/register agreement; observed first/second addresses and target values are compared independently with nullable booleans. A table-slot match requires the observed table base and exact dispatch shape/slot; family shared/different counts are structural. A pointer assignment match requires the exact linked consumer PC/word/register and compares observed destination to mapped assignment values; absence is not proof of impossibility. Unknown, contradictory and duplicate observations remain distinct. No inferred runtime edge, coverage or object identity. Validator checks event structure, supplied ELF mappings and recomputes correlations against retained static reports; it does not independently rerun native scans or authenticate the caller's runtime observations. Existing non-correlated version-1 inputs remain supported.

### DOT projection

`integrations/discovery_dot.py` accepts supported version-1 JSON reports or an explicitly selected single report from a discovery evidence bundle. DOT is a presentation projection, not an interchangeable replacement for native JSON. Ordinary flow PCs and associated delay words remain separate in labels; EE nontraversed call targets/possible return continuations remain dashed. Structural family edges are directionless, candidate targets and caller-supplied observations are labeled provisional or unauthenticated. Unknown destinations and duplicate runtime events remain explicit. Graph identifiers are generated, strings quoted, and size limits refuse rather than truncate. Existing JSON schemas and discovery algorithms are unchanged.

Family DOT projections support an independent signed receiver-offset filter on both endpoints, in addition to the table slot offset. Runtime evidence DOT includes a static comparison node when the retained observation carries `static_correlation`, keeping nullable consistency checks separate from the reported target.

### Ordinary REL halfword observations

`--mips-rel-halves-json FILE` emits `mips_rel_half_observations`, version 1, address_space `elf_section_relative_byte`, records in relocation-section order with relocation_section/index, target_section, symbol_table/index, offset, raw info/type, association, nullable file_offset/word/partner_index/ahl. Adjacent pairs have reciprocal partner indices within the same relocation section and equal modular AHL. Other association values: unmatched_hi, orphan_lo, invalid_site, special_gp_disp; no guessed addends. Summary examined, rela_skipped, pairs. Only ET_REL; no symbol resolution or image writes. RELA is not interpreted as REL.

`--mips-rel-extended-halves-json FILE` emits `mips_rel_extended_half_observations` version 1 with the strict fields intact and per-record `extended` (status, high_indices, nullable low_index/ahl/signed_low). Indices refer to the same relocation section. Consecutive-high low rows list all associated highs; high rows reference the shared low and own AHL. Orphan prior-high rows reference the last high only when the preceding run has equal high fields. Statuses: unresolved, adjacent, consecutive_high_run, rejected_high_run, orphan_initial_low, orphan_prior_high, orphan_ambiguous_high, orphan_unknown_high. Summary repeated_runs, repeated_highs, rejected_runs; strict pairs remains unchanged. No claim of general linker association.

Extended orphan context is invalidated by repeated sites or intervening relocation types; no inferred AHL is reported for such an orphan. Strict CLI remains independently evaluated.

`--mips-gp-disp-json FILE SECTION BASE GP` emits `mips_gp_disp_observations` version 1 for ordinary ET_REL, with explicit target_section, placement_base, gp, placement_source caller_supplied; pairs retain relocation section, hi/lo indices, symbol table/index, section-relative offsets, caller-placed addresses, original words, AHL, modular value and projected words. Named unmatched halves remain in unresolved with raw relocation identity/offset/info/nullable word. Examined counts all strict relocation records. No writes or inferred GP; only the supplied section is projected.

`--mips-field-json TYPE RAW S P EA G L MODEL` takes only caller-supplied unsigned 32-bit terms (no ELF file). Emits `mips_field_projection` version 1 with input terms, model (`local`, `external`, `pc16-scaled`, `pc16-unscaled`), modular value, projected raw storage, mask, alignment, signed/unsigned 16-bit fit flags (scaled word-range for PC16), nullable decoded_jump_target/jump_region_matches. Fit flags are arithmetic observations, not generic linker acceptance; for R26 inspect alignment and region separately. Unsupported type/model combinations refuse. Signed deltas are provided as 32-bit two's complement. R16 raw must fit 16 bits. Local means STB_LOCAL/STT_SECTION. No ELF mutation, symbol lookup or GOT allocation.

`--mips-local-got-json FILE REL_SECTION INDEX DEST GP SLOT SLOT_VALUE` emits `mips_local_got_projection` version 1. Selected REL section and GOT record index, subsequent LO index, target/symbol identities, original offsets/words, AHL, caller destination/GP/slot address/value, required_page, got_delta, projected_got/lo, slot_aligned, delta_fits_signed16 and page_matches. Caller terms are unverified. Invalid association refuses; mismatching supplied page or unrepresentable delta retains projection with false flags. No allocation or image writes.

Initial R3.5 provider policy is a native-only projection over the existing ERX binding observations. No version-1 JSON schema changed. A future interchange must preserve full 64-bit opaque provider identities losslessly, caller policy, raw version values, excluded and ambiguous records and unresolved words.

### ERX caller provider-policy interchange

`--erx-provider-policy-json REQUEST` takes whitespace-separated ASCII tokens in this order (line breaks are optional):

```text
ERX_POLICY_V1 POLICY
HEADER_WORD_0 ... HEADER_WORD_7
IMPORT_NAME_HEX SLOT_ADDRESS SLOT_WORD_0 SLOT_WORD_1
ACTIVE_COUNT ACTIVE_ID ...
PROVIDER_COUNT
PROVIDER_ID RECORD_ADDRESS NAME_HEX VERSION_RAW STOP WORD_COUNT WORD ...
```

Repeat the last line for every provider. Numeric tokens are unsigned decimal or 0x-prefixed hex, 32 bits except provider/active identities (64 bits). Names are nonempty 1–256 byte hex strings without NUL. POLICY is ignore, exact_low16 or exact_raw; STOP is sentinel, next_marker, range_end, truncated or word_limit. Header words are little-endian raw stub words. Limits: 16 MiB input, 4096 providers and active IDs, 1000000 total export words. Trailing tokens, duplicate active IDs, malformed header/slot/name/count or invalid policy refuse without output. Input provider record contents, stop reason, addresses and active state are caller-supplied observations; not independently read from an ELF or authenticated.

Output `erx_provider_policy_observations` version 1 preserves policy_source (caller_supplied_unverified), version_policy, name_hex, stub_header_words, slot_address/words, ordinal, import_version_raw, active_providers (decimal uint64 strings), provider_count, status, matching_records, nullable unique_candidate (index within candidates), and all byte-exact matching candidate records in input order (provider_index into input, provider decimal uint64 string, record_address, version_raw, low_version_equal, active, version_matches, status, nullable raw_word). Multiple records remain ambiguous regardless of completeness. Unique nonzero word is not a verified callable target or a real loader selection. Keep the original request for complete evidence, including nonmatching providers.

## Scalar encoding audit (opt-in)

`ee-disasm --encoding-audit-json ee WORD` emits kind `ee_encoding_audit` with the standard version-1 envelope, raw uint32, selector status, nullable domain/mnemonic, nullable primary evidence (manual, edition, representative printed_page, scope, uint32 mask/value) and nullable coverage (overlapping uint32 evidence masks and conflict flags). Primary pages identify a representative diagram; aggregate forms CACHE, PMFHL, MFC0/MTC0 report only common fixed bits. Context-independent word observations are fixed_fields, branch_link_source, packed_shift_range, register_jump_source (matches/outside/no_observation), nullable pmfhl_format (0–4), cop2_interlocked (boolean) and cop0_transfer (status, bank, rt, index, write). Null is absent or unestablished, not a negative hardware assertion. A PMFHL word matching common bits may still have no specified format. COP0 transfer recognition does not establish register access legality. Unknown and COP2 macro words have no scalar primary/coverage evidence. No execution context is inferred. Legacy disassembly modes and schemas are unchanged.

### Scalar inventory and explicit context

`ee-disasm --encoding-inventory-json` emits `ee_encoding_inventory` (version 1), with summary counts for scalar leaves, primary/individual/aggregate patterns, EE-ISA/EE-VU rows, appendix-reconciled patterns, missing primary evidence, selector/peer conflicts, unclassified leaves and canonical mismatches. Records are in stable native inventory order, each with identity, selector_value and a nested canonical word audit. The audit additionally reports identity, primary.appendix_reconciled (ADDI diagram conflict), and fcr_index (CFC1/CTC1 restriction, otherwise no_observation). Aggregate rows and peer conflicts are not hardware legality verdicts.

`ee-disasm --encoding-context-json ee WORD [--delay-slot yes|no] [--base WORD]` emits `ee_encoding_context` (version 1), raw word, nullable caller inputs in_delay_slot and base_low32, delay_slot_placement, nullable sync_class and nullable memory_address (effective, translation_address, alignment_fault). Only reviewed JR/JALR/SYNC placement observations are exposed; no inferred delay slot or base register state. Base is the caller's low 32-bit register value, GPR0 is handled explicitly by the address projection. No memory access, privilege, translation result or exception delivery is inferred. Duplicate/malformed options rejected. Existing disassembly interchange unchanged.

### Primary hardware register inventory

`ee-hw --json primary-inventory` is an additive single-object version-1 mode (`kind: primary_hardware_inventory`, `evidence: primary_specification`). `count` equals the length of `registers`. Rows identify domain, name, optional instance, location and explicit space (`ee_mmio`, `gs_ad`, `gs_privileged_index`), manual ID and edition, printed page range, nullable documented/read/write masks, access, register width, stopped/pause context and prescribed write bits; `width_conflict` indicates a recorded diagram/prose conflict. Masks are fixed-width 64-bit hexadecimal strings or null (unknown/not separately established). A zero mask is not null. GS indices are not byte addresses. This scoped inventory does not assert bus access legality, physical state transitions, timing or full device coverage. Existing JSON and JSONL modes remain unchanged.

### Primary VU/COP2 context inventory

`ee-disasm --primary-vu-inventory-json` emits the independent version-1 envelope, kind `primary_vu_inventory`, evidence `primary_specification`, manual EE-VU, edition 6.0. Stable arrays: 32 CCR indices with nullable metadata (five reserved), four EE byte memory windows, 60 unit/prior/observed-event lifecycle rows, six nominal publication classes (cycles from T), nine flag effect classes, 81 upper/lower flag collision classes, eight same-S ordinary writer combinations. All masks and byte coordinates are uint32 JSON numbers; zero is distinct from null. Lifecycle next is nullable, not inferred from raw VPU-STAT. Write priorities are whole-register ordinary destinations, not lane merges. Publication is nominal, not measured hardware timing. This finite inventory is not a full instruction or address legality table; arbitrary operand, launch and pair placement queries remain native. No existing version-1 mode changes.

## MWo3 overlay inspection

`ee-mwo3 <overlay-file>` emits one JSON object, `kind=mwo3_overlay`, `interchange_version=1`, `profile=ps2kit_mwo3_header_inclusive_observation`. Raw header fields (`number`, `load`, `text_size`, `data_size`, `bss_size`, `bss_start`, `bss_start_repeat`) are unsigned 32-bit numeric values. `raw_name_hex` is all 32 original bytes; `name_hex` is the bounded prefix before NUL or all 32 bytes. `file_ranges` gives header/text/data half-open byte offsets as two-element arrays. `candidate_placement` contains header/text/data/BSS half-open byte-address intervals with `begin`/`end` numeric widened values (all possible sums fit exactly in JSON/JavaScript integers), and independent boolean `bss_starts_agree`, `bss_aligned_128`, `bss_after_image`, `address_space_fits`, `text_word_aligned`. No BSS file bytes, payload bytes, inferred entry or ownership emitted. Exact-length profile only; malformed input fails without a record. Contradictory candidate placement remains observable. Source-observed format, not a general loader or validated retail overlay corpus.

MWo3 v1 qualification: `bss_start`, `bss_start_repeat` and related candidate placement booleans are specific to `ps2kit_mwo3_header_inclusive_observation`. Decompedia reports a conflicting static-initializer interpretation for the same raw fields. They are not a general BSS validation or loader contract. See [source comparison](analysis/phase-g-mwcc.md). Existing JSON names unchanged for compatibility.

### Opt-in MWo raw header observation

`ee-mwo3 --observe-header <file>` emits `kind=mwo_header_observation`, version 1. Raw version byte, number/load/sizes, `word_18`, `word_1c`, exact 64-byte `raw_header_hex`; file size decimal string, candidate file size numeric, shorter/equal/longer candidate extent. `selected_interpretation` always null. `hypotheses.ps2kit_mwo3` records version match, raw BSS candidates and equal words; `hypotheses.decompedia_report` records raw initializer candidates, numeric ordering and optional difference. No address-space, alignment, entry count or validity inferred from initializer words. A complete header with MWo identifier is required; candidate extent need not match. Default `ee-mwo3 <file>` remains byte-for-byte compatible.

## ELF toolchain metadata observations

`ee-toolchain <elf-file>` emits `kind=elf_toolchain_observations`, `interchange_version=1`, `compiler_version=null`; counts `comment_sections`, `named_main`, `file_backed_wax`, `unnamed_file_backed_wax`, `named_debug`, `named_mdebug`. `comments` entries preserve section index, absolute file offset, exact `bytes_hex` (excluding terminator), termination flag, classification (`mw_mips_linker_marker_candidate`, `ps2_platform_marker`, `other`) and optional `marker_version_text`. Classifications require complete NUL-terminated strings; no normalization of marker components, no inferred compiler release. Only named file-backed .comment sections scanned, aggregate 1 MiB/65,536 records, CLI 256 MiB input cap. Invalid section names or exceeded bounds fail without a JSON record. Existing ELF/discovery output unchanged.

### DWARF 1 raw debug observations

`ee-toolchain --dwarf1 <elf>` returns `kind=elf_dwarf1_observations`, `interchange_version=1`, explicit ELF32 LE profile. Named file-backed `.debug` sections only; per-section `section_index`, absolute `file_offset`, records with section-relative `offset`, `record_kind` (entry/padding/short_record/zero_tail), optional raw inclusive length/tag, exact raw hex and ordered attributes. Attribute offset, raw identifier/form, value hex including prefixes/terminator, payload hex excluding them, unsigned scalar decimal string or null. No dereference, inferred hierarchy or relocation. Short framed records 4–7 have no tag; terminal all-zero 1–7 bytes remain separate. Unknown forms and malformed boundaries reject complete report. Aggregate 16 MiB, 131072 records and 262144 attributes. Default toolchain JSON unchanged.

### DWARF 1 association observations

`ee-toolchain --dwarf1-associations <elf>` emits `kind=elf_dwarf1_associations`, v1, per-section indices and file offsets. `references` contains source/attribute section offsets, raw identifier and target, coordinate class (`entry`, `padding`, `short_record`, `zero_tail`, `interior`, `outside`), strict forward flag and CU sibling-end candidate flag. `metadata` retains CU/global/static/inline/entry-point tags, ordered raw name/producer hex lists, low/high PC arrays and numeric `range_status` (`missing`, `duplicate`, `reversed`, `empty`, `ordered`). None implies resolved executable mapping or function ownership. No recursion, relocation or changes to raw-mode output.

### MWo3 entry observations

`ee-mwo3 --entries <file>` emits `kind=mwo3_entry_observations`, version 1, selected header-inclusive profile, raw number/load, widened text interval, text/data word counts and data tail byte count, external count (zero in CLI). Each observation retains evidence kind, target/target word, nullable absolute source file offset, source word and opaque decimal-string external key. Repeated evidence retained in scan order. Entry shapes are provisional; no reachability, owner or active overlay inferred. Default record unchanged.

### Function range fingerprints

`ee-fingerprint <elf-relocatable> <section-index> <byte-offset> <byte-size>` emits `kind=function_range_fingerprint`, interchange version 1. Section and offset/size identify a caller-supplied executable PROGBITS range in ordinary ET_REL. Coordinate space is section_relative_bytes. Each word has range_offset (bytes), raw, normalized and mask (uint32); nullable relocation preserves relocation section/index, symbol table, raw section-relative offset/info/type/symbol index, nullable explicit RELA addend, symbol_name_hex (arbitrary bytes), value/section/info/other. Hashes are fixed 16-digit lowercase hex strings: fnv1a64_le32_v1, offset basis 14695981039346656037, prime 1099511628211, modulo 2^64. Mix word count as uint32 little-endian, then raw words for raw_hash; for shape_hash mix normalized, mask, relocation type (zero for absent) for every word. Do not compare hashes alone; shape intentionally ignores symbol identity, REL/RELA addends and relocation record order. Unsupported/ambiguous fields, invalid range or exceeded bounds produce nonzero exit and no successful JSON record. Existing version-1 modes unchanged.

### Symbol-derived function range observations

`ee-fingerprint --symbols <elf-file>` emits `kind=symbol_function_ranges`, version 1; coordinate_space is section_relative_bytes (ET_REL) or linked_virtual_bytes (ET_EXEC). symbols_examined includes all scanned symbol types. records preserve STT_FUNC table/index, raw name_hex/value/size/section/info/other, status (declared_range, entry_only, undefined, special_section, non_executable_section, invalid_range, mapping_conflict), nullable section_offset/file_offset/program. Zero size stays zero. relations index records with same_range, same_entry, contained_range, partial_overlap, entry_inside; same-section only, ordered by section/offset/record index, no cross-section merge or inferred extent. Nonzero exit without successful JSON on malformed/excessive input.

### MWo3 overlay inventory

`ee-mwo3 --overlays <overlay-file>...` emits `kind=mwo3_overlay_inventory`, version 1, existing header-inclusive observation profile. instances preserve decimal-string opaque key (CLI zero-based input ordinal), number/load/raw_name_hex, bss_start_repeat, half-open header/text/data/bss arrays in candidate virtual byte coordinates and placement diagnostic flags. relations refer to input record indexes first/second, with separate same_number/same_raw_name/same_load flags. comparable_mask and overlap_mask are uint16 bitsets, bit 4*i+j, where intervals i,j are header=0,text=1,data=2,bss=3. A clear comparable bit means unknown, not disjoint. Overlap is set only for comparable, nonempty intersecting intervals. No active-overlay or code-equality claim. CLI limits 128 inputs/256 MiB aggregate; malformed/excessive input rejects without partial JSON. Existing modes unchanged.

### Cross-object function range matches

`ee-fingerprint --match <left-object> <right-object>` emits kind=function_range_matches, version 1. left/right each contain symbols_examined, symbol_records count and functions array of declared ranges; function record includes symbol_record/table/index/name_hex/section/offset/size, nullable fingerprint_error (numeric e_fingerprint_error enumeration), nullable nested function_range_fingerprint v1 record. matches index left/right functions, retain same_raw_words, same_relocation_shape=true, target_evidence (no_relocations, matching_external_names, differing_external_names, unresolved), counts same_names/different_names/unresolved/different_explicit_addends/mixed_addend_forms/implicit_fields_differ. Names comparable only for undefined nonempty global/weak references; no resolved target assertion. candidate_pairs counts hash bucket pairs examined. Multiple matches retained. No partial successful JSON on aggregate budget exhaustion or malformed object input. Existing modes unchanged.

### Linked EE low-word data-flow evidence

`ee-data-flow FILE ENTRY [GP]` emits `kind=ee_linked_low_word_data_flow`, interchange version 1, `coordinate_space=linked_virtual_bytes`. Entry and optional GP are decimal or 0x uint32. Entry must be aligned and uniquely executable/file-backed in ordinary ET_EXEC. `work` counts fixed-point and final reporting visits; `mapping_work` counts charged program-header scans in units of headers, once per unique requested instruction address. `mappings` sorted by pc: nullable word/program/file_offset, status mapped/unsupported_file/invalid_range/ambiguous/not_executable/not_file_backed (reused mapping error vocabulary; not_executable includes missing or unbacked executable words). Every requested instruction/delay word retained, not nontraversed call targets. Nodes preserve raw words, transfer/boundary, likely/link, nullable delay_pc/delay_word/direct_target/source_register, successors with traversed and executes_delay. `incoming` is null for absent modeled state or an ascending sparse array of known reg/low_word/nullable defining_pc; omitted registers unknown. A null defining_pc can mean seed or merged origins. `address` and `delay_address` are nullable load/store observations with base/reg, width_bytes, address_low_word (modulo 2^32), instruction_pc, partial; delay observations conditional on slot execution. No memory access, alignment, runtime reachability, linking or indirect-target resolution inferred. Legacy indirect candidates not serialized here. Bounds or invalid input return nonzero without a successful JSON record. Existing version-1 reports unchanged.

### Symbol interval coverage (version 1)

`ee-fingerprint --coverage <elf-file>` / `write_symbol_coverage_json`: kind `symbol_interval_coverage`, coordinate_space `section_relative_bytes`, nested `symbol_inventory` identical to `--symbols` (including original coordinate space, name bytes and all rejected/entry-only records). `range_records` maps each interval index to a record index in that inventory. `spaces` contain section, begin, exclusive end, covered_bytes, overlap_bytes (count once when two or more extents cover a byte), gap_bytes (internal envelope only), and components (touching ranges connected). `segments` contain section, begin, exclusive end and sorted `members` (indices into range_records; empty means no supplied declared range there). All coordinates/counts are exact JSON integers within the bounded 32-bit coordinate model, including exclusive end 4294967296. Separate section identities even for ET_EXEC. No ownership, section-wide occupancy, function discovery, runtime residency or inferred extent assertion. Empty declared inventory gives empty arrays. Invalid/malformed or exhausted input fails before JSON emission. Existing report kinds unchanged.

### Linked indirect provenance and dependency interchange (version 1)

`ee_linked_indirect_provenance`: linked_virtual_bytes, additional_mapping_work, nested unchanged data_flow report, sites in graph order. Site fields retain transfer PC/word/register/link/boundary/usable, optional constant (low_word/defining_pc), constant_target and receiver (root register/fact, ordered lexical dependencies with raw PC/word/base/result/signed offset/load, receiver_slot, method_slot, target). Mappings retain address, raw word, program, file offset and explicit mapped/error status; absent observations are null, not zero. `ee_linked_indirect_dependencies`: candidates in caller order, each with lossless decimal-string image identity, admissible, state, excluding_dependency (null if absent), possible_cycle and nested provenance. Dependencies index source candidate and its site, always scope open, preserve raw alternatives with independent constant/receiver flags and separately retained alternative indices. Not a call graph, runtime object proof or exhaustive target list. CLI one image (identity 0), up to 64 explicit entries, no GP inference; aggregate limits and invalid input fail before report emission. Existing report kinds unchanged.

### `ee_discovered_function_comparison` (version 1)

Additive native JSON from `ee-compare-functions`. `images` in argument order: `image` (zero-based ordinal), `retained`, `withheld`, `conflicts`, `eligible`, `node_limited` and `incomplete` (linked entry address arrays). `retained = eligible + len(node_limited) + len(incomplete)`. `groups` partition eligible entries exactly once; `words` counts observed ordinary/delay words (not unique PCs), `short` is true below four words, `exact_variants` partitions the group by identical raw word sequences. Each variant is an array of `{image, entry, pointer_only}` members. A group with multiple members from one image is ambiguous; do not force assignment. Group and variant ordering follows full internal keys, not confidence or stable cross-report identifiers. `max_nodes` records the per-walk bound. Equality is observed bounded shape, not semantic identity or proof of equivalent external targets. No existing kind changed.

Optional `--context` adds `context.anchor_groups` and `context.partitions`. Each partition contains `group` (zero-based original group ordinal), `base_duplicate` (original group has same-image duplicates), `unique` (at most one member per represented image), `images` count, `outgoing`/`incoming` evidence counts, `outgoing_evidence` pairs [call ordinal, callee anchor group], `incoming_evidence` pairs [caller anchor group, call ordinal], and `members` ({image,entry}). Both evidence arrays must be nonempty in union. Only cross-image partitions appear; members without matching anchor context remain in original groups. The base report is unchanged. These are report-local ordinals and provisional observations, not stable identities or validated callees.

Optional `--addresses` adds `addresses.distinct_text_values` (interned exact text values) and `addresses.groups`, each with `images` (distinct image count), `unique` (one member per represented image), `pairs` (materialisation pairs per member), and `members` ({image,entry}). Groups span at least two images and may overlap previous exact/shape/context results. No linked text contents are exported. Original groups and optional context are unchanged. Linked printable text is evidence, not proof of an address relocation or unique data object.

Optional `--similar` adds `similarity` with `min_percent`, `min_words`, `contexts` (nonempty context buckets considered), `compared` (unique cross-shape buckets admitted to pairwise checks), `cells` (DP work) and `partitions`. Each partition contains `minimum_percent` (floor of worst pair LCS/longer non-NOP word count times 100), `incoming_evidence` ([caller anchor group ordinal, call ordinal] pairs), `members` ({image,entry,group,words}, where group is original group ordinal and words excludes NOP). At least two images and all pairwise tests pass; original groups and other optional sections remain unchanged. This is a similarity score, not a probability or correctness percentage. No raw words emitted.

The existing `max_nodes` field records 256, 512 or 1024 with the optional `--max-nodes=` selection. Larger modes recompute original groups and optional sections using the larger walk limit; no group ID stability across modes is promised. Default report is unchanged. Aggregate limits and refusal semantics are documented in [library](library.md).

Optional `--iterate` adds `iteration` (`initial_anchors`, `max_rounds`, `rounds`, `converged`, `work`, `matches`). Each match contains `anchor` (new report-local ID starting after the base group count), `group` (original shape group ordinal), `round` (one-based promotion round), `outgoing_evidence` ([call ordinal, anchor ID]), `incoming_evidence` ([anchor ID, call ordinal]) and `members` ({image,entry}). Initial anchor IDs are their original group ordinals. Round 1 promotes a subset of existing full context partitions; count only subsequent rounds as new. All matches have one member per input image and no member is reused among promotions. The earlier sections remain unchanged; complete unique groups in those sections are reserved against new assignments. Partial-image observations are not exclusive assignments.

Optional `--neighbourhood` adds `neighbourhood` with `max_distance` (bytes), `observations` (non-short member observations), `complete` and `partial` arrays. Each entry has `group` (original signature ordinal), `bracketed`, `members` ({image,entry}); when bracketed it also has `left_anchor`/`right_anchor` (initial anchor group ordinals), and each member has positive `before`/`after` byte distances. Complete entries require every supplied image and bracket evidence. Partial entries require at least two but fewer than all images; `bracketed:false` denotes a unique whole original signature group. Members are disjoint within the new section and from prior complete assignments. Earlier partial sections can overlap and are not unified as exclusive matches. Layout corroboration is provisional, not semantic proof. Existing sections unchanged.

### Linked ELF unwind-range observations (version 1)

`ee-elf --eh-frame-json FILE` emits one `kind=ee_linked_eh_frame`, `interchange_version=1`, `association=embedded_elf`, `coordinate_space=linked_virtual_bytes` object. `state` is observed/missing_section/unavailable_names. `profile` retains kind (eabi64_executable/abi2_executable), raw_flags, isa_field, machine_field, abi_field, link_flags, remaining_flags, abi2, r5900_machine. Nullable section_index/program_index identify frame storage; work_consumed counts charged mapping and section work. `frame` is null when no frame is observed, otherwise section_address, section_file_offset (decimal string), section_size, nullable terminator_offset, uninterpreted_trailing_bytes, cies and fdes in respective record order. Record offsets, instruction offsets, location_offset, range_offset and cie_offset are section-relative bytes. CIE fields include record_size, instructions_size, code_alignment, signed data_alignment, return_register, encoding, augmentation (none/z_r/z_plr), nullable raw_personality. FDE fields include record_size, instructions_size, raw_cie_pointer, raw_location, raw_range, encoding, start, exclusive end and nullable raw_lsda. Linked start/end are exact JSON integers including exclusive 2^32. Mappings are in FDE order with fde_index, nullable mapping_error (existing mapping error vocabulary), program_index, file_offset (decimal string or null), section_scope (no_overlap/partial_overlap/multiple_overlaps/ee_text_hint/vu_text_hint/dvp_hint/other_executable_section/unverified_section) and nullable section_index. Raw declarations and mapping observations do not establish instruction identity, ownership or runtime reachability. CFI and relocations not applied. On failure, nonzero exit and diagnostic, no successful report. Existing report kinds unchanged.

Linked EABI64 native-width qualification (M3.4): ELF32 alone is insufficient. Without the unambiguous long32 compiler marker, only zR with an explicit supported fixed 32-bit location encoding is admitted. Unsupported native-width records fail before successful report emission. No new report fields or version change.

M4.3 correction: the existing version-1 instruction disassembly text and ordered operand arrays for PSLLVW, PSRLVW and PSRAVW now follow the primary manual's rd, rt, rs order (formerly rd, rs, rt). Field names, bit coordinates, access roles, identities, raw words, selector/support states and schema versions are unchanged. Consumers relying on erroneous positional source order must adapt; use field names for semantic roles.

Phase M final compatibility: M3 optional linked unwind observation retains version 1, the three M4.3 intentional ordered-operand corrections remain as documented above, and later M5/M6/M9 additive library-only queries introduce no new serialized report. M8 verified 28/28 private legacy output digests against the prior baseline; all 165 M6 existing include blobs and 14 src blobs remain unchanged through final M9. No fresh retail replay after M8 or blanket byte-equivalence claim. [Final Phase M acceptance](validation/phase-m-acceptance.md).

Optional `--structural` adds `structural` with max_distance, min_words, min_percent, observations (all eligible members visited), key_words (projected topology word count charged per bracketed observation), compared (unique cross-shape partitions admitted to pairwise comparison), cells (DP work) and matches. Each match contains left_anchor/right_anchor (original fixed anchor group ordinals), minimum_percent (floor of worst pair LCS/longer non-NOP length times 100), and members ({image,entry,group,words,before,after}). Group is the original shape ordinal, words is non-NOP comparison length, before/after are positive byte distances. Every match has one member per supplied image, exact structural-key equality, different original shapes and no earlier reserved member; no structural partial matches or anchor promotion. All earlier sections remain unchanged; no topology or instruction bytes exported. Version 1 remains unchanged. See [library](library.md) for budgets and refusal semantics.


Optional `--linear` implies `--structural` and appends `linear` with max_distance (bytes), min_words, min_percent, max_chain_difference, max_total_difference, partitions (all bracket/topology partitions), ambiguous (same-image competitors), missing (incomplete image coverage), filtered (reservation, pointer-only, distance or short-body refusal), unchanged (zero pairwise length difference), chain_rejected, similarity_rejected, observations (all eligible members visited), key_words (charged twice contracted key length plus chain-vector length per bracketed member), compared (partitions entering body comparison), cells (DP work), and matches. Partition outcomes ambiguous, missing, filtered, unchanged, chain_rejected, similarity_rejected and accepted matches are disjoint and exhaust partitions. Each match contains left_anchor/right_anchor (initial fixed anchor group ordinals), minimum_percent (worst pair floored longer-body score), maximum_chain_difference (largest per-edge absolute difference across all pairs), maximum_total_difference (largest per-pair sum of absolute edge-length differences), and members ({image,entry,group,words,before,after}, as in structural). Exact contracted topology and nonzero bounded length change in at least one pair are required; no partial groups or anchor promotion. Previous sections are unchanged; no topology or instruction bytes exported. Version 1 remains unchanged. See [library](library.md) for policy and limits.


Optional `--outgoing-observations` appends `outgoing_observations`, with observations, topology_words, call_slots, call_keys, cells (charged work), parents, ambiguous, missing (ambiguous parents missing an image), unresolved, no_calls, resolved, children, unique (complete unique children), filtered, unchanged, compared, rejected and candidates. Each candidate has left_anchor/right_anchor original group ordinals, minimum_percent, distinct_anchors, calls (ordered original fixed anchor group ordinals, repeats retained), and structural-style members. Candidates are diagnostic-only, not assignments; all preceding sections are preserved. See [library](library.md) for limits. Version 1 unchanged.
