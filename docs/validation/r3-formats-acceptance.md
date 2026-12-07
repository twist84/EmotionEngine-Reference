# R3 residual formats — scoped implementation acceptance (2026-12-07)

Implementation baseline [b225700](https://github.com/twist84/EmotionEngine-Reference/commit/b225700f1da3673ea17cf3ed60ea50802698315c), fixture correction [17c740a](https://github.com/twist84/EmotionEngine-Reference/commit/17c740a3de91bece30dc5a4f9995aad2da5ac820). All six planned implementation batches complete; cross-platform acceptance Linux and Windows passed.

| Batch | Delivered scope | CI evidence |
| --- | --- | --- |
| R3.1 | Adjacent same-symbol ordinary REL HI16/LO16 association and modular field projection | 47785907933 both passed |
| R3.2 | Consecutive same-symbol high runs and conservative orphan-low context; strict output unchanged | 47788675793, 47789090760 both passed |
| R3.3 | Caller-placed _gp_disp, explicit GP-relative field models; preserve ABI sign discrepancy | 47790351675 both passed |
| R3.4 | Ordinary single-field projections, explicit PC16 models and local GOT16/LO16 caller slot projection | 47792324557 both passed |
| R3.5 | ERX explicit active provider and version policy, lossless bounded request/JSON interchange | 47792885062 native both passed; 47794363331 corrected interchange: library (ubuntu-latest): success; library (windows-latest): success |
| R3.6 | Integrated local suite, installed/embedded package and exact private discovery regressions | 47794363331: library (ubuntu-latest): success; library (windows-latest): success |

## Reproduction

Tracked source archive from CI 47793869506, embedded ZIP comment exactly b225700f1da3673ea17cf3ed60ea50802698315c. GCC 14.2/Ninja Release, full C++23 build, -Wall -Wextra -Wpedantic -Werror. Initial local build exposed existing DVP constant-pointer -Waddress and initial CTest exposed malformed ERX fixture that shortened a number to another valid number. Both test files corrected locally and committed in 17c740a; exact Git blobs verified (tests/dvp.cpp fd18d24a1c8d34f71d0cb548f2b390b2c7dc516c, tests/test_erx_provider_policy.py ef7d91459a31535d186546e91ffdb0b5b8b5d9e2). Native implementation unchanged. Native ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. Original CI 47793869506 failed both platforms in Test; corrected CI above supersedes it.

- Full local CTest: 65/65 passed.
- Installed, relocated package consumer and embedded consumer: 1/1 each.
- Additional actual CLI/integration suites: GP, EE flow, discovery interchange, DOT, DVP VU, combined discovery bundle, private regression synthetic suite, scoped discovery evidence: all eight passed.
- Arithmetic loops added during R3: 1,638,400 HI/LO, 65,536 independent low, 786,432 GPREL16, 262,144 GP displacement, 786,432 half16/PC16 models, 196,608 GOT page comparisons (3,735,552 total comparisons, not unique input cases); all passed.
- Original USA ELF and archive SHA pins verified by the seven-mode runner. Report exactly equal to accepted e714341 Stage 6 report except reference_revision, tool_sha256 and wall_ms_including_process_io, including all twelve private residual sets.
- Four pinned SDBZ ELF identities verified. Four new static discovery report modes per variant (16 reports) exactly equal to e714341 stored results; four archive-independent consumer review exports equal except tool_sha256 and reference_revision. No changed seed, disposition, ownership or PC-coverage claim. No private report or executable uploaded.

## Evidence boundary

All supported ordinary projections are read-only modular field calculations, not a general linker. Actual symbol resolution, arbitrary interleaved association, GOT allocation/placement, composed relocations and whole-image application remain open. Printed GPREL16 sign and PC16 scaling distinctions remain explicit. ERX policy is caller-controlled, not an assertion of authentic Sony version negotiation, module lifecycle, or executable binding. Genuine ERX/overlay corpus and hardware evidence are still required for those questions. Phase F and discovery acceptances unchanged. No production repository changes or proprietary uploads.

Resume at the next residual architectural milestone after checking final CI; use the roadmap and primary evidence audits to choose the next bounded probe.

Corrected R3 CI 47794363331 at 17c740a3de91bece30dc5a4f9995aad2da5ac820 completed successfully on Linux and Windows. No repair required; R3.1–R3.6 cross-platform scoped acceptance complete.
