# Phase I — Integrated scoped acceptance (I9)

Accepted 2026-12-08. Final tested revision [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126), final [Linux and Windows CI 48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271), jobs 147311676504 and 147311676784. Documentation checkpoint before this report [8cb0189](https://github.com/twist84/EmotionEngine-Reference/commit/8cb0189a028320932d575696ed0b969e4949b287). Original A–F, discovery 0–7, R1–R5, G and H8 retain their separate accepted scopes.

## Delivered scope

| Stage | Accepted evidence |
| --- | --- |
| I1 | [Primary specification review](phase-i1-acceptance.md): recovered rendered main GS manual and supplement; documented field and transfer corroboration; retained FINISH conflict and mirror identity limits. |
| I2 | [Compiler differential](phase-i2-acceptance.md): 124 invocations, 118 actual objects, six expected rejection controls; pinned modern GCC/GAS, contributor LLVM, upstream Clang/MC, historical GCC. No commercial compiler execution or physical erratum proof. |
| I3 | [Residual source audit](../analysis/phase-i-residual-research.md): seven further projects and 20 exact blobs; all 21 screened pins classified (2 executed tool, 18 source-inspected, 1 manual identity). |
| I4 | [Advanced static analysis](phase-i4-acceptance.md): bounded coverage, dependency closure and indirect receiver provenance; optional CLI and interchange. |
| I5 | [Independent execution](phase-i5-acceptance.md): 249,472 mathematical/native candidate cases, no mismatch against defined contracts. |
| I6 | [Multi-emulator execution](phase-i6-acceptance.md): five pinned peers actually executed; original discrepancies and unsupported observations retained. |
| I7 | [Robustness](phase-i7-acceptance.md): whole registered suite under Clang ASan/UBSan, deterministic mutations, original 350,000 bounded fuzz campaign executions, no observed findings. |
| I8 | [Historical evidence](phase-i8-acceptance.md): 816/816 additional historical integer comparisons, width and coordinate scopes preserved; no new physical run. |
| I9 | Both platform gates, package consumer and compatibility review, refreshed sanitizer/fuzz evidence, residual ledger and documentation handover complete. |

## Integrated validation and exact evidence

Final Linux and Windows jobs each passed 134/134 registered CTest tests, all subsequent generated/interchange/historical/discovery checks and installed/relocated and embedded package consumers. Both historical integer reports independently downloaded and ZIP digests checked. Exact reference and historical source identities match; all four partitions have identical coordinates, protocol/grouping hashes, state counts and zero differences (70, 714, 10 and 22 cases). Physical stream explicitly missing, not zero or an additional match.

| Artifact | Run / revision | Verified ZIP SHA-256 |
| --- | --- | --- |
| 16149375024 (Linux historical) | 48017990271 / de31088 | 924afc700dcdd8bdae644d32d79e94beddf856da1cfa4ff152da7596e15aba85 |
| 16149256073 (Windows historical) | 48017990271 / de31088 | c789b90185c9d181ada8123bd269b24e434718a63b690d78d49733cd793c5625 |
| 16117157135 (sanitizers) | 47946292733 / 5ffde76 | c666418423f56a564ede6a7dff98f0371f25308881162b4f30656f8dff415dae |
| 16115989702 (fuzz) | 47945784033 / 84525f8 | 31ee33414fcc5ac2b2cd1ae441b37597715e5d2b7a5e1f01fa2c870e0a70d82f |

Historical report JSON SHA-256 Linux 5c035cd6f6aa638a48426bb0bb64e08dd53b4b630cb0be4e6da368805fe7b933, Windows 606ef9f4027012a9997dde0a0e8c927e3a28a488b93d1eb8987c018b5ca69b30; platform binaries differ as expected, semantic grouping matches. The sanitizer archive identifies exact revision 5ffde76, Clang 21.1.8, 96/96 recorded compile commands instrumented for ASan/UBSan with fatal findings and frame pointers, 134/134 CTest plus both consumers. No sanitizer diagnostics found in the captured logs. The verified fuzz archive identifies 84525f8, 50,000 parser and 100,000 analysis executions, no failure artifacts or observed diagnostics. The original I7 350,000 execution count plus this separate 150,000 regression campaign totals 500,000 bounded executions, not unique cases, coverage percentage or exhaustive safety proof. Fuzz log SHA-256 4f1e16d059177697f97d1928c69435bd4e43f4cc39df3258f3d2da6bb111ae8a (parser), be1f54fc6bed5d9e16975c5384374ac4e9458f80daeb1d6e73ce4964c6028600 (analysis).

Structural 47946292903 passed, including cache integrity negative controls. The [CI cache policy](ci-cache-policy.md) records current action versions, successful cache creation and actual warm Linux/historical GCC measurements. Remaining warm Windows and other exact toolchain restoration measurements are maintenance follow-ups, not architecture acceptance requirements. No cached fixture results or substituted platform passes.

## Compatibility and parity

| Contract | Verified value |
| --- | --- |
| Package | 0.1.0 (CMake project and version.hpp agree) |
| C++ interface | 1 |
| JSON interchange | 1 |
| Source schema | 1 |

Complete non-truncated recursive Git trees at I6.12 56f066f183e083290f35b66aef661177dac56397 and 8cb0189: all 141 include and seven src blobs identical by path/identity, no additions/deletions. Comparison with I8 d8d9e991cd7ab3b44b08cfcda0e5aee3319cc387 across 190 CMakeLists.txt, cmake, include, src and data paths shows only data/README.md changed. Latest test/CI changes do not affect shared inspection implementation. Last independently measured local legacy ee-elf SHA-256 remains cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 (I7 restored build, matched accepted private baseline). Source identity is not a new binary measurement. No new private replay or proprietary data needed for this scope.

## Residual ledger and disposition

[Current residual research ledger](../analysis/phase-i-residual-ledger.md) supersedes earlier pending-action wording without erasing historical audits. Retain [discrepancies](../discrepancies.md), exact peer witnesses and all evidence classifications. Owner direction 2026-12-07 explicitly makes new physical measurements optional rather than prerequisites. No architecture model change based solely on source agreement, numerical candidate agreement or compiler output.

Phase I (I1–I9) accepted within delivered scope. Not a claim of complete ISA/device coverage, complete runtime reachability, cycle accuracy, silicon correctness or universal memory safety. No new licence choice, proprietary redistribution, mandatory runtime dependency, production repository changes or external submissions. Both ordinary platform gates remain active. Further major research requires owner direction; maintenance and optional evidence refinements are separate from this accepted milestone.
