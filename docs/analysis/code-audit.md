# Code audit — post-Phase L

Owner authorised 2026-12-08. Initial audit baseline [d6aa3b19](https://github.com/twist84/EmotionEngine-Reference/commit/d6aa3b19e862654b92820049d404ba818e265b27), accepted Phase L. This is an engineering audit, not a reopening of accepted architectural scopes.

## CA1 — initial local execution and provenance

Local GitHub DNS failed. Downloaded historical source artifact 16112732033, outer ZIP SHA-256 55ccfc0e50819c4e7cbb733d1e04cbac46f8441135adb11902a6d25aa2215f79; outer/inner CRC checks passed, inner archive Git revision 76c0bc7000086a78f2f499fc46802e0d5e00d4bf. Complete non-truncated recursive tree comparison with current baseline confirmed all 141 existing include blobs (136 .hpp plus five generated tables) and all seven CLI source blobs identical. Sixteen headers were added later; older archive is not evidence for those. No assertion of a current full-tree build from this older archive.

Local Debian GCC 14.2.0-19 C++23 -Wall -Wextra -Wpedantic -Werror: 136/136 independent header translation units pass -fsyntax-only. Strict ee-elf standalone CLI build passes -O0 and -O3 -DNDEBUG. -O1 fails with -Wmaybe-uninitialized; see CA-001. CLI observations repeated on Release binary. New optional [audit helper](../../tests/audit_reference_code.py) regenerates bounded original fixtures and compiles standalone headers; no expectation that defective behavior should persist. Exact-current-source archive requested for next stage.

## Findings ledger (initial observations; current dispositions below)

| ID | Priority | Classification | Finding |
| --- | --- | --- | --- |
| CA-001 | Medium | Build compatibility | GCC 14.2 -O1 warnings-as-errors fails in extended HI/LO inspection; O0/O3 pass |
| CA-002 | Medium | CLI correctness | Small buffered output can fail at final flush but CLI exits successfully |
| CA-003 | Medium | Resource policy | Text ELF inspection bypasses JSON's aggregate name budget |
| CA-004 | Medium | Resource policy | Text IRX scan bypasses JSON's aggregate entry budget |
| CA-005 | Medium | Work amplification | Entry discovery resolves repeated symbol names before discarding non-functions |

### CA-001 — compiler diagnostic

[include/ee_reference/mips_relocations.hpp lines 232,337](https://github.com/twist84/EmotionEngine-Reference/blob/d6aa3b19e862654b92820049d404ba818e265b27/include/ee_reference/mips_relocations.hpp#L232-L337): -O1 direct compilation of src/elf.cpp produces GCC diagnostic that prior_symbol's optional storage may be uninitialized in observe_extended_mips_halves. Short-circuit condition checks engagement; no demonstrated actual invalid read. Do not disable warnings. Prefer explicit prior-state representation or narrow control-flow refactor and test all relevant optimisation levels with existing relocation fixtures.

### CA-002 — output failure reporting

[Human inspection](https://github.com/twist84/EmotionEngine-Reference/blob/d6aa3b19e862654b92820049d404ba818e265b27/src/elf.cpp#L2118-L2243) returns success without checking stream. JSON path checks stream state during emission but buffered small output need not reach the sink until after the return decision. Original minimal ELF with two symbols, valid 16-byte name, stdout redirected to Linux /dev/full: both normal and --jsonl exit 0, no stderr, under O0 and O3. Expected CLI failure when output cannot be delivered. Audit remaining CLI entry points; explicit flush and error check at successful CLI boundaries, do not change serialized success output. No data loss claim beyond this reproduced sink failure.

### CA-003 — textual output name budget

[Text inspection](https://github.com/twist84/EmotionEngine-Reference/blob/d6aa3b19e862654b92820049d404ba818e265b27/src/elf.cpp#L2142-L2206) has entry/chain limits but no aggregate raw name budget; [JSON inspection](https://github.com/twist84/EmotionEngine-Reference/blob/d6aa3b19e862654b92820049d404ba818e265b27/include/ee_reference/elf_json.hpp#L125-L289) has 16 MiB default name budget. Original 70,510-byte ELF with 299 non-null symbols sharing a 65,536-byte name (19,595,264 repeated raw name bytes): normal exit 0, --jsonl exit 1 with inspection name budget exceeded. Stdout discarded, no oversized artifacts. Common bounded resource policy recommended; preserve ordinary legacy output and explicitly document rejection for excessive input. No unbounded allocation or memory corruption demonstrated.

### CA-004 — textual IRX aggregate entry budget

[src/elf.cpp lines 178–220](https://github.com/twist84/EmotionEngine-Reference/blob/d6aa3b19e862654b92820049d404ba818e265b27/src/elf.cpp#L178-L220): only JSON branch charges remaining_entries. Original 4,020,092-byte IRX with 245 valid export candidate records, each 4096 entries and zero terminator (1,003,520 entries): --irx-libraries exit 0; --irx-libraries-jsonl exit 1, IRX aggregate entry limit exceeded. Both stdout streams discarded. Common per-run budget before choosing serializer; keep existing per-candidate limits. Bounded output amplification, not arbitrary memory access.

### CA-005 — repeated symbol name work

[elf.hpp string_at and symbol](https://github.com/twist84/EmotionEngine-Reference/blob/d6aa3b19e862654b92820049d404ba818e265b27/include/ee_reference/elf.hpp#L506-L536) linearly scan the name to NUL. [discover_entries](https://github.com/twist84/EmotionEngine-Reference/blob/d6aa3b19e862654b92820049d404ba818e265b27/include/ee_reference/discovery.hpp#L188-L203) calls symbol before testing STT_FUNC; count/mapping budgets do not count name bytes scanned. Original valid ELF with null symbol followed by non-function symbols sharing a 262,144-byte name:

| Symbols (including null) | File bytes | Repeated raw name bytes | Local O3 elapsed ms | Exit |
| ---: | ---: | ---: | ---: | ---: |
| 129 | 264382 | 33554432 | 12 | 0 |
| 513 | 270526 | 134217728 | 43 | 0 |
| 1025 | 278718 | 268435456 | 80 | 0 |

All results are tiny discovery reports (176–177 bytes). O0 observations 172/755/1501 ms. Single-run local timings are illustrative, not a benchmark gate. Existing record count and file limits do bound the theoretical work, but amplification is not charged in the stated work budget. Audit related symbol/table and debug consumers; prefer bounded raw metadata validation/name resolution with shared scan budget or bounded cached terminator indexing. Preserve malformed-name rejection even for discarded symbol classes unless explicitly changing contract.

## CA2–CA5

Continue exact source audit: parser and discovery arithmetic/range/aggregate budgets; public register indices, pure candidates and device state/receipt preconditions; interchange output and CLI duplication; peer adapter independence, artifact identity, optional workflow paths and cache policies. Public raw register accessors presently assume a valid encoded index; investigate caller-facing contract and checked wrappers separately, not yet a confirmed untrusted-input defect. Existing Phase L SRXGEN flags metadata omission remains an identified test-report limitation, not a native result discrepancy.

Findings require targeted regression tests and integrated acceptance after fixes. No production code changed in this batch; no claim of complete audit, Windows build, physical hardware run or new architectural discrepancy.

## CA1 exact-current-source completion

[4c88278](https://github.com/twist84/EmotionEngine-Reference/commit/4c8827855a90bfdfd343c58e61c3f94fe8f096b0), [CI 48069302721](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48069302721), exact tracked-source artifact 16171686271. Outer SHA-256 0c58564002b53b8b211684671f8370523149e775897f74cf134a876fd1cf7b3f, inner SHA-256 eb9e14c2c0b53b4751a2776e73d69768c0ff75df3a9f93ac6fdf752bbd8235ac; outer/inner CRC and embedded full Git revision verified. Local checked-in audit helper py_compile passed; all 152/152 public .hpp files pass GCC 14.2 strict standalone C++23 compilation, including all 16 later headers. Local audit report SHA-256 7fd407aa2cc4e76b2da156d5768eeff7db43909bb9214d671678488253aaa394. Release CLI SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52, exactly matches historical accepted binary. All nine original bounded CLI observations reproduced: CA-002 two success-on-failure outputs, CA-003 and CA-004 text/JSON budget distinctions, CA-005 three discarded-name scans. Rerun times vary as expected; no time threshold used. Integrated CI passed. No new production source or ABI changes. CA1 complete as an audit/discovery stage, not as remediation.

### CA-006 — ELF fuzz coverage gap (low, coverage)

[tests/fuzz/reference_fuzz.cpp lines 51–86](https://github.com/twist84/EmotionEngine-Reference/blob/4c8827855a90bfdfd343c58e61c3f94fe8f096b0/tests/fuzz/reference_fuzz.cpp#L51-L86) exercises c_file::open, program/section extents and borrowed section names, but does not invoke ELF symbol_count/symbol/relocation_count/relocation. The MDEBUG symbol calls elsewhere in this harness are not ELF symbol coverage. Existing directed tests in tests/elf.cpp remain valid. Add bounded sampled table-index, entry-end, raw field, borrowed-name and malformed-link checks with original ELF seeds in CA2; preserve explicit work limits. This is a coverage gap, not an observed parser memory-safety defect.

### Cross-CLI maintainability observation

Seven native CLI translation units total 4243 lines; src/elf.cpp alone is 2564 lines (60.4%). No explicit stdout flush occurs in any of the seven sources. This screen motivates review of common CLI output finalization, parsing and limits in CA4, not a claim that all seven have reproduced CA-002. Keep existing CLI dispatch and output contracts stable; avoid broad refactoring until concrete regression boundaries are established.

## CA2 — ELF table accessor fuzz expansion

Re-inspected ELF header/extent, symbol and relocation count and entry access, MDEBUG raw and FDR/PDR accessors, DWARF1 record and attribute bounds and linked mapping. Raw ELF accessors establish section extent and stride before reading; borrowed input lifetime remains a caller contract. No new out-of-bounds defect established by this inspection. Existing CA-005 also applies to discover_gp and observe_symbol_ranges (name resolution precedes filtering; the latter charges only accepted function names) and the named-section lookup paths in observe_dwarf1, observe_erx_range and CLI inspect_mdebug/inspect_dvp. These are shared scan-amplification concerns, not independently demonstrated memory-safety defects. Review common name resolution/work accounting in remediation rather than bypassing malformed-name validation.

CA-006 coverage extension: bounded sampling of at most 64 ELF symbol/relocation sections, first/middle/last entries, end and maximum-size_t indices, malformed table access refusal, exact independent raw symbol fields and borrowed string table coordinate/NUL checks, ordinary symbol index vs Sony raw 24-bit field, REL/RELA presence and signed addends. Thirteen additional original synthetic seeds (ordinary and Sony, REL/RELA, dynamic tables, padded strides, non-ASCII names, invalid links/indices/name/stride/terminator). Existing modes and native code unchanged. Optional fuzz and integrated CI pending; no claim of execution until checked.

### CA2 first expansion validation and debug/mapping follow-up

First expansion [6c8b142](https://github.com/twist84/EmotionEngine-Reference/commit/6c8b14282571c5dc4ab539704ac172d69e4ba0fb): [fuzz 48070497251](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48070497251) and integrated 48070497311 passed. Downloaded artifact 16172546669 SHA-256 b6cd2fe24ab060e8a70e5d10a90e0b44f0e9df7d54d26b598ef7339cb0e8e874, CRC and exact embedded revision independently checked; logs record 50000 parser and 100000 analysis executions, 35 parser and 32 analysis original seed manifests. No observed findings in this run. CA-006 ELF table coverage expansion delivered within bounded scope.

Follow-up adds independently counted all-PT_LOAD memory intersections (including non-executable/BSS overlap, overflow and adjacent segments) and mapped byte identity for at most 25 coordinates per ELF input. DWARF association reference classifications use linear exact-start lookup over validated records, and metadata ranges/extent use separately collected values. MDEBUG association checks sample first/middle/last file descriptors and procedure ordinals, raw field identity, file-relative address addition, symbol/name coordinates and invalid-index refusal. Eighteen additional original seeds exercise MDEBUG associations, DWARF reference classes and ELF linked mapping. No malformed manually constructed public DWARF section is passed to an API documented to consume read_dwarf1 results. No new native defect proven; CI pending.

### CA2 follow-up validation and disposition

[70f36b7](https://github.com/twist84/EmotionEngine-Reference/commit/70f36b73558a7d498e937afdd1aae2ea15a19d84), [fuzz 48071286508](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48071286508) completed successfully. Downloaded artifact 16172866825, ZIP SHA-256 404cb4fec9a634aca45f5160ecaebdc9587506848b9217dc1a803c52f8a549a4; CRC and exact embedded reference revision independently checked. Clang 21.1.8. All 53 parser and 32 structured-analysis seed payload hashes independently verified. Parser log SHA-256 97fa62697580bf69d6a0341334998a53523386a6ac8946e83b59dba68aad221c records 50000 completed runs; analysis log SHA-256 71736adf7bc19f7e115b6f8047d02ed664ac1bb6b529e2afeecec2a2ed463edd records 100000 completed runs. No ASan/UBSan/libFuzzer or reference invariant diagnostics found in either log; no failure files. Independent archive inspection is not local fuzz re-execution. Integrated 48071286517 pending at inspection.

Two CA2 batches total 100000 parser and 200000 analysis executions (repeated seeds and related coverage, not unique input counts); no observed new parser memory-safety defect. CA-006 addressed within the newly added bounded ELF table coverage. CA-005 remains open, including the source-inspected DVP name-to-shadow scan (map_dvp_payload scans every section name per record); no independent performance measurement of that DVP path. MDEBUG association file/range/index and borrowed-name sampling, DWARF exact target and metadata classification, and unique linked byte mapping supplement existing directed tests, but do not establish exhaustive safety or full format/architectural correctness. CA2 scoped audit complete; CA3 next. No native source changes or public contract changes.

## CA3 — public VU snapshot validation

At baseline [758f476](https://github.com/twist84/EmotionEngine-Reference/commit/758f476b1718424e8195d2ef38c5e654503ced3e), prior integrated 48071286517 passed. Reverified source artifact 16171686271 outer digest/CRC and inner exact 4c88278 Git revision; complete non-truncated recursive tree comparison to 758f476 confirms all 157 include blobs identical. Local GCC 14.2.0-19 C++23 -O0 -g -Wall -Wextra -Wpedantic -Werror. The [isolated witness](../../tests/audit_vu_snapshot.cpp) uses only caller-constructed synthetic state, one mode per process; not a default CTest or a passing invariant test. Commands from repository root:

```sh
g++ -std=c++23 -O0 -g -Wall -Wextra -Wpedantic -Werror -D_GLIBCXX_ASSERTIONS -Iinclude tests/audit_vu_snapshot.cpp -o /tmp/audit-vu-bounds
g++ -std=c++23 -O0 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -Iinclude tests/audit_vu_snapshot.cpp -o /tmp/audit-vu-san
/tmp/audit-vu-bounds valid
/tmp/audit-vu-bounds unit
/tmp/audit-vu-bounds vf-boundary
/tmp/audit-vu-bounds vi-boundary
/tmp/audit-vu-bounds issue-vf
/tmp/audit-vu-san vf
```

### CA-007 — malformed pending register writeback (high, confirmed caller-state robustness)

[vu_micro_execution.hpp lines 39–120, 143–158](https://github.com/twist84/EmotionEngine-Reference/blob/758f476b1718424e8195d2ef38c5e654503ced3e/include/ee_reference/vu_micro_execution.hpp#L39-L120) checks public control and store queue before retirement; no corresponding validation of the public timed pending register batches. [vu_local_execution.hpp lines 805–849, 877–889, 920–1000](https://github.com/twist84/EmotionEngine-Reference/blob/758f476b1718424e8195d2ef38c5e654503ced3e/include/ee_reference/vu_local_execution.hpp#L805-L849) indexes register arrays using caller-supplied pending VF/VI indices. New issue values are checked by vu_value_matches and VI index checks, but existing queued values are not. Memory retirement in advance_vu_micro_memory precedes register retirement; validation must precede both if rejection is transactional.

| Local process | Input | Observed |
| --- | --- | --- |
| Bounds assertion control | Valid VU0 NOP | advance=1 issue=1 pc=8, exit 0 |
| Bounds assertion | pending upper VF 32 | control=1 stores=1, SIGABRT in 32-element VF array |
| Bounds assertion | pending VI 16 | control=1 stores=1, SIGABRT in 16-element physical VI array |
| Bounds assertion | pending upper VF 65535, issue NOP | control=1 stores=1, SIGABRT in VF array |
| ASan/UBSan | pending upper VF 65535, advance one cycle | control=1 stores=1, ASan SEGV read in read_vf line 19, through advance_vu_value_writebacks line 811 and advance_vu_micro_memory line 120, exit 1 |

The ASan issue-vf mode did not reproduce a crash on this host; bounds assertion demonstrates the invalid index independently (undefined behaviour need not reliably crash). This is a malformed caller-constructed aggregate, not demonstrated reachable through a valid decoded guest instruction, security exploit or physical VU discrepancy. Public raw accessors read_vf/read_vi/write_vi and integer read also assume valid indices; explicitly define trusted low-level preconditions versus checked boundaries rather than silently alias or drop invalid registers. Proposed CA5 remediation: common timed snapshot validation before transactional issue/advance, cover both pending VF halves, VI, masks, zero-register policy and all queue slots; define checked advancement contract without breaking the existing void API. Test invalid index at exact boundary and high values, with valid pending memory stores, stalls, and unchanged state/memory on refusal. Audit direct retirement helpers and COP2 interactions before choosing compatibility treatment.

### CA-008 — invalid VU unit selector (medium, confirmed input validation)

Same valid VU0-sized memory and NOP (lower 8000033c, upper 000002ff), unit static_cast<e_vu_unit>(2): both advance and issue return true, PC advances to 8, identical to valid VU0. The bool vu1 conversion and store queue size test implicitly interpret any non-VU1 value as VU0; specified_vu_unit does not reject invalid unit for every ordinary micro instruction. Contrast explicitly checked VIF unit and observe_vu_memory_overlap. Recommend rejecting unknown enum values at checked public entry points before publication, reviewing other unit/policy projections and documenting valid enum preconditions. No raw encoded guest word can supply this invalid C++ enum by itself. No native change in this audit batch.

### CA3 next

Review public state/plan boundaries of DMA, VIF, GIF, GS, IPU, SIF, COP0/1 and integer helpers; distinguish documented trusted validated-plan projections from checked state APIs. Recheck arithmetic range and enum handling with exact directed controls. CA-001–005 remain open, CA-006 bounded coverage addressed. CA-007/008 open. Do not mark current audit complete or modify native semantics before the remediation batch.

### CA3 — device input overlap and selector consistency

Current baseline [6dbc313](https://github.com/twist84/EmotionEngine-Reference/commit/6dbc313280f65cffbd1d97e6fb5c6238efe86de3). Verified non-truncated recursive tree comparison against exact source archive revision 4c88278: all 157 include blobs unchanged. Rechecked outer archive SHA-256 0c58564002b53b8b211684671f8370523149e775897f74cf134a876fd1cf7b3f. Local GCC 14.2.0-19 C++23 -O2 -Wall -Wextra -Wpedantic -Werror. Directed synthetic witness [audit_device_boundaries.cpp](../../tests/audit_device_boundaries.cpp) records observations, not a default CTest gate. No production code changed.

### CA-009 — MPG overlapping input and destination (medium, confirmed contract ambiguity)

[retire_vif_packet MPG case, lines 308–319](https://github.com/twist84/EmotionEngine-Reference/blob/6dbc313280f65cffbd1d97e6fb5c6238efe86de3/include/ee_reference/vif_execution.hpp#L308-L319) reads each pair from a caller-provided byte span immediately before writing micro memory. Contrast UNPACK staging all source vectors before writes (lines 153–165), and VIF transport staging self-aliased append. No explicit nonoverlap requirement in retire_vif_packet's public comment. Original 20-byte little-endian command: 4a020001,11111111,22222222,33333333,44444444. Valid VIF0 memory extents (256 vectors and 512 pairs); MPG uploads two pairs starting at index 1. Separate immutable input and overlapping byte view of the first 20 bytes of destination produce:

| Input storage | Return | Pair 1 | Pair 2 |
| --- | --- | --- | --- |
| Separate | success | 11111111,22222222 | 33333333,44444444 |
| Overlap | success | 11111111,22222222 | 22222222,44444444 |

The first pair write replaces four bytes of the second payload before it is read. Both calls complete and report success; all accesses remain within the provided spans. This is a host API overlap case, not a physical VIF behavior discrepancy or proof that the normal transport path overlaps. Prefer stage at most 256 input pairs before any writes, preserving ordinary output and transactional semantics; alternatively document and enforce disjoint input with an explicit refusal. Add matching and overlapping cases including wrap and malformed framing in CA5. Also review fixed-size local STROW/STCOL payload reads for the same caller-storage assumption; not independently reproduced here.

### CA-008 follow-up — raw unit and policy projection

[project_vu_memory_address lines 47–81](https://github.com/twist84/EmotionEngine-Reference/blob/6dbc313280f65cffbd1d97e6fb5c6238efe86de3/include/ee_reference/vu_local_execution.hpp#L47-L81) returns local index zero for both static_cast<e_vu_unit>(2), address zero and VU0 with static_cast<e_vu_address_policy>(2), address zero. Both observed in the same local witness. The raw projection returns a nonoptional address and can use its existing unresolved region; reject unknown selectors at checked entry points before mapping. The independently checked observe_vu_local_overlap already rejects both. Treat as extension of CA-008, not two additional defect IDs.

### CA3 source-review scope and residuals

Reviewed GS transfer plan creation, payload locations and staged host transfers; IPU fixed-command append/step/drain; SIF RPC record and reply candidate validation; DMA flat chain and publication, GIF path cursor/batch projection, VIF transport/retirement, VU local/control/pair clock and finite/modulo schedule arithmetic, COP0 Count/Compare and selected breakpoint/transfer gates, and scalar/packed integer and COP1 local dispatch. Distinguish trusted projections (e.g. project_vif1_chain_publication explicitly requires a previously validated plan; project_gif_acceptance requires a caller-provided prior plan, not independent validation) from APIs that promise malformed-input refusal. VIF receipts are stream-local: matching offset/raw/length is not a cross-stream identity token; do not change this documented assumption without a specific consumer requirement. Existing decoded register fields bound integer/COP1 array indices, while raw accessors require valid indices. No further confirmed arithmetic or device execution defect established by this scoped source pass; not a claim of exhaustive correctness. CA-007/008/009 remain open for remediation. Next finish CA3 directed controls, then CA4. No physical inputs required.

## CA5 — first targeted correctness corrections

Prioritize the two independently reproduced compiler/output issues before the remaining CA3/CA4 review. CA-001: replace optional prior-symbol storage with an initialized raw symbol and separate presence flag, preserving symbol-zero identity, reset points, contiguous run rules and output. CA-002: private CLI completion helper explicitly flushes stdout on success and returns the existing tool-specific output failure status if delivery fails. All seven main entry points route successful results through it; existing failures, serializers, and public interfaces remain unchanged. New Linux-only CTest uses /dev/full and existing original synthetic fixtures; covers ten successful-output and failed-stream pairs across all seven tools. Windows registration deliberately omitted for this Linux-specific sink.

Local GCC 14.2.0-19 strict C++23 -O1 builds of all seven modified CLI translation units passed. All ten new CLI test pairs passed; existing reference ELF and ELF inspection interchange tests passed with the same compiler and modified header. Local compilation used the independently verified unchanged native source from artifact 16171686271 plus these edits. Integrated CI and compatibility checks pending. CA-001/002 corrected locally; CA-003–005 and CA-007–009 remain open. No change to architectural semantics or related production repositories.

### CA5 — MPG input snapshot consistency

CA-009: stage a fixed maximum of 256 micro pairs before writing any destination pair, retaining existing wrap, framing, count and return semantics. This aligns the caller-owned input contract with existing UNPACK source staging; no timing or guest architecture change. The original VIF observation CTest now covers two and 256 pairs, starts 1 and 511, separate and aliased byte input, and truncated framing with unchanged destination. Local GCC 14.2 strict C++23 -O2 test passed; the same expanded test against the unchanged prior header exits 39 at the overlap comparison. Four overlap and four truncation controls. Fixed-size STROW/STCOL storage alias was not independently exercised or changed.

First correctness commit [6103bcf](https://github.com/twist84/EmotionEngine-Reference/commit/6103bcf1da3e8ef7e56c220f6f796139bdf01944); committed CLI/header/test blobs exactly match local builds. Local synthetic ELF text (846 bytes, SHA-256 8f49af9d584a3a69c7d5f639ac75aa3b08ec1959ca50c12aaa1f9249ed4079d8) and JSONL (2267 bytes, SHA-256 559c493dade247f3db7828652d10b70e4a599a9910f3e58f5a845a01aa833ab1) byte-identical to the previously verified Release binary. This is synthetic parity, not a new private retail measurement. First integrated [48075561007](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48075561007) and sanitizer [48075561177](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48075561177) outcomes at this checkpoint: 48075561177 in_progress; 48075561007 in_progress. New integrated checks pending.

### CA3 — pending register batches and execution selectors

Previous integrated runs 48075561007 and 48075926249 and sanitizer runs 48075561177 and 48075925439 all completed successfully. Job logs confirm 152/152 CTest and both consumers for each; integrated historical scalar/MMI 816/816. CA-001/002/009 accepted within directed scope. CA-007: validate all four pending slots, both VF halves, register indices and masks before checked issue/advance or COP2 transfer. Zero-register entries are not emitted by valid issue and are refused; raw register accessors retain their trusted decoded-index precondition. Existing void advancement functions refuse malformed batches without publication; checked interfaces return failure. CA-008: reject unknown unit and address policy selectors in execution and address projection, preserving unresolved representation. New default CTest covers all slots, invalid boundaries, high indices, masks, zero registers, memory publication and valid VU0/VU1 controls. Local Git transport unavailable in this session; new integrated and instrumented results pending. No version change or new architectural claim.

### CA5 — shared ELF and IRX inspection accounting

CA-003: reuse a shared subtract-before-consume check and existing default limits; charge raw section, symbol and program/section module name bytes in both text and JSONL before escaping or hex encoding. CA-004: charge each accepted IRX candidate's entries before choosing the serializer; preserve candidate/scan limits and summary semantics. Document partial-output refusal and unchanged ordinary formats. New CLI CTest covers exactly 16 MiB and one additional byte of symbol names, a shared section-name charge, repeated module observations, exactly 1000000 IRX entries and one additional entry in each mode. Large output discarded. Existing optional audit fixture remains reproducible. CI pending; no local build claimed.

### CA5 — bounded shared name resolution, first batch

CA-007/008 83c28ef: integrated 48077074331 and sanitizer 48077074458 pass 153/153, including directed snapshot CTest and both consumers; integrated historical 816/816. CA-003/004 fc45a7b: integrated 48077655473 and sanitizer 48077655323 pass 154/154, including exact-limit and excessive inspection controls, both consumers and integrated historical 816/816. These findings are accepted in their tested scopes.

CA-005 core: add an independent per-operation bounded resolver, with 16 cached immutable table intervals and a 256 MiB default logical scan budget including terminators. Suffix hits retain exact byte views; distinct spans and invalid offsets cannot reuse a cached endpoint. Work exhaustion maps to existing discovery/GP/range work-limit results; raw accessors remain unchanged and malformed non-function symbols still refuse. ELF text/JSONL preserve separate output budgets. Directed CTest covers exact scan budget, repeated/suffix lookups, byte identity, malformed names and consumer behavior. New CI pending; named debug and DVP consumers remain outstanding. No local full-source build available.

### CA5 — named debug and DVP lookup migration

Named MDEBUG, DWARF1 and ERX section scans now use the bounded lookup; ERX shares it across library/stub inspection. DVP name resolution and exact shadow-name comparison share one lookup across candidate mapping, preserving malformed/ambiguous statuses and treating resource exhaustion distinctly. Text and JSONL DVP name output share the 16 MiB cap. Raw DVP name access remains unchanged. Directed tests cover cached names, shared comparison work, exhausted budget, invalid names and exact mapping identity; parser fuzz sampling cross-checks raw versus bounded symbol access and borrowed pointer identity. CI/fuzz validation pending; no private retail or physical hardware claim.

### CA3 — fixed VIF payload consistency

Source inspection established the same read-before-write overlap issue for the four-word STROW/STCOL retirement loop as for MPG. Stage all four words before assigning the destination vector. Directed tests cover both separate commands, STCOL input beginning in ROW and overlapping the first three COL lanes, truncated input without state publication, and unchanged data/micro memory. The original loop would overwrite the second payload word on its first lane write. This is a host storage-contract correction, not guest timing evidence. CI pending; no local reproduction claimed.

### CA4 — build, interchange and peer report review

Reviewed top-level CMake target configuration, strict warning options and private CLI output completion, the native CLI numeric conversion paths, integrated/sanitizer workflow configuration and scoped content-addressed compiler cache. No CMake/package version change, dependency or Windows restoration justified. Existing serializers remain separate where output contracts differ; shared ELF/IRX resource accounting and name lookup address the reproduced inconsistencies rather than rewriting the CLI dispatch. SRXGEN report flags were sliced from the compiler invocation, omitting -O2: now construct the compiler invocation and stable report flags from the same list, with transient include paths kept separate. Optional pinned peer comparison will validate the metadata-only harness correction. Other peer evidence identities and accepted limitations remain unchanged. This is a scoped maintainability review, not exhaustive verification of every optional adapter.

### CA5 — opt-in final compiler and CLI parity gate

Use the existing integrated Linux workflow with an explicit [review-acceptance] push marker to rerun standalone public header compilation, strict -O1 compilation of all seven CLI translation units and -O0/-O3 of ee-elf. Compare normal ELF text/JSONL, IRX text/JSONL, entries/calls/GP discovery and repeated-symbol controls byte-for-byte against the exact pre-accounting revision 6103bcf1da3e8ef7e56c220f6f796139bdf01944. The opt-in gate preserves source/compiler/header/parity evidence; ordinary push and Windows policy unchanged. This checks original synthetic fixtures only; it does not establish private retail parity or reproduce the prior Debian GCC 14.2 host unless the toolchain identity matches. CI pending.

### Integrated review checkpoint

See [consolidated validation report](../validation/code-review-acceptance.md) for current dispositions and exact revision/run table. CA-005 first and extended commits passed integrated/sanitizer 155/155, both consumers and historical 816/816; expanded fuzz [48079202553](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48079202553) completed 50000/100000. Fixed VIF payload [1bbaa06](https://github.com/twist84/EmotionEngine-Reference/commit/1bbaa060c7e8014c9afb9f53e3447c58b8d60d91) passed integrated and sanitizer 155/155. Optional peer [48080107188](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48080107188) passed after metadata correction. Final opt-in compiler/parity acceptance pending. No new private retail claim.

### Final scoped acceptance — 2026-12-08

Final compatibility revision [a653019](https://github.com/twist84/EmotionEngine-Reference/commit/a65301919c65788a340a3daceec8e29b4d953cd5), Linux [48080323424](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48080323424), job 147526269551: completed successfully; log-confirmed 155/155 CTest, 816/816 historical, both consumers, 152/152 standalone headers, 7/7 strict -O1 CLI builds plus ee-elf -O0/-O3, 10/10 ordinary synthetic CLI byte parity. Artifact 16175968133, reported SHA-256 ee08c26350791a5133b5f76342eed0645844d086f17a2dd2077b6a812f6653c8 (reported metadata and log agree; not independently downloaded). The subsequent checkpoint is documentation-only, verified by exact revision comparison. All nine findings addressed and CA1–CA5 accepted within their stated scope; historical pending notes above describe their original observation time. See [final acceptance](../validation/code-review-acceptance.md). Windows and private retail remain deferred; no new architectural phase authorised.
