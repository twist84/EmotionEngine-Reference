# C++23 correctness and maintainability review — scoped acceptance

2026-12-08. Owner-authorised post-Phase L engineering review. [Detailed audit and chronological observations](../analysis/code-audit.md). Original audit baseline [d6aa3b1](https://github.com/twist84/EmotionEngine-Reference/commit/d6aa3b19e862654b92820049d404ba818e265b27); last native correction [1bbaa06](https://github.com/twist84/EmotionEngine-Reference/commit/1bbaa060c7e8014c9afb9f53e3447c58b8d60d91). All nine findings addressed within directed scopes. **CA1–CA5 accepted within the authorised engineering scope.** All required active validation gates passed; no new architectural research claim.

## Dispositions

| ID | Delivered correction / control | Verified status |
| --- | --- | --- |
| CA-001 | Explicit prior-symbol storage; avoid GCC 14.2 O1 warning without suppressing diagnostics | Accepted scoped, prior local strict O1 seven CLI builds and integrated validation |
| CA-002 | Shared CLI stdout completion and failure reporting; 10 success/failure pairs | Accepted scoped |
| CA-003 | Shared raw aggregate ELF name accounting across text and JSONL; exact/over-limit controls | Accepted scoped |
| CA-004 | Aggregate IRX entry accounting before serialization; exact/over-limit controls | Accepted scoped |
| CA-005 | Bounded cached borrowed-name lookup across discovery, GP, ranges, ELF, named debug and DVP; explicit work exhaustion | Accepted scoped; directed, integrated, fuzz and final ordinary output parity gates passed |
| CA-006 | Bounded sampled ELF/debug parser and structured-analysis fuzz coverage | Scoped complete |
| CA-007 | Validate pending VF/VI indices, masks and batches before publication; invalid inputs leave state/memory unchanged | Accepted scoped |
| CA-008 | Reject invalid VU unit/address-policy selectors at checked boundaries | Accepted scoped |
| CA-009 | Snapshot MPG input; extend the same contract to STROW/STCOL | Accepted scoped |

Raw register/name access retains its documented trusted-input/lifetime requirements. Existing valid zero-register semantics are unchanged; zero-register pending batches cannot arise from valid issue and are refused. Void advancement APIs refuse without publication. ELF text and JSONL share the existing 16 MiB raw name cap; IRX shares 1000000 entries. Name lookup uses a fixed sixteen-interval cache with 256 MiB logical byte-work budget per operation, including terminators and charged DVP comparisons; exhaustion is distinct from malformed names. DVP text now shares the existing JSONL name cap. Successful ordinary output formats and version-1 contracts are retained; resource refusals may leave partial output, as documented. No mandatory third-party dependency.

## Integrated validation

| Revision | Linux | ASan/UBSan | CTest each |
| --- | --- | --- | --- |
| [6103bcf](https://github.com/twist84/EmotionEngine-Reference/commit/6103bcf1da3e8ef7e56c220f6f796139bdf01944) | [48075561007](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48075561007) passed | [48075561177](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48075561177) passed | 152/152 |
| [0ca1897](https://github.com/twist84/EmotionEngine-Reference/commit/0ca189799d26f1e5ceea719b7c9fc52fc9b5ee1c) | [48075926249](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48075926249) passed | [48075925439](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48075925439) passed | 152/152 |
| [83c28ef](https://github.com/twist84/EmotionEngine-Reference/commit/83c28efb3dcc965feff2f29b43fcc3a99c2ff926) | [48077074331](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48077074331) passed | [48077074458](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48077074458) passed | 153/153 |
| [fc45a7b](https://github.com/twist84/EmotionEngine-Reference/commit/fc45a7b5cfee888ddfcfee950ce82266a0ebb5d4) | [48077655473](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48077655473) passed | [48077655323](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48077655323) passed | 154/154 |
| [f46daa0](https://github.com/twist84/EmotionEngine-Reference/commit/f46daa098333cc37e7124faa4ea393051da5c7d7) | [48078686327](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48078686327) passed | [48078686191](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48078686191) passed | 155/155 |
| [51415dd](https://github.com/twist84/EmotionEngine-Reference/commit/51415dda2493b052907f3bd08894d244a5cc8ba4) | [48079202681](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48079202681) passed | [48079202579](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48079202579) passed | 155/155 |
| [1bbaa06](https://github.com/twist84/EmotionEngine-Reference/commit/1bbaa060c7e8014c9afb9f53e3447c58b8d60d91) | [48079777883](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48079777883) passed | [48079777672](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48079777672) passed | 155/155 |

Job logs were inspected, not merely workflow status. Both package consumer modes passed on these revisions. Integrated historical scalar/MMI comparison 816/816 at each gate; existing recorded widths and numerical discrepancies retained. No new console execution.

The expanded bounded parser/analysis workflow [48079202553](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48079202553) at [51415dd](https://github.com/twist84/EmotionEngine-Reference/commit/51415dda2493b052907f3bd08894d244a5cc8ba4) completed 50000 parser and 100000 structured-analysis fuzz runs without reported failures. Earlier CA2 independent archive checks and seed identities remain in the audit. This new run is log-verified, not a new independent downloaded-archive verification.

## CA4 maintainability and provenance

Existing CMake C++23 interface and strict warning options, installed/embedded consumers, compiler caches, platform-specific steps and version-1 interchange preserved. CLI output completion and shared resource/name accounting centralize the reproduced issues; no broad serializer rewrite or unrelated source change. [cdc3043](https://github.com/twist84/EmotionEngine-Reference/commit/cdc3043ced726320bef8d41ec4829a373c5f7e35) uses the same stable compiler flag list for SRXGEN execution and reporting, including -O2; pinned optional peer workflow [48080107188](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48080107188) passed. No new peer semantics or source pin. Earlier evidence files are not retrospectively rewritten.

## Final compiler and CLI compatibility acceptance

[a653019](https://github.com/twist84/EmotionEngine-Reference/commit/a65301919c65788a340a3daceec8e29b4d953cd5) adds the opt-in [review-acceptance] gate to the existing Linux workflow [48080323424](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48080323424). It checks all standalone public C++ headers, all seven CLI units with strict -O1, ee-elf with -O0/-O3, ten exact ordinary CLI comparisons against [6103bcf](https://github.com/twist84/EmotionEngine-Reference/commit/6103bcf1da3e8ef7e56c220f6f796139bdf01944), and archives compiler/revision/header/parity metadata. The gate completed successfully at the exact revision above. Job 147526269551 logs confirm:

| Check | Result |
| --- | --- |
| Integrated CTest | 155/155 |
| Historical scalar/MMI | 816/816 |
| Installed and embedded consumers | Both passed |
| Independent public headers | 152/152 |
| Strict -O1 CLI translation units | 7/7 |
| ee-elf strict -O0 and -O3 | 2/2 |
| Ordinary synthetic CLI byte parity | 10/10 |

Evidence artifact [16175968133](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48080323424/artifacts/16175968133), reported archive SHA-256 `ee08c26350791a5133b5f76342eed0645844d086f17a2dd2077b6a812f6653c8`; upload log and GitHub artifact metadata agree. Archive contents and digest have not been independently downloaded and verified in this acceptance pass. Counts are confirmed directly from the completed job logs. Earlier local results remain separate baseline observations. The subsequent documentation checkpoint c3587a43220d8c4b0d23967a2e5241eaf5a120b8 changes only six Markdown files relative to the tested revision.

## Limitations

Local Git transport/DNS and exact current source materialisation were unavailable in the current session; new corrections validated remotely via the listed CI runs. Private retail ELF was unavailable during original acceptance; subsequent owner-requested four-build regression at the current ee-elf source passed all 28 baseline/current byte comparisons. See [private regression aggregate and provenance](../analysis/sdbz-discovery-regression.md#post-ca1ca5-private-four-build-regression--2026-12-08). No retail bytes or private addresses published. Synthetic regression, parser/analysis fuzz and ordinary CLI parity are separate evidence. Windows CI was intentionally deferred during this acceptance; platform steps and cache were retained. The owner subsequently reinstated the matrix on 2026-12-08. Fresh Windows validation is pending and is not implied by the Linux acceptance. Package 0.1.0; interface, interchange and source schema 1. Prior architectural phases and all unresolved evidence distinctions remain accepted within existing scopes. No physical hardware requirement, production-repository change, licence decision or upstream submission. No claim of complete correctness beyond tested controls.
