# Phase M1 — Zword source inventory

2026-12-08. Reference-only source inspection, not a hardware or executable differential result.

## Identity

- Upstream: [sai2fast/zword at 13399e63690f8a15fdede1657a841b2aa420dcf6](https://github.com/sai2fast/zword/tree/13399e63690f8a15fdede1657a841b2aa420dcf6).
- Owner-supplied `zword-main.zip`: 37,172,018 bytes; SHA-256 `33367d17b561089f7a275f509cded009bcb5bf4e50cf2939751789c23310c458`.
- ZIP comment exactly matches the pin; 3,373 directory/file entries, 3,004 files, all CRC checks passed. This is an archive identity observation, not a complete upstream tree equivalence claim.
- For the 18 scoped files below, independently computed Git blob SHA-1 (Git blob header plus exact archive bytes) matches GitHub's blob identity at the pinned revision in every case.

| Pinned path | Git blob SHA-1 | Review purpose |
| --- | --- | --- |
| [LICENSE](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/LICENSE) | `d645695673349e3947e8e5ae42332d0ac3164cd7` | Root Apache-2.0 text |
| [Cargo.toml](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/Cargo.toml) | `33ee06c2442f664ef01e5405fb3e64a719aed443` | Package and build requirements |
| [Cargo.lock](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/Cargo.lock) | `15a38a15c73774e93b29bb5a271f5035e9b88035` | Locked dependency graph |
| [licenses/cargo/README.md](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/licenses/cargo/README.md) | `42b22817f79efb1fd5b9a5b0fa01b01ca4c59555` | Dependency notice provenance |
| [src/mips.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/mips.rs) | `f5e9bf0cf403e99fc415fca14041a217b334ef30` | ELF header profile |
| [src/image.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/image.rs) | `3608ddf706bedccedaddfac6f7008473081fdd01` | Code ranges and frame mapping |
| [src/r5900.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/r5900.rs) | `6754c89c665a60b5862899fa84daa50ac194e8f7` | Scalar and coprocessor decoding |
| [src/r5900/vector.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/r5900/vector.rs) | `ff06e54f668b72d561afada98fc749c3b2b6e508` | MMI and VU macro decode |
| [src/r5900_ir.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/r5900_ir.rs) | `a98076d8d391f1551f4af0886ff6e59648099c69` | Instruction effect profile |
| [src/analysis/mips_delay.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/analysis/mips_delay.rs) | `a3129cd99d9f845206e8c96fe4a55f29eaa1c9f1` | Delay-slot model |
| [src/discovery.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/discovery.rs) | `2d37c74db16fef18312ae29ee3567c59621ef380` | Discovery orchestration |
| [src/image/r5900_unwind.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/image/r5900_unwind.rs) | `63dcad4e7c8cb0f72e18b873f9879b6067820c2b` | Declared frame ranges |
| [src/iso9660/ps2_boot.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/iso9660/ps2_boot.rs) | `993e379e4755d2a63079eeedbebd37d742887fee` | Disc boot observations |
| [benchmarks/corpus-policy.md](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/benchmarks/corpus-policy.md) | `8df9443056fd7394ca8500f5ba902f11fec1ef97` | Corpus rights and qualification policy |
| [benchmarks/playstation2-disc-boot.md](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/benchmarks/playstation2-disc-boot.md) | `31439a4d4f9135ac0b71aaa0fae4e7778e14d2c5` | ABI2 and unwind report |
| [benchmarks/playstation2-r5900.md](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/benchmarks/playstation2-r5900.md) | `593b74b79be50bff5bdf490b9ac84f54ac858569` | EABI64 report |
| [benchmarks/playstation2-r5900-baseline.md](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/benchmarks/playstation2-r5900-baseline.md) | `65c07ed5822950f398557926cca25b6f15bcc182` | Historical qualification |
| [benchmarks/hoeps2-four-tool.md](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/benchmarks/hoeps2-four-tool.md) | `e40f1a7c3ac73d00a11940b3cef4ed8f9182b7a0` | Historical peer comparison |

## Rights and source lineage

The root LICENSE and Cargo package declaration specify Apache-2.0. The scoped implementation modules are reference-only; their opening comments were screened, not a complete copyright chain audit. The scalar decoder explicitly identifies GNU binutils 2.42 and PCSX2 encoding lineage. Treat that lineage as correlated source evidence, not a new independent architectural oracle. The remaining modules require individual domain review before making architectural claims. No implementation text, fixture bytes or third-party notices are imported.

Cargo declares edition 2024, minimum Rust 1.98, and a lockfile with 235 package records including the root. Separate dependency notices identify upstream licence fallback sources; these do not automatically establish compliance for every dependency/version or the benchmark inputs. No Rust toolchain is available on the local PATH and local GitHub DNS failed; no Zword build attempted or claimed. No dependency added to the reference library.

### Corpus rights screening

- [glampert/ps2-homebrew pinned README](https://github.com/glampert/ps2-homebrew/blob/602441a6877a3136709d6320664340d52e3027a1/README.md), blob `02b7289b2e1d89ca99025e71aa41fd7d9788df8c`: publisher describes prebuilt demos and grants MIT terms for project source; identifies third-party models in Dungeon Game. No root LICENSE at the probed path. Prebuilt ELF, linked SDK and asset rights are not established by the source-code grant alone. Do not redistribute these inputs or derived embedded bytes; use original synthetic fixtures first.
- [HOEPS2 v1.0 README](https://github.com/2AGamesOfficial/HOEPS2/blob/v1.0/README.md), blob `c386b291ce6e04f47e1a2078c6a973770af8d403`, and [component notices](https://github.com/2AGamesOfficial/HOEPS2/blob/v1.0/HOEPS2/bin/LICENSES.txt), blob `135c5283707452fc25eb808775168a2b2a2f73ef`: author-published game with copyright notice; notices identify Apache-2.0 Tyra, AFL-2.0 ps2sdk and MIT tinyobjloader. No root LICENSE at the probed path; no verified blanket game or asset redistribution grant. Retain publisher links and aggregate reported metrics only; independent local replay subject to acquisition/rights review.
- Neither corpus was downloaded or executed in M1. Public availability does not grant redistribution rights. Zword's own corpus policy requires input lineage and rights review, and separates historical/unranked claims from qualified results.

## Novelty and domain review map

| Area | Existing reference coverage | Phase M candidate |
| --- | --- | --- |
| ELF loading | Existing linked executable mapping, ELF relocation, DVP and mixed-section observations | M2: compare profile flag interpretation in mips.rs and image.rs; retain verified EE/VU distinction, unknowns and overlap policy. Do not replace mapping policy with a name heuristic. |
| Function discovery | Existing bounded candidate traversal, symbols, pointers, dependencies and comparison | M3: additive bounded .eh_frame declared range observations; check primary format rules and existing facilities before implementing. No inferred exclusive ownership. |
| Decode and effects | Accepted scalar/MMI/COP models and VU macro decode | M4/M6: source comparisons and directed discrepancy fixtures only where novel. Preserve legality and support distinctions. |
| Flow | Existing delay and transfer evidence | M5: inspect startup continuation separately; syscall policy unchanged pending directed evidence. |
| Optical boot | Existing executable inspection | M9: investigate boot declaration provenance separately; not a general ISO port. |

The main new candidate is unwind-backed discovery, not a replacement decoder or discovery engine. Before implementation, compare exact native interfaces and accepted evidence, then verify CIE/FDE format interpretations from primary specifications. Start with explicit supported profile, bounded records, mapping/coordinate checks and separate declared ranges; retain missing/unsupported/malformed states. Any relocation support requires separately justified format interpretation.

## Published results, not independently reproduced

The disc report records historical revisions v73/v78 and later refreshes, not a run of the pinned archive in this session. HOEPS2's reported independent reference set contains 4,518 starts; the older traversal found 306 and the later frame-backed run found 4,518. Saved pseudocode-bearing rows grew from 568 to 5,133. Four earlier EABI64 images account for 1,441 saved rows. These are upstream coverage observations, not verified unique function identities or semantic accuracy. No benchmark timing ranking or duplicate independent evidence count adopted.

## Checkpoint

M1 scoped inventory complete with explicit rights/build residuals; no entire-tree equivalence, complete dependency licence audit or corpus redistribution clearance claimed. M2/M3 implementation and testing remain outstanding. Existing native baseline, package/interface/interchange/source versions and private regression results are unchanged. No code copied, game data published, production changes or upstream submissions.
