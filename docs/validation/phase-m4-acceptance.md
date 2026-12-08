# Phase M4 — Scoped decoder and operand acceptance

Accepted 2026-12-08, within the bounded original synthetic corpus and documented projections. See [exact source and executed evidence](../analysis/phase-m4-zword-decoder.md), [primary audit](../isa/primary-manual-audit.md), [discrepancies](../discrepancies.md) and [source inventory](../analysis/phase-m-zword-source-audit.md).

## Exact baselines and gates

| Revision and role | Workflow and evidence |
| --- | --- |
| 792e49c M4.1 native directed fixture | Linux 48113342207 and sanitizer 48113341939, 161/161 each, both consumers, Linux historical 816/816; validation 48113342085 |
| [38330d1](https://github.com/twist84/EmotionEngine-Reference/commit/38330d1b24df61161e3e5cc28160956bc6846ede) M4.2 | [Actual peer 48114767522](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48114767522), job 147649071877; Linux 48114767560, 161/161, both consumers, historical 816/816 |
| [2194f561](https://github.com/twist84/EmotionEngine-Reference/commit/2194f561baed2952e0cfc52cdbb1f888a055eb77) final native implementation | [Linux 48116757629](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48116757629), job 147656150372; [ASan/UBSan 48116757462](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48116757462), job 147656147024; 161/161 each, both consumers, Linux historical 816/816, generated metadata and directed disassembly regression; validation 48116757469 |
| [fe1aa9dd](https://github.com/twist84/EmotionEngine-Reference/commit/fe1aa9dd5e513412d01bec3db6da40a31a0f64ba) final offline comparator/evidence implementation | [Linux 48119569128](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48119569128), job 147666154901: 161/161, five parser-control groups, historical 816/816, both consumers, interchange; [validation 48119568990](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48119568990), job 147666154500 |

Actual final workflow logs inspected. M4.4 changes are confined to optional offline test tooling, one integrated parser test step and documentation; no native code change. The M4.3 sanitizer result is the native baseline, not a fresh sanitizer run of the final evidence commit. Windows deferred by owner; last historical pass does not validate this revision.

## Actual peer and reproducibility

Pinned Zword 13399e63690f8a15fdede1657a841b2aa420dcf6, locked Rust 1.98.1, exact source identities and lockfile hash in the [M4 audit](../analysis/phase-m4-zword-decoder.md#m42-actual-executed-differential). Corpus 20,866 unique raw words, all 387/387 native EE/macro identities reached at PC 0x00100000; not exhaustive combinations. Original report: exact 7599, explicit alias 1198, native only 10629, neither 1396, different 44, peer only zero. Original artifact 16190294978 SHA-256 d112897bf0e9292639cfff7b639f4869e91fe5556080bad50e24ddfa472eb68f reverified, ZIP CRC clean; original comparator output reproduced byte-for-byte. Corrected native corpus strict GCC 14.2 C++23 O2 rebuilt from exact source artifact 16193027311 (outer SHA-256 188639287292ecabf43e4549d7cb969e24c54427e2c7430c86c9b261767df4ab, inner commit comment 2194f561 and both CRC verified). Native JSONL SHA-256 209eba353f38f84c8f42811028397b785929266c2e6dc5f15749e62388d60d11, unchanged peer SHA-256 ba7f073d88edb343537e07566fffe316f0e98fa896fc864d0eee1fe270895917. Repeated offline typed report SHA-256 7dee3b23d4cec8553d8d9cc4d91e78d4d580c58ba00c102dca26eab57bdc175f; comparator and parser test blobs exactly matched tested local files. Five independent synthetic parser test groups passed locally and on CI. Reproduction command and all policy counts in [M4.4 audit](../analysis/phase-m4-zword-decoder.md#m44--offline-typed-operand-projections).

Sanitizer archive 16193961281 SHA-256 f240caf28d4861d6c0798e84807701e8adf3801e5607e15835e34226f3a45f33 and final historical archive 16195540762 SHA-256 07d9195fed90562e19ec80718b7d79642e2dd44f435661b534a3f13a5ff091e9 independently hashed and ZIP CRC verified; sanitizer revision marker and CTest log checked. No new Rust build or local Rust execution, console measurements or private ELF replay.

## Accepted correction and comparison scope

Primary EE-ISA v6.0 printed pp.262,265,268 directly reviewed: PSLLVW, PSRLVW, PSRAVW operand order corrected to rd, rt, rs in JSON/generated table; identities, access roles, field coordinates and execution unchanged. Directed disassembly fixture; 39 distinguishable MMI ordered-register mismatches resolved, 1577 ordered matches and 66 omitted-zero aliases. Intentional version-1 operand-array/text correction documented in interchange; no schema bump.

| All-word operand report relation | Rows |
| --- | ---: |
| Numeric matches | 7249 |
| Explicitly normalised projections | 1440 |
| Separate signed encoded-value policy | 8 |
| Common recognition outside reviewed fixed fields | 144 |
| Native only | 10629 |
| Neither | 1396 |

All 8697 common recognised rows matching reviewed primary fixed fields accounted for, no unexplained operand projection differences under the stated parser policies. The 22 numeric matches outside contextual constraints remain explicitly marked; the 144 other common rows are outside primary fixed fields. The 10,629 native-only observations include 10,046 outside primary fixed fields; neither selector recognition nor absence establishes legality. Preserve exact original peer text and raw operands, separate policy notes (including high control indices, implicit ACC/zero product destination, biased shifts and VCALLMS byte/pair units), context and support. COP0 generic and specialised field classifier triage retained separately (43 reviewed forms, 16 missing in peer). COP1 spelling and eight signed MTSAB/MTSAH cases are not observed effects differences.

## Residuals and handover

Canonical VCALLMSR, 128 canonical VSQRT variants, VWAITQ and 16 specialised COP0 forms absent in pinned peer; corresponding noncanonical VCALLMSR/VSQRT recognitions retained outside fixed fields. VISWR one-hot mask legality unresolved. No exhaustive encoding legality, effective-width execution, implicit register/effects, hardware timing or whole-program discovery equivalence claimed. No new primary manual claims in M4.4; no upstream submissions or production repository modifications. Native library remains C++23 and no mandatory Rust dependency.

Accept the scoped M4 decoder/operand work. Proceed to M5 flow, maintaining default boundaries pending independent justification; see [initial flow source screen](../analysis/phase-m5-zword-flow.md).
