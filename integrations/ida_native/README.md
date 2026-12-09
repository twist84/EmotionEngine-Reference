# Emotion Engine Reference — native IDA 9.4 plugin

An optional C++23 consumer of the independent reference library. It is not an
IDA processor module, loader, debugger plugin or replacement MIPS decoder.
The existing IDAPython bridge is unchanged.

## Build

[Build qualification and independently verified packages](../../docs/validation/ida-native.md). Live acceptance remains pending; use a disposable IDB for mutation testing.

CI packages x64 Windows and Linux Release builds separately, with plugin-only binaries, SHA-256, build provenance and the live acceptance checklist. Download the matching successful workflow artifact; SDK stubs and proprietary IDA files are not distributed in the package. Verify the checksum before installing. A successful SDK build does not establish live runtime compatibility.


Pin the public [IDA SDK 9.4.0 SDK.1](https://github.com/HexRaysSA/ida-sdk/tree/2a9143f2f4abd7f54fe20d1e40fb68391d19c4cb)
(`IDA_SDK_VERSION == 940`). No earlier SDK compatibility layer.

From a Visual Studio Developer Command Prompt with CMake 3.25+, Ninja and
a C++23-capable compiler:

```cmd
git clone --branch v9.4.0-sdk.1 https://github.com/HexRaysSA/ida-sdk.git C:\Dev\ida-sdk-9.4
set IDASDK=C:\Dev\ida-sdk-9.4
cmake -S integrations/ida_native -B build-ida -G Ninja -DCMAKE_BUILD_TYPE=Release -DIDABIN=%CD%\build-ida\out
cmake --build build-ida
ctest --test-dir build-ida --output-on-failure
```

Copy only the resulting plugin DLL from `build-ida/out/plugins` into
`%APPDATA%\Hex-Rays\IDA Pro\plugins` and restart IDA 9.4.
Linux uses the same configure/build commands with IDASDK set in the shell
and the resulting SO in the user's IDA plugins directory. IDA supplies libida.so; the plugin does not embed the SDK stub directory in its runtime search path. No IDA SDK is
required for the ordinary reference library or its installed package.

SDK-free adapter tests:
```sh
cmake -S integrations/ida_native -B build-ida-core -G Ninja -DEE_IDA_BUILD_PLUGIN=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-ida-core
ctest --test-dir build-ida-core --output-on-failure
```

## Usage

Operation selection uses native IDA radio groups with full action labels on separate lines and standard OK/Cancel buttons. Select an action, then OK (or Cancel/Esc to leave). Existing Yes/No mutation confirmations are unchanged and default to No. No custom long button captions are used.

The initial operation dialog offers **ELF analysis** or **Reference views**.
Reference views offers **Inspect instructions** or **Hardware / ABI**.
Instruction inspection uses the current initialized static IDB bytes, not a
linked ELF snapshot or debugger memory. Explicitly choose EE/COP2, VU0 or
VU1, word-aligned IDB start, 1–4096 words/pairs and the architectural byte PC.
For rebased EE images supply the linked PC; VU micro-memory PCs are independent
of the IDB address. The full extent must fit the selected architectural
address space. The searchable list exposes raw words, decoded domains,
selector/support status, reference disassembly, operand access, effect hints,
review flags and VU I/E/M/D/T control bits. VU pairs use little-endian lower/upper
memory order; the I bit preserves the lower literal. Selecting a row prints
versioned instruction metadata and rechecks the complete word/pair before
navigation. No instruction creation, processor replacement, or inference that
selected bytes are code. The ELF analysis branch retains SHA-256 verification.


The processor gate uses IDA's MIPS family ID and endianness, not the variant short name. Select MIPS R5900 (Sony Playstation2) little endian for PS2 executables.

Open a little-endian MIPS ELF in IDA, invoke **Edit > Plugins > Emotion
Engine Reference: discovery**, and select the original linked ELF. The
chooser shows linked virtual address, IDB navigation address, retain/withhold/
conflict disposition, independent discovery counts, pointer flow, selector
and reference disassembly. Filter or sort using the chooser; select a row to choose Navigate or Inspect flow. Inspect flow opens a separate searchable list of ordinary words and delay observations, with boundary, raw word, parent, successors, nontraversed call targets, provisional return continuations and indirect hints. A 256-node bounded walk refuses rather than showing partial results on exhaustion. Optional shared-membership analysis runs the library's bounded relationship pass across all retained entries, logging shared ordinary/delay counts, incoming/outgoing candidate relations and provisional direct/indirect thunk evidence. It can independently refuse without suppressing a successful single-entry report. Rows lacking matching initialized file-backed bytes are not
navigable. A rebased IDB is mapped by file offsets, not assumed image base.

The IDB relation, function start, chunk start and item type columns show current database observations independently of reference dispositions. Before scanning, the complete selected ELF must match the size and SHA-256 stored by the IDB loader. Missing (including all-zero) digest, wrong size or different digest refuses the scan; no override. This does not imply that the database bytes or all mappings are unchanged. Each navigated word is still checked independently.

### Function boundary reconciliation (IDA10.1, read-only)

From ELF analysis select Entry and boundary views, then Function boundary
reconciliation. The bounded inventory groups retained, byte-verified
candidate entries by observed IDA function start. Groups with interior
entries are sorted by corroborated interior count (ELF entry, symbol,
direct call or frame evidence), then total interior count. The displayed
entry chunk extent is not the total size of a function with tails. Select
an owner, then a candidate to inspect its bounded walk with per-word
current owner, chunk and item classification. Unverified, unowned,
chunk-only and excluded entries are separately counted. A shared tail may
have other owners not represented by the current owner query. This is
diagnostic evidence, not a split plan or proof of distinct functions.
No function or instruction modification is performed by this view.

### Indirect evidence (read-only)

After input identity verification choose **Other ELF views**, then **Indirect evidence**. The bounded scan uses the reference's linked-load and
guarded absolute/relative switch recognizers, with no assumed GP. Every raw
slot remains visible including invalid targets. Target totals are aggregate
counts over all observations of that destination (not per-row proof):
loaded/switch, exact raw pointer slot/target matches, array and family
corroboration, and existing entry disposition. Relative slots do not gain
absolute-pointer corroboration. Shift+Enter navigates to the transfer
instruction; select a row to navigate to the target or slot, independently
requiring matching bidirectional file mapping and four initialized bytes.
No switch registration, cross-references or ownership changes. Linked
bytes are not runtime memory. The browser caps combined rows at 65536 and
refuses globally on scan/correlation budget failure. It does not yet expose
object-dependent dispatch, vtable or writable-slot assignment analysis.

### Selective creation (opt-in)

After inspecting a candidate with the optional shared-membership pass, choose the creation preview. Only a retained ELF-entry, symbol, direct-call or frame candidate with a complete contiguous bounded walk, an exact JR RA return, no omitted (node-limited or empty) relationship walks, no observed shared memberships, related entries, thunk, other interior retained entry, incomplete boundary or unsupported indirect exit qualifies. Every word must map bidirectionally and match the original file, be an existing four-byte code head, belong to one executable segment, and have no existing function or chunk on any byte. Auto-analysis must be idle. The explicit half-open IDB range is shown for confirmation (default No), then all current database checks are repeated before a single add_func call with explicit bounds. IDA's returned function bounds are checked; failures or differing bounds require manual review, not automatic rollback. These bounded observations cannot prove absence of unobserved shared code, and IDA may perform its own subsequent analysis. Save an IDB backup before using creation. No automatic bulk creation, forced instruction decoding, function deletion, typing, cross-reference addition, commenting or patching is performed by the plugin. The scan is
bounded (64 MiB file, 100000 candidate budget and library default work
limits), synchronous and main-thread only. Cancellation is available before
the scan; the bounded scan itself is not interruptible. All evidence is
provisional. Matching original file identity and individual mapped words do not prove function ownership or whole-IDB identity. No guest execution or live debugger
memory. Donor IDB import and live IDA runtime qualification remain
future work. See [live acceptance checklist](ACCEPTANCE.md). SDK build and synthetic adapter tests are distinct from live IDA.

### Hardware and ABI reference (read-only)

The searchable hardware catalogue separates source-observed MMIO names,
COP0 and VU control slots, observed MMIO policies, primary register
inventory (manual edition and pages, masks, access and unresolved width
or conditions), GS index spaces and field layouts. Select a layout to
browse fields, optionally decoding caller-selected initialized IDB bytes
as a little-endian value of up to 128 bits. Unknown masks remain unknown;
no actual MMIO access, bus transaction or inferred register use.

The ABI catalogue keeps Ghidra EE and generic EABI32/EABI64 type sizes
separate, alongside the observed Ghidra argument and unaffected-register
sets, stack alignment, slot limits and CCC DBX mappings (including
unsupported indices). No calling convention or type is applied to the
database. These are source-scoped observations, not a universal EE ABI.

### Cross-build comparison and selective ELF symbol migration

From ELF analysis choose Other ELF views, then Cross-build matches. Select
a different linked donor ELF. The native adapter reuses the CLI's exact
complete-walk serializer with the same incomplete-boundary rejection and
256-node walk policy. Each image has independent mapping/key budgets.
Only one-to-one normalized shape groups are displayed; ambiguous groups
are counted, not expanded. Raw equality remains distinct from normalized
shape equality. Limited/incomplete candidates are excluded and counted;
uniqueness is relative to eligible observations, not semantic identity.

A rename preview is offered only for an exact match of at least four words,
non-pointer-only entries, return observations without unresolved nonlinking
transfers, and a unique conservative ASCII STT_FUNC name from a defined
executable donor section. Missing, malformed or ambiguous symbol metadata
leaves the comparison read-only. No donor IDB import or fuzzy-match rename.
All local walk words must match current IDB bytes and belong to one existing
function at the selected entry. Busy auto-analysis, user names and name
collisions refuse migration. Explicit confirmation defaults to No, and all
database checks repeat before one exact set_name call (no force). Back up
the IDB; no automatic bulk migration or type transfer.

## SDK contract

The pinned 9.4 SDK's `src/include/pro.h`, `kernwin.hpp`, `loader.hpp`,
`bytes.hpp`, `nalt.hpp`, `idp.hpp` and out-of-tree CMake documentation
were reviewed. The SDK is not vendored. No new reference-library API is
required.

### Initial replacement inventory (IDA10.2, read-only)

IDA10.2 initial planner inventories bounded candidate walks for one observed entry chunk, with separate ordinary/accepted-delay membership, linked ranges, overlap counts, verified mapped coverage and same-owner code coverage. Refused walks remain visible; no mutation. Entry-chunk coverage now includes exact uncovered intervals, bounded IDB word-start classifications, verified mapped intervals and observed chunk starts. Dedicated modal replacement chooser shows candidate evidence and range summaries; selected-row details retain refusal counts. Full multi-chunk and all-owner validation remain IDA10.3 work. Selecting an owner opens the provisional replacement chooser, with output-window aggregate coverage; selecting a row prints exact linked and mapped intervals and observed chunks, then opens the existing flow browser. If planning refuses, the existing candidate browser remains available. Gap classification examines at most 1048576 aligned IDB word starts; unexamined words remain explicit. First/end columns summarize the outer bounds, not a contiguous range when multiple intervals exist. Limits: 512 candidates, 262144 rows, 32 million allocated mapping-work units, 64 MiB entry chunk; no repeated all-image relationship pass. Coverage is deduplicated by mapped EA, overlaps by linked PC. A provisional contiguous label is not permission to create or split functions.

### All-chunk ownership inventory (IDA10.3 initial, read-only)

IDA10.3 initial read-only all-chunk inventory enumerates the selected function's entry and tails using the pinned EA-based SDK, records every reported tail referer and primary owner, validates sorted nonoverlapping ranges and referer sets, and calculates per-chunk/aggregate mapped coverage with shared bytes separate. Candidate grouping originally used the primary observed owner. IDA10.3.2 expands boundary grouping to all reported tail parents using a bounded stable per-chunk cache, records unresolved parent sets separately, and exposes shared walk words plus other retained/corroborated entry memberships as conflicts. Non-primary parents participate in candidate planning; shared/unknown/competing-entry observations prevent the provisional contiguous label. Limits: 4096 cached tails, 65536 referers, 262144 owner memberships. This is not final mutation eligibility. Metadata/xrefs, stale previews and final eligibility remain open. Limits: 4096 chunks, 65536 referers, 64 MiB aggregate chunk extent. Output lists exact chunk extents and parent addresses. Shared bytes are counted once for the selected owner's coverage and separately reported, never treated as exclusive. No ranges between chunks are counted. Invalid or unavailable snapshots refuse the full-owner report without suppressing the entry-chunk view.

### Owner metadata inventory (IDA10.3.3, read-only)

IDA10.3.3 records selected owner entry name/flags/frame sizes and comment presence, bounded aligned word-start user-name/type/comment observations, exact four-byte code-item and executable-segment checks, and directional code/data/user cross-reference counts including owner-external endpoints. Limits 262144 word starts, 1048576 xref visits, 64 metadata sample addresses. Auto-analysis state observed at start/end; unexamined words and xref exhaustion explicit. This is a read-only presence/count inventory, not a full metadata serialization, stale snapshot, or proof that interior-byte metadata is absent. Internal references may appear in both directional counts; owner-external means outside the observed chunk union, not necessarily another function. No automatic preservation or mutation is implemented.

### Scoped reconstruction snapshots (IDA10.3.4, read-only)

IDA10.3.4 captures bounded exact scoped owner snapshots before/after the replacement chooser: stored input identity, current entry metadata and all chunk parents, byte values and offset/flags/owner/chunk observations for four bytes per word, word-start item/segment/name/comment/serialized type fields, sorted directional xrefs. Compares values rather than aggregate counts; refuses changed observations or unavailable recheck. Missing initial capture permits read-only inspection only. Limits 65536 words, 262144 xrefs and 16 MiB text/type data. Not an atomic IDB snapshot or full metadata export; interior-byte names/types/xrefs, dependent named type changes, proposed words outside owner chunks and final mutation-time revalidation remain outside this scope.

### Conservative reconstruction review (IDA10.3.5, read-only)

IDA10.3.5 adds a conservative read-only reconstruction review: unchanged scoped snapshots and matching ELF identity; one exclusive entry chunk; at least two corroborated complete disjoint candidates exactly partitioning all verified same-owner code bytes; exact four-byte instruction/ownership/mapping observations and single executable segment; cross-partition code references must be calls to entries (or outbound calls). Fresh bounded plan comparison before reporting a reviewable proposal. Metadata presence is reported, not restored. No mutation authorization; shared tails, gaps, ambiguous entries and unresolved boundaries remain inspection-only. Interior-byte metadata/xrefs, named-type dependencies, function-local metadata and final mutation-time revalidation are not fully captured.

### Reconstruction application core (IDA10.4.1, not wired to IDA)

IDA10.3.5 d67831c: Linux SDK 148418446385 passed 1/1; standalone 48336371216 job 148418447255 passed 168/168, historical 816/816 and both consumers. Windows SDK 148418445783 failed C4456/C2220 on a shadowed test variable (row), renamed to partition_candidate. IDA10.4.1 adds a standalone callback-driven reconstruction application core: explicit confirmation and revalidation, exact partition checks, in-place shortening (no original deletion), per-range occupancy and boundary verification, final verification, stop-on-failure and explicit mutation-attempt/verified-range reporting. Synthetic success/cancel/stale and each failure-stage test. No SDK mutation callbacks wired; wait for corrected IDA10.3.5/10.4.1 gates before enabling live application. Metadata preservation, preview/confirmation UI and final mutation-time revalidation remain outstanding.

### Experimental native reconstruction (IDA10.4.2)

IDA10.4.1 corrected 924547e SDK 48337117141 (148421122938 Windows, 148421123642 Linux) passed 1/1 each, standalone 48337117106 (148421122260) passed 168/168, historical 816/816 and both consumers. IDA10.4.2 wires the synchronous application core to pinned EA-based set_func_end/add_func, preserving the original entry without deleting it, default-No explicit whole-partition confirmation and output ranges, fresh plan/snapshot/metadata checks immediately before the first mutation, per-byte occupancy and exact single-chunk ownership checks, final function count and scoped byte/item/name/type/comment verification, and partial-failure reporting. Initial metadata policy refuses nontrivial flags/frames/colors, comments/types, interior names/references, data/user xrefs. No automatic rollback; final xref equivalence, full local metadata and unrelated-state verification remain outstanding, and subsequent auto-analysis can alter results. Experimental live path requires disposable IDB qualification; strict policy can refuse real oversized owners.

### Scoped reconstruction preservation (IDA10.4.3)

IDA10.4.2 a8a9ff0 SDK 48338042291 (148424426395 Windows, 148424426880 Linux) passed 1/1 each, standalone 48338042300 (148424425713) passed 168/168, historical 816/816 and both consumers. IDA10.4.3 permits existing word-start names/comments, function comments and data/user xrefs under preservation verification; captures all unrelated function entry ranges (65536 cap) before confirmation and rechecks before/after application; compares sorted exact scoped xref records post-application and preserved word fields, not counts. Nontrivial frame/flags/color, type info and interior-byte metadata remain refused. Existing names/comments/xrefs are not rewritten or restored on failure; exact verification is immediate only and unrelated entry ranges are not full unrelated metadata/tail verification. Subsequent auto-analysis remains unqualified.

### Application diagnostics (IDA10.4.4)

IDA10.4.3 b5621c5 SDK 48339981968 (148431428714 Windows, 148431427920 Linux) passed 1/1 each, standalone 48339981808 (148431427783) passed 168/168, historical 816/816 and both consumers. IDA10.4.4 adds address-specific metadata refusal diagnostics, pre-confirmation function-count capture, separate stale-plan/snapshot/unrelated-entry diagnostics, per-range byte/item/metadata verification immediately before each creation, exact retained function metadata comparison except explicitly allowed analysis flags, interior-byte metadata rechecks and detailed post-application verification failures. Warns when auto-analysis is pending; no automatic wait or rollback. No broadening of frame/type policy. Live IDB qualification, full unrelated metadata/tail verification and subsequent analysis remain outside acceptance.

### Testing the reconstruction DLL (IDA10.5)

Download the matching platform artifact from the successful **Optional IDA 9.4 native integration** workflow for the desired commit. Extract the package and verify the digest in SHA256SUMS.txt and commit provenance in BUILD.txt. Close IDA before replacing the plugin. Keep the previous binary and test only a disposable IDB copy. The current experimental action is available through Entry and boundary views > Function boundary reconciliation: select an existing owner and a proposal; examine the exact full-partition ranges in the output window. The default-No dialog is the only reconstruction authorization. Refusals leave the database unchanged; a failed mutation may not. See ACCEPTANCE.md for immediate, post-auto-analysis and reopen checks. No guarantee of reconstruction for an arbitrary oversized function or of automatic metadata restoration.

### Exact candidate overlap inspection (IDA11.1)

IDA11.1 retains per-candidate accepted ordinary/delay membership with verified mapped word coordinates and reports exact selected-versus-peer common linked ranges, common IDB ranges only when both observations agree, role differences, exclusive counts, entry containment and incomplete/empty peer counts. Aggregate membership bounded by max_plan_rows; 128 output runs with explicit omitted counts. Synthetic common 19-word region, mixed-role/mapping disagreement and limit tests. No inference of shared epilogues or independent function ownership; IDA10 mutation eligibility unchanged. Select a candidate in the replacement chooser and inspect the output window; common ranges are evidence, not a prescription to create IDA tails.

### Structured overlap shape (IDA11.2)

IDA11.2 retains structured successor edges, traversal and delay execution flags, accepted delay-parent associations and exact jr ra terminals in bounded candidate plans. Selected/peer classification validates complete reachable ordinary graphs and matching common roles, mappings and controls; reports directed/mutual ordinary entry reachability, full walk containment and a closed common return region only if both private regions enter it and all common graph paths terminate at exact returns with matching delay observations. Calls/provisional return edges, cycles and non-return terminals within common region are not accepted as closed exit evidence. Structural hypotheses only, no ABI or independent ownership proof. Synthetic positive, alternate entry, mapping conflict, incomplete and cycle tests. Mutation policy unchanged.


### Read-only candidate chunk partition core (IDA11.3.1)

IDA11.3.1 adds an SDK-independent bounded candidate-membership chunk partition: complete structured walks required; linked and mapped word coordinates and ordinary/delay roles retained; runs split at candidate entries, membership changes or either coordinate discontinuity; candidate parent sets sorted deterministically, no primary owner selected. Duplicate entries, mapping aliases/disagreements, role conflicts, incomplete walks and work exhaustion refuse the partition. Original entry-chunk uncovered ranges carried through without classifying or modifying data. Owner without chunk now reports incomplete ownership. Synthetic shared, separated, alternate-entry, multiple-parent, mapping and limit controls. No new mutation eligibility. CI pending; next integrate structural overlap classifications, observed IDB chunk/parent evidence and chooser diagnostics.


### Selected candidate chunk review (IDA11.3.2)

IDA11.3.2 wires the read-only partition to selected-row output and validates the current selected-owner chunk inventory. Exact candidate runs are classified using bounded cached all-parent-pair structural overlap checks for each displayed shared run; mixed evidence stays unresolved. Intersections preserve actual existing chunk parent sets and primary owners separately from candidate membership; outside selected-owner scope is explicitly unknown, not unowned. Output limits 128 runs, 512 parent rows and 512 intersection pieces with omissions reported; pair work capped at 4 million units. Incomplete group walks refuse the partition, leaving existing overlap diagnostics available. Synthetic shared-exit, alternate-entry, role-conflict, independent contiguous, observed primary distinct from selected, outside-scope and budget controls. No change to mutation eligibility. CI pending; next IDA11.3.3 qualify practical handling of incomplete peers and exact delay-parent/ownership evidence before embedded data.


### Partial candidate membership (IDA11.3.3)

IDA11.3.3 initial partial-membership fallback retains verified mapped observations from incomplete walks and lists incomplete entries, including empty peers. Strict complete partition remains default; fallback is read-only, suppresses every exclusive/shared-exit/alternate-entry classification when any peer is incomplete, and still refuses conflicting role/mapping observations. Missing mapped words remain unknown. Output caps incomplete-entry detail at 128. Added synthetic incomplete/empty peer and strict-conflict controls. CI pending; exact per-parent delay association and observation checks remain before IDA11.4.


### Exact per-walk chunk evidence (IDA11.3.4)

IDA11.3.4 retains exact per-walk mapped word ownership observations (item, primary, chunk, parent set, completeness; aggregate parent budget 262144), including incomplete observations. Selected-run evidence reports per-candidate accepted delay-parent associations, cross-run pairs, absent associations and missing/conflicting existing ownership observations without merging candidate and IDB parents. Evidence work capped at 262144 units per run, eight displayed runs and 512 delay rows with omissions explicit. Synthetic shared delay, conflicting primary, missing association and work-limit controls. No new mutation eligibility. CI pending; next qualify IDA11.3 and proceed to IDA11.4 embedded data preservation.


### Embedded data item inventory (IDA11.4.1)

IDA11.4.1 starts read-only embedded data inventory for uncovered regions of all validated selected-owner chunks. Verify complete IDB item extents within a gap, data head/tail membership per byte, loaded byte, contiguous original file offsets, reciprocal mapping and exact original bytes, observed owner/chunk and shared parent count. Explicit refusal for unavailable bytes, partial/cross-gap items, inconsistent membership/mapping/ownership and shared chunks. Bounds 262144 byte visits, 4096 observations, 128 output rows. Synthetic positive, crossing, byte mismatch, missing byte, shared and budget controls. No data detachment, cross-reference/metadata preservation claim or mutation authorization. CI pending; next IDA11.4.2 exact byte-level data references and metadata evidence.


### Embedded data byte metadata and references (IDA11.4.2)

IDA11.4.2 adds a read-only scoped data-item snapshot for fully observed data items: exact byte value/offset/flags, names, comments, repeatable comments, serialized type/fields, and sorted directional code/data/user xrefs at every byte including interiors. Rechecks data item extent and mapping during capture; requires idle autoanalysis before/after. Records skipped items and incomplete inventory separately; 65536 bytes, 262144 references, 16 MiB strings, 128 displayed xrefs. Synthetic interior metadata and refs, exact change detection, offset mismatch and limit/busy refusals. Snapshot diagnostic only: not yet retained across application; dependent types, operand metadata, full item metadata and post-mutation verification remain unqualified. CI pending; next IDA11.4.3 review data preservation policy and pre/post comparison boundaries.


### Scoped data preservation review (IDA11.4.3)

IDA11.4.3 adds conservative scoped preservation review: complete inventory without skipped items, complete candidate membership, exact gap coverage, no mapped candidate code intersection, validated byte coordinates and scoped references. Typed data and code references remain review-only. Recheck original bytes during native snapshot capture. Exact comparison distinguishes incomplete scope, item layout, byte/metadata and reference changes; recapture must use the original fixed data scope after detachment, not the new owner gaps. Synthetic positive, incomplete, overlap, missing item, type and reference controls. No mutation eligibility change; dependent types/operand metadata and live pre/post recapture still unqualified. CI pending; next IDA11.5 frame and stack metadata inspection.


### Stack-frame inventory (IDA11.5.1)

IDA11.5.1 adds SDK-independent read-only frame inventory and native reporting using pinned IDA 9.4 frame.hpp, funcs.hpp, typeinf.hpp EA-based copy APIs (SDK 2a9143f). Captures frame ID, locals, saved register bytes, purged argument bytes (not total argument size), frame pointer delta, total UDT bytes, four frame part bounds, serialized frame type/fields/comments, bit-coordinate member names/comments/flags, signed cumulative SP change points and register-variable lifetimes/names/comments. Explicitly distinguish absent frame, refused observations, limits and IDA metadata versus guest stack evidence. SP points may lie at chunk end; regvar lifetimes may span gaps. 65536 aggregate records, 16 MiB validated text, 128 displayed rows; SDK-owned copies fetched before validating text/member size. Synthetic absent/present, malformed layout, out-of-scope point, absent-frame conflict, limits and equality controls. No frame edits or new mutation eligibility. CI pending; next IDA11.5.2 exact candidate-specific stack observation and frame metadata policy, including local labels/operand information where supported.


### Candidate-specific frame scope (IDA11.5.2)

IDA11.5.2 adds bounded candidate-specific old-owner frame-scope inspection and local-label inventory via pinned EA-based get_func_llabel_qty/get_func_llabels. Attribute recorded SP point coordinates to exclusive/shared run interiors or ambiguous boundaries (including ends), local labels to exact mapped runs, and register-variable lifetime intersections/crossings/shared portions without inferring code coverage or stack equivalence. Refuse incomplete partition or existing frame/SP/regvar/label metadata for any new preservation authorization; empty scope is observation only. Exact original frame inventory retains local labels and equality; no metadata moved or discarded. Synthetic shared/private/boundary, crossing regvar, invalid label, incomplete and budget controls. CI pending; next IDA11.5.3 review exact frame preservation and candidate-specific stack/operand observations, then IDA11.6.


### Stack operand observations and exact frame comparison (IDA11.5.3)

IDA11.5.3 adds bounded selected-candidate stack observations scoped to old-owner mapped four-byte code words, including delay slots: explicit-owner SDK get_func_spd/get_func_effective_spd/get_func_sp_delta and operand is_stkvar bit mask. Missing/partial observations remain explicit; zero SDK values do not establish architectural stack state. Exact frame and fixed stack-scope comparison distinguishes incomplete scope, frame metadata, stack coordinates and stack observation changes. Bounds 65536 words, 128 nonzero/missing detail rows; busy analysis refuses. Synthetic shared operand, nonzero, missing, changed frame, limits, partial and mapping controls. No stack variable resolution, operand repr transfer, ABI compatibility proof, or frame migration. No mutation eligibility change. CI pending; next IDA11.6.1 build conservative reviewed multi-chunk application plan and callback-based verification, retaining refusal for existing frame/stack metadata and ambiguous membership. Live acceptance remains required.


### Structural multi-chunk proposal (IDA11.6.1)

IDA11.6.1 adds structural multi-chunk preview limited to one existing exclusive entry chunk, corroborated complete independent candidate entries, verified per-word old ownership, exact returns, same-run delay associations and exact uncovered range agreement. Retain original entry; distinguish new entries, private tails, two-parent single-run closed shared-exit hypotheses and uncovered intervals. Shared primary remains explicitly undecided; existing tails, competing/weak entries and unsupported shared shapes refuse. Deterministic mapped ordering and bounded work; native preview limited to 128 rows. Synthetic two entries/shared exit, uncovered ranges, reversed candidate order, weak/unknown ownership and scope/budget refusals. Structural preview only, not a complete application eligibility gate. CI pending; next IDA11.6.2 combine stable snapshots, frame/data/code/xref checks and explicit shared primary selection with an SDK-independent callback sequence and partial failure diagnostics. No new mutation connected.


### Multi-chunk application core (IDA11.6.2)

IDA11.6.2 adds SDK-independent multi-chunk preservation gate and ordered callback application core. Requires exact stable scoped database/data/frame/stack snapshots, input identity, supported-metadata caller qualification, exact gap coverage, per-word code/data byte/mapping/ownership evidence, no frame/label/regvar/SP/stack-operand evidence, compatible source-to-target membership for non-call code references, and explicitly chosen shared primary. No automatic primary choice. Callback core requires confirmation/revalidation, validates exact original partition including preserved gaps, shortens original, creates entries, attaches primary first then remaining parents, verifies every step and final scope, and reports attempted mutation/failing step/verified count without rollback claim. Synthetic positive review/operation sequence, unresolved primary, default refusal, stale state, frame refusal and partial verification failure. Caller must still qualify unsupported operand metadata, exact source bytes, unrelated IDB state and native pre/post verification; no native mutation connected. CI pending; next IDA11.6.3 native observation and reviewed application integration, with conservative refusal and live qualification.


### Native multi-chunk evidence collection (IDA11.6.3.1)

IDA11.6.3.1 factors existing native data inventory, data snapshot and stack observer helpers for reuse. Collect native whole-old-owner snapshot, frame, exact gap metadata and all candidate stack observations twice, recheck original reciprocal ELF mapping and byte values for every captured byte, bound aggregate stack rows, and compare through the application gate with no shared primary choice. Print named refusal or matched scoped observations. Existing conservative metadata policy retained; operand and unrelated state qualification remain outstanding. No new native mutation invocation. Pinned SDK append_func_tail_ea contract checked: first append creates tail and sets primary; subsequent appends add referers to existing tail. CI pending; next IDA11.6.3.2 explicit primary selection and confirmed native shrink/create/attach callbacks, exact per-step and final fixed-scope checks.


### Explicit experimental multi-chunk application (IDA11.6.3.2)

IDA11.6.3.2 connects the experimental native path only after stable full scoped observations, original identity, conservative metadata policy, explicit shared primary address, entire bounded proposal review (128 ranges), and separate default-No final confirmation. Uses set_func_end/add_func/append_func_tail_ea; primary appended first, full referers verified each time. Precondition exact unoccupied or existing-tail checks; verifies retained/new entry, tail ownership at byte granularity, fixed original simple scalar data scopes, exact scoped references, frame and stack observations and unrelated entry ranges. No rollback; stops and reports partial/unavailable verification. Refuse manual instructions, nondefault operand representations and complex data; original frame/stack metadata remains unsupported. Final auto-analysis idle required, so queued analysis may yield unavailable verification after mutation. Immediate scoped result only; unrelated metadata and post-analysis/reopen not qualified. Synthetic expected parent inventory added. CI pending; next IDA11.6.4 native qualification and regression review on disposable IDBs. No automatic application on load.

### IDA11 final implementation qualification

IDA11 implementation and SDK/library/package qualification complete at 980f22b08fae95b2089fea9ddd5f57da7f28d398. Licensed live mutation, settled analysis and reopen qualification remain outstanding, not blockers to owner-approved read-only IDA12.1. No automatic mutation on plugin load. The multi-chunk path separates fixed data metadata from code interiors, rechecks default operand representations and distinguishes pending analysis from final preservation verification. See [ACCEPTANCE.md](ACCEPTANCE.md) for disposable-IDB tests. Do not reapply a stale plan or assume rollback.

### IDA12.1 read-only initial analysis tracing

The plugin requests processor-associated loading alongside per-IDB instances. On MIPS it registers separate processor and IDB listeners; no global hook, discovery scan, analysis queue modification or callback override. Invoke the existing plugin after analysis to print hook status, event counters and the first 256 ordered event kinds before its normal menu. The trace omits addresses and filenames. A missing newfile or final event is evidence of observed coverage only, not proof that the SDK never sent it. Fresh and reopened IDB notification ordering and instance isolation require live qualification.
