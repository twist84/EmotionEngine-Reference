# J2.1 — BozoEngine discovery and symbol recovery source screen

2026-12-08. Pinned [TheBozos/BozoEngine cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d](https://github.com/TheBozos/BozoEngine/tree/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d). Source-inspected only at this checkpoint; no retail analysis, peer execution or reference ownership change. Relevant [existing discovery model](discovery.md) and [I4 acceptance](../validation/phase-i4-acceptance.md) stay controlling.

| Exact file / blob | Lines | Observed policy |
| --- | --- | --- |
| [analysis.cpp](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/recompiler/src/analysis.cpp) b8fdc515d6739b5f10ed98fd156d286bb627bbe6 | 900–921 | Selects symbol-driven mode when sum of sized regions covers at least half of code bytes; otherwise discovers gaps from code. Threshold is a heuristic, not ownership proof. |
| Same | 427–450, 697–745 | Uses mapped nonzero decodable words outside immediately preceding delay slots, nearby terminators, frame allocation, call and pointer evidence to select starts. Explicit entries and symbol names can harden boundaries. |
| Same | 561–629, 631–694 | Sweep tracks forward targets; merges pieces when direct transfers land inside another piece without intervening hard start/frame boundary. A tail transfer to the next region and an internal jump can look identical; don't infer universal ownership. |
| Same | 470–559 | Linear backward definition windows recover absolute table load and fixed-stride code-slot forms. Table bound scans nearby SLTIU/ANDI without establishing a dominating guard connected to the index. Slot enumeration uses containing extent, not proved index range. |
| Same | 406–425 | Register-copy return heuristic checks nearest linear definitions of source/RA; not all CFG paths. |
| [analysis.h](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/recompiler/src/analysis.h) fee6b2fce9bac610d54fbf5c2dd7a36e5e310548 | 15–57, 66–75 | Separates table order, unresolved JR, return JR and alternate entries; nonoverlapping region representation is project policy. |
| [program.cpp](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/recompiler/src/program.cpp) fd5ce58fe53b6bfacc63fbbf68363b5a62ef602c | 83–144 | Excludes VU sections, falls back to file-backed executable segments; removes sized STT_OBJECT regions from code while retaining data references. |
| [discovery scorer](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/tools/discovery/bozo_discovery_score.py) 307006bb5d2dec0cecc14a3e8eb4a0726df10c60 | 12–35, 51–87 | Compares hidden-symbol starts and end with 0–63 bytes padding tolerance. Duplicate starts collapsed; empty denominator maps to 1.0. Report exact coverage/aliases and undefined denominator separately in our comparison. |
| [symbol-map specification](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/docs/specs/symbol-map.md) fc721bb5d527d4ac11dd7d31c6d6f5c9030d28ec | 10–25, 39–86 | Names without size; alias and conflicting-name policies, exact/relaxed matching, call/string/layout/RPC tiers and rival rejection. Reported same-SDK measurements not independent or cross-version validation. |
| [elf.cpp](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/recompiler/src/elf.cpp) 412463fea4de3664929196b4b04203c95179ce71 | 40–88 | Symbol map parser checks aligned executable mapped range and duplicate names before committing batch. Our stronger unique PT_LOAD mapping checks remain mandatory. |

The [peer discovery spec](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/docs/specs/discovery.md), blob 4733d3d7263ff96cd77aba46360f4c9ffb2cfe48, reports high hidden-symbol recall on one private retail executable. Those published scores are project-reported, not independently reproduced; STT_FUNC metadata may omit legitimate entries. Do not import private map or signature data. The [peer replay spec](https://github.com/TheBozos/BozoEngine/blob/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d/docs/specs/replay.md), blob 77bd6620acb8a45d5d9589276efe528acbdc231b, describes function-scoped replay of recorded external calls, input memory and context. J6 will inspect the exact capture reader and compare completeness requirements to our existing evidence contracts.

## J2 next executable slice

Use a separately built peer analysis adapter on original synthetic word images; no peer implementation copied into reference. Compare exact supplied symbols, code-only discovery and alternate-entry/slot/return candidates. Keep input truth, reported functions, entries, unresolved edges, candidate table coordinates and output identity separately. Negative controls: unrelated SLTIU/ANDI, clobbered or path-dependent values, slots beyond proven bounds, ambiguous data pointers, no sized symbols and incomplete ground truth. A matched candidate is not proof of complete reachability. Add only conservative, independently implemented reference capabilities where justified by the evidence; preserve existing CLI modes and version-1 formats.

Initial J2.2 optional workflow added: eight independent synthetic word images, exact ELF projection and peer Program adapter, structural invariants, full sized-symbol extent and alternate-entry controls, direct native JAL evidence; record other differences observationally. Code-slot enumeration, unrelated bounds and path-dependent RA are deliberate negative evidence controls, not claims of peer runtime failures. Fresh execution verified below. Peer source checked out and compiled separately; original adapter warnings-as-errors, existing native build unchanged. No shared model or CLI modifications.

## J2.2 — Actual bounded discovery comparison

[Run 48021480826](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48021480826) passed at [920bc3c](https://github.com/twist84/EmotionEngine-Reference/commit/920bc3cd94a69d5ff3659b8974afcc7b691a745f). Downloaded artifact 16150935244 (18383 bytes); SHA-256 verified against GitHub: `0fbe29e78c3c7afe487fafec830e9666dafd316c29d2274b5bbbdc94b90d4040`. ZIP CRCs, all eight ELF and peer-input digests, little-endian code words at file offset 4096, all 24 raw JSON outputs against report.json, and all 24 empty stderr files independently checked. Reported executable SHA-256 (not independently rehashed because executable bytes are not in archive): peer `c544ad0602b495523bbd8bbe425caf1e93d2bfb27d62caa9758198117169b036`, native `2f769f4429a89313b709795fe395ad48daf756cfac6a9c96762e4a36d61c5998`.

| Original synthetic case | Actual peer observation |
| --- | --- |
| Sized symbols | Two intended starts, exact supplied 12-byte extents |
| Hidden symbols | Two intended starts, code-only discovery |
| Direct call | Two intended starts, native direct-call evidence retained |
| Alternate entry | Two sized functions; internal entry 0x00100014 |
| Pointer and delay | Two intended starts; internal entry 0x00100014; starts and entries remain distinct |
| Fixed slots | JR at 0x00100010; three targets 0x00100020/28/30 |
| Unrelated bound | JR at 0x00100018; one target 0x00100020, table base 0x00101000; no proven bound inferred |
| Path-dependent RA | JR at 0x0010000C marked return; no proof across all CFG paths |

Thirteen intended region starts recovered, no additional region starts on this small corpus. Not a general recall/precision benchmark: alternate entries are separate and native hints are not peer regions. The fixed-slot and unrelated-bound controls expose candidate-policy distinctions, not independently established runtime defects. Retain input/expected/observed separation. No production or shared reference changes.

## J2.3 — Additional signature and overlay source screen

- [ps2-port-engine signatures.py](https://github.com/danielgomesvieira2000/ps2-port-engine/blob/65c46e975a0c7f2c2eef67d283c97fe856a8040e/ps2decomp/signatures.py), blob `26f7645e031b822978d89691a9a305ac5b4c7298`, lines 34–95, 108–114: masks direct targets, LUI and selected immediate fields using linear register tracking; digest includes instruction count and a 16-hex-character SHA-1 prefix. Multi-name candidates remain ambiguous; linear provenance and masked constants can introduce semantic collisions even without a digest collision. Do not adopt as proven identity or import signature database.
- [ps2-port-engine overlay.py](https://github.com/danielgomesvieira2000/ps2-port-engine/blob/65c46e975a0c7f2c2eef67d283c97fe856a8040e/ps2decomp/overlay.py), blob `5dd0470106b15ffdf9a91693beaa89de885019c5`, lines 1–30, 42–86: overlay descriptions distinguish images at reused addresses; ordered composition replaces bytes in a synthetic mapped image and flattens gaps. This is a tool-specific projection, not unique original executable mapping or proven residency. Keep image identity, load extent/order and code ranges explicit.
- [ps2-web-recomp analysis.cpp](https://github.com/snuri00/ps2-web-recomp/blob/d8a0a452274447b8e1da984bba1a82f7716e3e8f/recomp/analysis.cpp), blob `3ae7bbeeece310f708970aa45d6a95c13a30f1d6`, lines 211–272: strong entry/symbol/extra-entry seeds; at most eight refinement rounds merge address constants, computed branches, frame starts, weak seeds and aligned words from segment bytes. Candidates are filtered by extent and validity; accepted and rejected sets persist. [analysis.hpp](https://github.com/snuri00/ps2-web-recomp/blob/d8a0a452274447b8e1da984bba1a82f7716e3e8f/recomp/analysis.hpp) blob `14f9ea11dd633935d3bca1d9c7d595853631f3a8` lines 12–30 separates functions, entries, rejected and dynamic sites. Runtime feedback and overlay loading integration still need review.

Next executable controls: true relinked immediate pairs versus distinct semantic constants; clobber/branch-join negatives; same signature with multiple names; same VA in distinct overlay images; bounded refinement and late seed rejection. Keep candidate recall separate from confirmed function identity and preserve existing stronger unique mapping/provenance rules. Source-only at this stage.

### J2.3 executable signature controls and J2.4 scoring

The exact ps2-port-engine signature blob was recovered on retry. Optional `peer-port-signatures.yml` runs only the pinned source file with original synthetic inputs; no external signature database or game code loaded. Seven paired inputs separate relocation-like changes, semantic LUI/GP constants, clobbered definitions, a skipped LUI, branch displacement and length. A separate in-memory name-library sequence tests duplicate source, rival names and withdrawal. Fresh artifact inspected below.

`discovery_score.hpp` independently scores externally supplied (image key, aligned start) pairs. Duplicates are counted separately, empty denominators are undefined, and wrong-image matches at the same VA are extra/missing rather than correct. It does not infer truth, extent, function ownership or complete alternate entries. Original native tests cover these boundaries and aggregate input limits; integrated Linux and sanitizer gates passed at e6063e1. No shared CLI or legacy output changed.

Initial signature workflow [48024078571](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48024078571) failed in sparse checkout (no fixture ran, no artifact). Exact revision and public repository metadata were rechecked through GitHub; the replacement workflow fetches only the immutable raw file and verifies the pinned Git blob before and after execution. No external database or source import into this repository.

Additional web-recomp source screen: [`recomp/main.cpp`](https://github.com/snuri00/ps2-web-recomp/blob/d8a0a452274447b8e1da984bba1a82f7716e3e8f/recomp/main.cpp), blob `6429a27e23c193cc24b25ead31503834026eff7f`, lines 23–40, 106–137, 301–333: entry input supports named modules, overlay inventory deduplicates exact bytes at the same base, and window-level seeds are pooled before individual analysis. Pooling seeds is candidate generation, not shared identity. [`runtime/src/dispatch.cpp`](https://github.com/snuri00/ps2-web-recomp/blob/d8a0a452274447b8e1da984bba1a82f7716e3e8f/runtime/src/dispatch.cpp), blob `9992ead1d1efaba4f325ee4969cce8b588cb95bd`, lines 127–142, 420–470: missing template entries can be reported by PC and dispatch checks for translated entries. Runtime feedback requires exact image/context association before promoting evidence; PC-only reports are insufficient for same-address overlays. Source-inspected only.

### J2.3 signature comparison — bounded acceptance

[48024450490](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48024450490) at aa80ff2 passed after exact-file retrieval repair. Downloaded artifact 16150438881 (1535 bytes), SHA-256 `2fe9c1c6c562b44d206ba272425f845e3a4e3f51bdfab10a880a44c2627223be` verified against GitHub; ZIP CRC and all 14 input SHA-256 values checked, recomputed all 14 signature digests from the raw reported masked words. Peer source SHA-256 reported `178e7b8ea3631ac46c0cf517686225191c72afd8abfbd7f6540ce722f3417a16`; CI checked pinned Git blob before and after execution. No external signature database read.

| Original paired input | Actual equal signature and normalized words? |
| --- | --- |
| Relink-like direct target and HI/LO fields | Yes |
| Different LUI/ORI semantic constants | Yes |
| Clobbered LUI definition | No |
| Unconditionally skipped LUI with later ORI | Yes |
| Different GP-relative arithmetic immediates | Yes |
| Different branch displacement | No |
| Different word count | No |

All seven match independently specified expectations; four name-library observations also match: same-name sources deduplicated, rival name yields no unique result, rival withdrawal restores unique name, full withdrawal removes it. Three distinct semantic/provenance counterexamples produce equal normalized words (not digest collisions). This supports retaining relocation-backed shape and separate identity evidence; it is not proof of semantic equivalence, actual retail naming accuracy, or a peer execution defect. J2.4 native image-keyed start scoring tested in both integrated and sanitizer 136-test gates. Fixed-stride transfer and executable overlay/feedback work remain open.

## J2.5 — Fixed-stride direct code-address projection

The existing indexed-switch and loaded-transfer APIs model memory-loaded targets, not the direct computed-address form in the BozoEngine control. Added a separate narrow lexical query: contiguous LUI, ADDIU/ORI, SLL, ADDU, JR, NOP; registers must preserve the index and base, and canonical fields are checked. Reject clobbered index, unrelated source, non-NOP delay and ambiguous source mapping. With no externally supplied count the query reports the shape and no targets; nearby comparisons and mapped extent are deliberately not used as bounds. Optional explicit count projects each first word through the all-PT_LOAD unique executable mapping check, retaining overflow, ambiguous and missing mappings independently. Never infer reachability, dominance, complete range, exclusive ownership or function starts. Original tests include bounds, overflow and ambiguity; Linux and sanitizer 138/138 passed at c095368.

## J2.6 — Isolated web-recomp image and feedback controls

Pinned analysis/ELF/R5900 sources are compiled separately with an original adapter. Synthetic raw images share a virtual base but differ in executable bytes; a strong initial seed, additional strong/weak seeds, invalid opcode, and split non-executable header/data distinguish entry declarations from reached code. Each invocation retains input words, supplied seeds, function/entry/rejected sets and exact code PCs. The adapter checks that weak candidates are filtered per image, including at reused VAs; an explicit strong seed can declare a function/entry even without decodable code, which is not confirmation. This is direct execution of the peer analyzer only, not actual guest runtime dispatch, feedback logging or overlay residency verification. Fresh comparison verified below.

### J2.6 bounded acceptance

[48026451036](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48026451036) at a917513 passed. Artifact 16152736177, 643 bytes, SHA-256 `8897935f05fb41346fcd0b8f91cf05bae9981bd62ffc5891c3562dd27d429aac`; published digest and ZIP CRC checked, all five input/output JSONL records inspected for distinct word arrays, alignment, seed and decoded-PC relationships. Reported binary SHA-256 `2ff860e63aa941d4f19882e2f6c56451bff37f5ef4da2a7eb452b791259dc855` (binary not in archive). The raw image base is 0x00100000.

| Control | Actual bounded observation |
| --- | --- |
| Initial | 1 entry, 2 code PCs |
| Weak feedback | 2 entries, 5 code PCs; invalid 0x0010001C rejected |
| Same VA, changed bytes | 1 entry, 2 code PCs; 0x00100010 and 0x0010001C rejected |
| Strong invalid seed | 2 declared functions/entries, 2 code PCs; invalid seed is not code |
| Split nonexecutable regions | 1 function/entry, 3 code PCs; header/data seeds excluded |

Image-aware validation and separate declared-versus-decoded status remain mandatory. This is an actual isolated analyzer execution, not a guest-runtime feedback capture or proof of overlay residency; preserve those residuals. No private game code or production changes.

## J2.7 — Exact captured execution window and generation binding

Original C++23 helper checks a caller-supplied image/generation binding, exact captured byte window and observed PC. Reuses all-PT_LOAD overlap checks and requires complete executable file backing for the window. Rejects stale generations, ambiguous bindings, unknown keys, different bytes even where the observed instruction is identical, BSS-only and overlapping mappings, malformed coordinates and bounded input overflow. A positive result is a matched window, not proof of residency or function ownership; no runtime event logging is introduced. Directed synthetic same-address/different-byte controls passed.

[28b856f](https://github.com/twist84/EmotionEngine-Reference/commit/28b856f77251b4a6935f7f55d64701cc99bb8d13) passed [Linux 48040567515](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040567515) and [ASan/UBSan 48040567435](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040567435), 141/141 CTest and consumers; Linux 816/816 historical rows and 107/108 cache hits. Test observes identical transfer word but differing surrounding code at the same VA, matching second generation only when full captured window agrees, unknown keys, stale generations, overlapping BSS, BSS-only backing, malformed coordinates and duplicate binding. No CLI or shared legacy inspection changes; actual overlay loading and runtime capture remain out of scope.
