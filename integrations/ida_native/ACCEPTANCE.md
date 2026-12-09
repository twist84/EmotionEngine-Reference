# IDA 9.4 live acceptance checklist

Use a licensed IDA 9.4 installation, matching x64 platform binary, and a disposable copy of an IDB. Record plugin SHA-256, reference and SDK commits, IDA exact version, platform, loader and input ELF SHA-256. Do not publish retail inputs, IDBs or private addresses.

| Check | Expected observation |
| --- | --- |
| Load and open plugin | Menu entry appears; no loader/link errors |
| MIPS R5900 (Sony Playstation2) little endian | Operation dialog opens regardless of processor variant short name |
| Big-endian MIPS or non-MIPS | Refused with processor name, family ID and endianness diagnostic |
| Cancel every dialog | No mutation or crash |
| All operation selection forms at normal and scaled Windows DPI | Full action captions visible on separate radio rows; standard OK/Cancel; select each action and verify routing; Escape never dispatches an action |
| Correct original ELF | Candidate chooser opens |
| Wrong ELF / missing digest | Analysis refused |
| Rebased IDB | File-offset navigation selects correct matching word |
| Changed or uninitialized word | Navigation refused |
| Flow inspection | Ordinary and delay observations separate; bounded refusal |
| Function creation, No | No function changes |
| Function creation, Yes on eligible disposable fixture | Exactly requested function bounds, no existing function deletion |
| Function overlap or data | Creation refused |
| Boundary reconciliation on oversized function | Interior retained candidates grouped by observed owner; selected walk reports owner/chunk/item; no mutation before explicit reconstruction confirmation |
| Any retained relationship walk omitted due to node limit or empty ordinary membership | Read-only inspection available; creation refused |
| Indirect view | Invalid slots retained, navigation checks bytes |
| Instruction view | EE/COP2 and VU literal/pair interpretation; PC independent of IDB address |
| Hardware and ABI views | Source scopes and unknowns retained, no database edits |
| Cross-build view | Exact and normalized matches distinct; ambiguity counted |
| Name migration, No | No change |
| Name migration, Yes on eligible disposable fixture | One exact name; user name/collision refused |
| Close and reopen IDB | Plugin remains usable; no stale chooser references |

Record actual observed results, including refusal cases and any IDA-generated secondary changes. SDK compilation, binary exports and synthetic adapter tests do not satisfy this checklist. Owner's initial live smoke test on Windows reached the plugin but exposed a false processor rejection for little-endian R5900. The processor-family predicate was corrected; repeat the smoke test with the new binary. Full runtime acceptance remains pending.

- IDA10.2: select an oversized existing owner; check the replacement chooser, output-window linked and mapped intervals, uncovered word-start classification, separate ordinary/delay counts, overlap and entry-chunk union coverage, including refusals. Confirm no IDB mutations. Full shared-chunk and reconstruction qualification remain open.

- IDA10.3 initial: compare entry/tail ranges and all parent addresses with IDA's chunk views; check that shared tails count once and gaps between chunks are excluded. Confirm refusal does not modify the database.

- IDA10.3.2: confirm shared-tail candidates appear under every reported parent and that unresolved parent sets and other retained entries are reported as conflicts. No reconstruction is authorized.

- IDA10.3.3: compare owner metadata and sampled word-start names/types/comments, executable segments, exact code heads and directional references against the IDB. Check incomplete inventory limits and auto-analysis state; do not infer mutation safety.

- IDA10.3.4: compare unchanged scoped observations and changed names/bytes/references/chunks across a preview; verify incomplete captures are explicitly read-only. Live mutation remains unqualified.

- IDA10.3.5: confirm exact exclusive partitions receive a reviewable proposal, while gaps, overlap, shared chunks, changed bytes, invalid code heads and non-call boundary references refuse. No application action yet.

- IDA10.4.1: simulated callback application must shorten the original in place, check each subsequent range, stop at the first failure, and report attempted mutations and verified ranges; no rollback or live SDK mutation implied.

- IDA10.4.2 (disposable backup only): inspect all explicit ranges; confirm No/Cancel changes nothing; after Yes verify retained original start and each new exact entry range; compare name/bytes/item/type/comment observations and inspect xrefs, unrelated functions and subsequent analysis manually. On any failure inspect/restore backup; no rollback.

- IDA10.4.3: verify existing word-start labels/comments and directional reference records remain unchanged after application; compare unrelated entry ranges rather than total count alone; test changed metadata and partial-failure reports on a disposable IDB.

- IDA10.4.4: inspect refusal address/reason; test No/Cancel, stale state and successful partition on a disposable IDB; check retained function metadata, pre-create observations and explicit immediate versus pending-auto-analysis reporting.

## IDA10.5 — Consolidated live reconstruction acceptance

**Status: pending licensed IDA execution.** SDK jobs compile, run synthetic tests, check exports and package the DLL/SO. They do not execute IDA.

1. Use the Windows-x64 or Linux-x64 artifact from the exact successful native workflow run. Check BUILD.txt (reference and SDK commits, platform, configuration, live_ida_tested=false) and SHA256SUMS.txt. Close IDA before replacing the plugin; keep the old binary. Create a disposable copy of the IDB, not just a second open view of the original.
2. Open the original input with the correct R5900 little-endian processor and wait for IDA auto-analysis to complete. Verify the operation radio rows at your normal DPI and a scaled DPI. Use Entry and boundary views > Function boundary reconciliation and select an oversized owner.
3. Record original entry bounds, chunk count, candidate count, coverage, gap/overlap counts, scoped metadata and reference counts. Select a proposal, inspect the exact ranges and any refusal messages. No or Cancel must leave all functions unchanged. A refusal is a valid outcome, not a successful split.
4. For a genuinely eligible exclusive contiguous partition, repeat the review, read every retained/created range in the output window, and explicitly select Yes. Record immediate application status, verified range count, any stopped range and each diagnostic. Do not retry on a partially modified IDB: restore the disposable baseline first.
5. On immediate success, inspect all new functions and the original entry in the Functions window. Verify exact ranges, no overlap, original name/comments, labels, instruction bytes and reference endpoints; compare unrelated functions. After auto-analysis completes, repeat the observations and reopen the IDB to check persistence. Immediate verification alone is not final live qualification.
6. Exercise a refusal case (gaps/shared tails/frame/type metadata) and a cancellation case. For failure-path testing use a disposable synthetic fixture; do not deliberately corrupt a retail IDB. Report the first diagnostic and whether a mutation was attempted. Do not publish retail ELF files, IDBs, or private address inventories.

Live evidence template: reference commit; SDK commit; DLL/SO SHA-256; IDA version/OS/DPI; ELF digest; scenario; pre-review counts; selected outcome (refused/cancelled/applied/partial); immediate verification; post-auto-analysis verification; reopen result; unexpected changes. Until observed, each result is pending.

- IDA11.1: select a candidate with overlapping walks; compare exact common linked/IDB ranges, ordinary/delay membership and entry containment against both walks. Record incomplete peers and omitted runs. No new mutation authorization.

- IDA11.2: inspect selected/peer overlap shape and ingress, exact return and containment counts; distinguish observed ordinary-entry reachability from a common closed exit region. Verify no ownership inferred from address order and no new application eligibility.

- IDA11.3.1: synthetic core must preserve exact linked/mapped runs and sorted candidate parent sets, split at entries, refuse incomplete or conflicting observations, and treat a missing owner chunk as incomplete. Chooser integration remains pending; no new IDB mutation authorization.

- IDA11.3.2: inspect selected-row candidate chunk runs and shared-exit/alternate-entry pair counts, separately from observed existing IDB parents and primary. Verify outside-scope intervals remain unknown, omitted output is counted and incomplete groups do not silently drop peers. No expanded mutation authorization.

- IDA11.3.3: inspect incomplete and empty peer inventories, verify that known mapped runs remain visible without exclusive/shared-exit/alternate-entry claims; conflicting mappings or roles must still refuse. No new mutation authorization.

- IDA11.3.4: inspect per-entry delay associations and missing/conflicting existing ownership observations. Verify cross-run delays remain explicit, output bounds are reported, and no primary is selected or rewritten.

- IDA11.4.1: inspect all owner-chunk gaps; verify full data-item extents, byte mappings and observed ownership rather than word-start classification. Refuse cross-gap items, unavailable bytes, conflicting mapping/ownership and shared chunks. Do not detach or redefine data.

- IDA11.4.2: inspect interior-byte metadata counts and exact directional reference rows for fully observed items; verify skipped items, incomplete inventory, busy analysis and bounded refusal are visible. No data modification or preservation guarantee.

- IDA11.4.3: verify complete fixed data scope, exact gap coverage and refusal of code overlap, unsupported types and code references. Later application must recapture the original item extents and compare byte metadata and references, independently verifying ownership changes. No expanded mutation authorization.

- IDA11.5.1: inspect frame presence, frame parts (byte offsets), member offsets/sizes (bits), signed cumulative SP change points and register variable lifetimes. Verify refusal of incomplete or inconsistent observations, report limits, and retain existing frames unchanged.

- IDA11.5.2: distinguish SP point run interiors from ambiguous boundaries, exact local-label membership and intersecting/shared/crossing register-variable lifetimes. Do not infer new frames or compatible stack state from old-owner metadata. No expanded mutation eligibility.

- IDA11.5.3: inspect old-owner SP values and stack-variable marks for mapped code and delay slots; require exact scope and metadata comparison, refuse incomplete capture and do not infer a compatible guest frame from identical IDA values. No expanded mutation authorization.

- IDA11.6.1: inspect exact retained/new entries, private/shared tails and uncovered ranges. Refuse weak/incomplete/competing candidates, existing tails, unverified ownership and unsupported shared regions. Shared primary is undecided. No expanded mutation authorization.

- IDA11.6.2: verify stable scoped observations, explicit shared primary, exact step order, default refusal, stale state and partial failure reporting in synthetic callbacks. Native operation and metadata qualification still required; no new live mutation authorization.

- IDA11.6.3.1: inspect named native gate refusals, original byte mapping checks and stable all-candidate stack/data/frame observations. No automatic primary or multi-chunk mutation.

- IDA11.6.3.2: disposable IDB only; verify default-No refusal, explicit shared primary, exact retained/new entry and referer inventories, fixed data bytes/metadata/xrefs, failure-stop and immediate verification. Reinspect after auto-analysis and reopening; no rollback guarantee or unrelated metadata qualification.

## IDA11.6.4 — Disposable-IDB live qualification

Status: implementation/SDK/package accepted; licensed execution outstanding. Use exact revision 980f22b08fae95b2089fea9ddd5f57da7f28d398 from native workflow 48372991141. Check BUILD.txt and SHA256SUMS.txt; close IDA before replacing the DLL/SO. Keep the original plugin and untouched database. Create a separate disposable copy for each confirmed mutation or alternative shared primary. Use original PS2 ELF, correct little-endian R5900 processor, and idle analysis. In Entry and boundary views > Function boundary reconciliation select an oversized owner; capture output and exact before ranges, parents, data items, refs, frame/operand metadata and unrelated entry ranges. Do not force an ineligible owner to pass.

| Case | Required observation |
| --- | --- |
| Default-No or Cancel at review/final prompt | No mutation; unchanged entry/chunk inventory |
| Eligible contiguous partition | Original entry retained; exact new entry ranges |
| Eligible private non-contiguous tail | Exact tail range and sole parent |
| Eligible two-parent shared return tail | Both referers, exact primary, no extra parent |
| Alternate shared primary | Repeat from untouched copy; selected other primary retained |
| Embedded scalar data | Fixed item addresses, extents, bytes, names/comments and directional refs unchanged; no function ownership |
| Existing unsupported frame or operand metadata | Explicit refusal, no mutation |
| Immediate result | Record verified steps and exact disposition; pending analysis is not final success |
| After analysis settles | Independently compare all original proposal ranges, parents, data, references and metadata; record changes |
| Save/close/reopen | Repeat comparisons; record any secondary changes |

If no eligible specimen is found, record unavailable rather than pass. On partial failure or pending final checks, do not apply the old plan again. Restore the untouched copy if needed. Report platform, IDA version, reference/SDK revision, case, before/after ranges and status; keep retail bytes and IDBs private. The previously observed oversized owner with existing frame metadata is a refusal control, not an eligible shared-return demonstration. No rollback, complete unrelated metadata preservation or automatic deferred verification is promised.

## IDA12.1 — Initial analysis trace live acceptance

Use the matching successful SDK package, close IDA before replacing the plugin, and retain the previous binary. Open a fresh original PS2 ELF with the little-endian R5900 processor, using a new disposable IDB (not an existing IDB copy). Allow initial analysis to settle. Invoke Emotion Engine Reference: discovery, cancel the normal menu and capture the preceding EE analysis trace output. Record hook registration status, ordered prefix, omitted count and all event counters. Missing events must be recorded rather than inferred. Save/close/reopen, invoke again and compare newfile/oldfile and independent trace state. Repeat with a second fresh IDB; check no inherited counters. Compare function counts and boundaries with a fresh baseline created without this plugin under identical loader/analysis settings. No callback returns other than zero, automatic mutation or queue modification are intended. Live coverage, callback ordering and instance isolation remain unqualified until observed.
