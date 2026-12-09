# Native IDA 9.4 qualification

Optional native consumer, C++23, pinned SDK [9.4.0 SDK.1](https://github.com/HexRaysSA/ida-sdk/tree/2a9143f2f4abd7f54fe20d1e40fb68391d19c4cb). No changes to reference public interfaces, existing IDAPython bridge, or production repositories.

| Stage | Scope | SDK workflow | Standalone Linux workflow |
| --- | --- | --- | --- |
| IDA1 | Discovery browser | 48312670209 | 48312670229 |
| IDA2 | ELF identity and IDB reconciliation | 48314075272 | 48314075282 |
| IDA3 | Bounded flow and relationships | 48314740787 | 48314740872 |
| IDA4 | Selective creation | 48315395750 | 48315395882 |
| IDA5 | Indirect/switch observations | 48316121897 | 48316121926 |
| IDA6 | EE/COP2/VU inspection | 48316758442 | 48316758367 |
| IDA7 | Hardware and ABI reference | 48317671383 | 48317671564 |
| IDA8 | Cross-build comparison and donor ELF naming | 48318397751 | 48318397763 |

IDA1–8 previously accepted within build/synthetic scope, actual SDK and standalone logs inspected. IDA9 initial package runs 48320439692 and 48320439507 succeeded. Owner Windows smoke test reached the plugin, but the short-name comparison rejected correctly configured little-endian R5900. Commit 90c9720dc7d9a250ed3f1a476b46b1fb30f3ab91 changed the check to processor family PLFM_MIPS and explicit endianness. SDK run 48321508316 and standalone 48321508386 passed. These packages are superseded.

IDA9.1 commit [4584fd0](https://github.com/twist84/EmotionEngine-Reference/commit/4584fd0879061dc213b5ac40fe68cc6441f754b8) refuses creation if any retained relationship walk has no observed ordinary membership or is node-limited, and removes the Linux SDK build runtime path.

## IDA9.2 package evidence

[SDK run 48323726043](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48323726043): Windows job 148372975719 and Linux job 148372975096 both linked and passed 1/1 adapter CTest, verified PLUGIN export and uploaded their package. Linux CI also checked no RPATH/RUNPATH.

Standalone Linux [48323726023](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48323726023) job 148372975394 passed actual logs: 168/168 CTest, historical scalar/MMI 816/816 and both package consumers.

Both packages independently downloaded and inspected locally: exact archive digest against GitHub metadata, ZIP CRC, binary digest against manifest, five expected package members, BUILD.txt reference/SDK identities, Release/x64 provenance, PE32+/ELF64 little-endian x86-64 headers and PLUGIN export. Linux readelf dynamic table independently confirms no RPATH/RUNPATH, with libida.so, libstdc++.so.6, libgcc_s.so.1 and libc.so.6 dependencies. Windows objdump confirms ida.dll and MSVC/UCRT dependencies. No binary was executed locally.

| Platform | Artifact | Archive SHA-256 | Binary SHA-256 |
| --- | --- | --- | --- |
| Windows x64 | [16295351071](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48323726043/artifacts/16295351071) | ec8c7d7dc441c316496ed2c3b43a618f71a139a749b8ce739f2594540cfd4b4f | 38a556433e55aa216265cd5703e45ce86065d4aa28712357868f2eb1f1edfc38 |
| Linux x64 | [16296641069](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48323726043/artifacts/16296641069) | b2432d73b43fb5b8ddaa853b927a8f084f4719885a3603b79f42da6915272a73 | a73599d7cfd46c0d46e9cd2ddf8bab8070e7aafe76c116b286cd907f5ce1981e |

## IDA9.3 terminal build acceptance

Both SDK builds, synthetic adapter tests, package checks and integrated Linux validation passed for executable baseline 4584fd0879061dc213b5ac40fe68cc6441f754b8. Rechecked both archive hashes, CRC, provenance and binary SHA-256 against the recorded ledger; independently inspected Linux dynamic dependencies and absence of RPATH/RUNPATH, and Windows PLUGIN export. No new binary execution. IDA1–9 build/package workstream is accepted within this scope; no further implementation batch is required for this initial scope.

Status: Build and package accepted; live IDA acceptance pending. The owner must retest the corrected R5900 gate and complete the [live acceptance checklist](../../integrations/ida_native/ACCEPTANCE.md) with a licensed installation and disposable IDB. No live mutation or complete runtime claim. Ordinary library Windows gate remains deferred. Giant-function splitting, bulk migration and donor IDB import are not implemented. No private executable or IDB distribution.

Follow-up workflow-only correction: the previous RPATH/RUNPATH grep expression used double escaping and could miss the prohibited tags. The accepted binaries were independently inspected, so their acceptance is unaffected. The corrected expression uses literal parenthesis character classes; the new workflow run is not yet qualified.

Post-acceptance owner UI report: long custom action captions clipped in live IDA. All nine custom action-button dialogs replaced with native radio groups and standard OK/Cancel. No analysis or mutation-policy changes. Form serialization and return-routing controls added; SDK CI and live layout retest pending.

Dialog fix e0c455d: SDK 48325633065 (Windows 148379825935, Linux 148379826415) passed 1/1 each; standalone 48325632954 job 148379827113 passed 168/168 and 816/816 with both consumers. Live DPI retest outstanding. IDA10.1 (96f1d31) adds read-only boundary inventory and bounded ownership walk, with synthetic controls. SDK 48326474092 (Windows 148382846572, Linux 148382847038) passed 1/1 each, export and packaging checks; standalone 48326474104 job 148382847316 passed 168/168, 816/816 historical and both consumers. IDA10.2 initial planner inventories bounded candidate walks for one observed entry chunk, with separate ordinary/accepted-delay membership, linked ranges, overlap counts, verified mapped coverage and same-owner code coverage. Refused walks remain visible; no mutation. Entry-chunk coverage now includes exact uncovered intervals, bounded IDB word-start classifications, verified mapped intervals and observed chunk starts. Dedicated modal replacement chooser shows candidate evidence and range summaries; selected-row details retain refusal counts. Full multi-chunk and all-owner validation remain IDA10.3 work. Initial SDK 48328733815 failed both platforms (test-local plan redeclaration); corrected. Corrected 3460c8d SDK 48329236166 (148392767449 Windows, 148392767868 Linux) and standalone 48329236122 (148392767427) passed actual logs: 1/1 native each, 168/168 library, 816/816 historical, both consumers. IDA10.3 initial read-only all-chunk inventory enumerates the selected function's entry and tails using the pinned EA-based SDK, records every reported tail referer and primary owner, validates sorted nonoverlapping ranges and referer sets, and calculates per-chunk/aggregate mapped coverage with shared bytes separate. Candidate grouping still uses the primary observed owner; non-primary candidate discovery, metadata/xrefs, stale previews and mutation eligibility remain open. Limits: 4096 chunks, 65536 referers, 64 MiB aggregate chunk extent. IDA10.3.1 b0e20b1 SDK 48330562489 (148397593135 Windows, 148397593781 Linux) and standalone 48330562415 (148397592402) passed actual logs: native 1/1 each, 168/168 library, 816/816 historical, both consumers. IDA10.3.2 expands boundary grouping to all reported tail parents using a bounded stable per-chunk cache, records unresolved parent sets separately, and exposes shared walk words plus other retained/corroborated entry memberships as conflicts. Non-primary parents participate in candidate planning; shared/unknown/competing-entry observations prevent the provisional contiguous label. Limits: 4096 cached tails, 65536 referers, 262144 owner memberships. This is not final mutation eligibility. IDA10.3.2 1be2a39 SDK 48331453372 (Windows 148400784944, Linux 148400785586), standalone 48331453454 (148400785550) passed actual logs: native 1/1 each, library 168/168, historical 816/816 and both consumers. IDA10.3.3 records selected owner entry name/flags/frame sizes and comment presence, bounded aligned word-start user-name/type/comment observations, exact four-byte code-item and executable-segment checks, and directional code/data/user cross-reference counts including owner-external endpoints. Limits 262144 word starts, 1048576 xref visits, 64 metadata sample addresses. Auto-analysis state observed at start/end; unexamined words and xref exhaustion explicit. This is a read-only presence/count inventory, not a full metadata serialization, stale snapshot, or proof that interior-byte metadata is absent. New gates pending.
