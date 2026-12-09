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
| Boundary reconciliation on oversized function | Interior retained candidates grouped by observed owner; selected walk reports owner/chunk/item; no mutation |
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
