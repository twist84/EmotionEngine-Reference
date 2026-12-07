# Phase H — Integrated acceptance

Accepted for the delivered reference scope on 2026-12-07. H8 is complete; the outstanding H1/H2 research and other residual evidence are not deemed complete. No claim of exhaustive architecture, legality, execution, hardware timing or retail game coverage.

## Revisions and validation

- Implementation/consumer revision [224a1774](https://github.com/twist84/EmotionEngine-Reference/commit/224a1774c558aca4941ec98d2402f8bd2fc5d8ed).
- Pre-acceptance documentation checkpoint [3cee497](https://github.com/twist84/EmotionEngine-Reference/commit/3cee497e3d207bbdc896f5c918ebedbeb15907df); comparison with 224a1774 shows exactly one documentation-only commit (seven Markdown files), with no build, test, data or source change.
- [Linux library CI 47888331044](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47888331044), job [146871417902](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47888331044/job/146871417902): checked raw job log and completed successful steps, 118/118 CTest, historical numerical, generated metadata, interchange, discovery, synthetic discrepancy, optional bridge and both external consumer checks passed.
- [Exact tracked-source artifact 16089229043](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47888331044/artifacts/16089229043): 1,106,308-byte outer ZIP SHA-256 `b50cb25ea272b8d68effe112dea0fef64c3ffd339c893084185e7b5c9cd28b54` matches GitHub metadata. Inner Git archive comment exactly `224a1774c558aca4941ec98d2402f8bd2fc5d8ed`. Direct local Git network access failed DNS resolution; used the connector and verified archive.

| Final local check (GCC 14.2.0, Ninja 1.12.1) | Result |
| --- | --- |
| Clean Release configuration and complete build | 168/168 Ninja steps, success; CMake-selected -std=gnu++23 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Werror |
| Integrated CTest, four parallel jobs | 118/118 passed (13.69 s) |
| Install and relocate full package, including all seven tools | Success; 129 public header files |
| Installed/relocated consumer | 1/1 passed; find_package version check and compile-time contracts |
| Embedded add_subdirectory consumer | 1/1 passed; standalone targets disabled by default |
| Independent translation units for all 14 new public headers | 14/14 passed against relocated headers, -std=c++23 -O3 -Wall -Wextra -Wpedantic -Werror -fsyntax-only |
| Windows | Deferred by owner direction, not passed for the new revision |

Reproduction: configure the extracted source with `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++-14`, build with `cmake --build build -j4`, run `ctest --test-dir build --output-on-failure -j4`, install to a staging prefix, rename that prefix and configure `tests/consumer` in separate build directories with `EE_CONSUMER_MODE=installed` and `CMAKE_PREFIX_PATH` pointing at the relocated prefix, or `EE_CONSUMER_MODE=embedded` and `EE_REFERENCE_SOURCE` pointing at the extracted source. Both consumer builds use GCC 14.2/Ninja Release and their own CTest.

## Compatibility and private regression

Package version 0.1.0, C++ interface version 1, JSON interchange version 1 and source schema version 1 remain unchanged. Both package consumers compile assertions for these contracts. Relative to accepted Phase G consumer revision 75c73f2, fourteen public headers are added; the sole modified existing public header, analysis.hpp, adds the address-constant type alias and snapshot accessors without replacing existing operations or changing the underlying storage type. Two separate optional tools (ee-fingerprint, ee-data-flow) are added, and ee-mwo3 adds an explicit overlays mode. The existing native CTest and CLI interchange tests passed, including all four new CLI interchange tests. Independent installed header checks cover fingerprints/matching/ranges/overlays and their writers, data-flow and linked ELF writers, TLB fields, runtime observations and multi-oracle grouping. The committed consumer also exercises the multi-oracle conflict, bounded transfer and relation audit APIs. This is tested source/interface compatibility, not an arbitrary third-party binary ABI guarantee.

The rebuilt Release ee-elf is 904,880 bytes; SHA-256:

`cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`

Exact equality to the accepted private baseline establishes binary parity with the same toolchain. Although shared analysis.hpp acquired additive accessors, the legacy executable remains byte-identical. No new private retail run was warranted. The prior [private SDBZ regression](../analysis/sdbz-discovery-regression.md) and [Phase G acceptance](phase-g-acceptance.md) remain controlling for legacy inspection. This does not establish retail coverage for the new optional tools or new APIs.

## Delivered scope and residuals

The Markdown source inventory and version-1 JSON catalogue reconcile all 21 unique repository/revision pairs. [H7.4 evidence inventory](../analysis/phase-h-evidence-coverage.md) distinguishes two executed tool/decoder projects, eleven source-inspected projects, one manual file-identity screen and seven candidate identities. No new physical execution, licence determination or third-party implementation import.

| Stage | Accepted evidence/deliverable | Residual research (not completed) |
| --- | --- | --- |
| H1 | Pinned primary file identities and earlier transcription preserved | Render GS manual/supplement; revision, pages and diagrams |
| H2 | [Source and actual pinned LLVM fixtures](../analysis/phase-h-llvm.md): 14 objects, five negative controls, 75 recognized words; GCC source screen | Distinguishing useful-delay short-loop case; actual GCC/GAS; SN Systems and broader recipes |
| H3 | [Rabbitizer actual differential](../analysis/phase-h-decoders.md): 11,981 selector/context words and 37,019 targeted operand words | Further independent decoder, contextual legality, effects and execution; retain descriptor disagreements |
| H4 | [Bounded static analysis](../analysis/phase-h-static-analysis.md): fingerprints, symbol/range/overlay/match, linked low-word data-flow; actual LLVM object inspection; new CLI reports | Further source candidates; runtime receiver/ownership/indirect target observations, dynamic placement and full reachability |
| H5 | [Kernel/MMU](../analysis/phase-h-kernel-mmu.md): five source projects, ordinary TLB fields/probe and sequence projections | Mixed scratchpad probe, physical exception and TLB timing, actual QEMU/kernel execution |
| H6 | [Device/runtime](../analysis/phase-h-device-runtime.md): four source projects, bounded stream/progress/order fixtures | Physical device ordering, visibility and timing; H6-D1 queue reachability |
| H7 | [Validation](../analysis/phase-h-validation.md): three deterministic parser mutation corpora and scoped ASan/UBSan, bounded multi-oracle grouping, evidence disposition | Matched actual multi-emulator and hardware captures, broader mutation grammar and whole-library sanitizer coverage |
| H8 | Integrated CI, exact-source Release and consumer validation, version compatibility, private binary parity, documentation | Windows explicitly deferred; no new major phase authorised |

## Discrepancy disposition and stopping point

The [evidence policy](../evidence.md) and [discrepancy ledger](../discrepancies.md) remain controlling. H6-D1 and H7-D1 are source-inspected comparator precondition witnesses, not observed runtime failures; actual coexistence/read completeness and outcomes have not been demonstrated. Preserve EE-019's withdrawn BC2FL/BC2TL claim, physical unknowns, contextual legality distinctions and all earlier acceptance boundaries. The mutation sanitizer evidence is limited to the three directed tests, not a whole-library sanitizer pass. No new physical observations or mandatory runtime dependencies. Earlier CI states in the chronological ledger are historical and superseded by subsequent results, not pending H8 gates.

H8 is accepted within the delivered scope; H1/H2 and all other listed research questions remain explicitly open. Stop after acceptance documentation; further major phases require owner authorisation. No related production repository change, licence selection or upstream submission.
