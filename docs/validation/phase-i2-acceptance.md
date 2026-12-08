# Phase I2 — Scoped compiler and assembler differential acceptance

2026-12-08. Actual original synthetic objects inspected using pinned public toolchains. The original I2.1 16-object baseline remains historical; expanded runs are not additive unique instruction or hardware cases. No proprietary compiler, SDK or retail executable imported.

## Verified runs and artifacts

| Pipeline | Workflow | Fixtures / objects | Artifact ID |
| --- | --- | --- | --- |
| Modern GCC/GAS | [47946292772](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47946292772) | 40/40 successful objects | 16117861580 |
| Contributor LLVM | [47946292719](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47946292719) | 19 invocations, 14 objects, 5 expected negative controls | 16116777558 |
| Upstream Clang/MC | [47946292663](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47946292663) | 37 invocations, 36 objects, 1 expected rejection | 16120280831 |
| Historical GCC/GAS | [48017990174](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990174) | 28/28 successful objects | 16148249176 |

All report errors empty; independently downloaded ZIP SHA-256 verified against GitHub artifact metadata, and every reported original source and emitted object digest verified locally. Historical assembly digests also checked. Report and artifact identities:

| Artifact | ZIP SHA-256 | report.json SHA-256 |
| --- | --- | --- |
| 16117861580 | c91dec78c7fde5fd7e1dae37e1c6281885c196b81f53bf2e7913f6be55ae464c | 410c8836ef8be5f00300df03968964465965e4c91889eebb9a0be5f1805ea5e6 |
| 16116777558 | 98beec5ac1a631e0b0f300070b653a3a7770958dbc3b3cda42d49d08eb7034ac | 609baad061d946697e29542e3ab3a153a858be4b24d9c4df43ea6019927bb37f |
| 16120280831 | a494e29bf60649659763e1765179f9c7ce2b53d32ff2859e9d6421976f16093f | a4d4ea432f022b11a5dcad480adadf7e87a8155f2b12ae435759078b7658eef4 |
| 16148249176 | a05fa05f5e206739aa8f437ae6fd030aefbb4f085b8fb53bea7fc22cac6f784e | b80eafb30d40539c4a9d0cece8c9179b79ebb992dba7ccebfcd8a5e1791c0e06 |

Actual tool executable SHA-256 retained in reports. Modern GCC afdaaad124937d59c0ee063b372d2d8173b5ec7566d721277c8fe613a2da91c9; shared GAS 6f642ecc13a805e72fee4cea9d9ac4408cd54e48af25bb6c8b2a38b8fc38c240; upstream Clang 053c5e0e213aaa1683cee07fabe39f81bad64a631c32fec4f4fc16e5d1ada0b6, MC 8dece5370bde5c8364a9a8a401e8c89560ee5cd6e6ba07f3d41989e1a890f6f2; contributor llc 8fb8f7bfa98441d45bb5f898a8644f5efbad34118baa3a8231c91b597fc2463a, MC 4df3065d62f4e771c4479fc3c01263994ec29d98e56a3c2caf3d5ad0b80ceca5; historical GCC f042e21ce757eba13917aa62f9e55fda818c32eac237f5f12e9b5a02be0a2597. Native inspector SHA-256 505b1e71d112c717c4a9719302bb90790762fd5c214dce8d100bbaf4f4486227 common across all four artifacts. Keep source pins and compiler/assembler boundary distinctions from the detailed audits.

## Short-loop results

- GAS: workaround-enabled simple loop four words, branch 1500fffd and NOP slot; disabled three words, branch 1500fffe and useful 25290001 slot. Both signed-low boundary and explicit positive controls pass.
- Modern GCC: none of nine expanded pairs meets the defined NOP-delay distinguishing criterion. Load_0 and indexed_0 retain useful delay words with either setting; original pair retains the same branch-likely shape. Longer-loop pairs can differ in scheduling. This is an observed compiler/assembler result, not a proven physical erratum violation; no general claim that the fix is ineffective.
- Contributor LLVM: original pair identical NOP slots; remains inconclusive for the toggle.
- Upstream Clang: five of ten pairs distinguish useful slot without mitigation versus NOP with mitigation (store_1, load_0, load_1, indexed_0, indexed_1). Long-loop controls retain identical useful slots. Raw ELF flags differ between workaround settings (20921101 versus 20001101 in these objects); do not infer target legality from the flag alone.
- Historical GCC: six of ten pairs distinguish NOP delay; indexed_1 also grows from six to seven words, so lengthening and NOP counts overlap. Its actual output corroborates both historical source strategies; the setup includes separate pinned GAS with its short-loop fix disabled, not the commercial historical assembler. Branch-likely controls retained. The scanner records syntactic backward branch candidates, not proved loops; unconditional BEQ-zero aliases and control-flow merges in other fixtures are not automatically loops.

## Function discovery and format findings

Matched modern GCC/Clang O32 small-data fixtures both emit 0, 2, 3 GPREL16 relocations at G0/G2/G8, respectively. Historical EABI emits the same counts but is not an ABI-matched code-size comparison. O2 five-function source: modern GCC leaf/nonleaf/tail/indirect sizes 12/36/8/44 bytes, Clang 12/40/28/48; aligned leaf at offset 128, size 8 in both. GCC emits direct tail J; Clang retains ordinary call/return in this fixture. Both multiple-inheritance objects contain a 12-byte adjustor thunk (_ZThn4_N9s_derived5applyEj), section placement differs. Switch dispatch size with/without jump tables 108/144 bytes GCC, 184/280 Clang. These are single synthetic fixture observations, not universal heuristics. Historical O2 with global function alignment: offsets 0/32/96/128/192, sizes 12/40/28/48/8; SD/LD preservation, versus modern O32 SW/LW. Distinguish padding, symbol sizes, sections, relocations, compiler flags and ABI. No change to discovery ownership or shared architecture model justified.

## Historical fixture repair and cache control

Original historical run 47946292783 produced 25 valid objects, three function-layout fixtures rejected the modern function alignment attribute. Artifact 16115368653 ZIP verified b5aa8fa599153fa4567376b207326982445ed96d6427083dab2ba84af22ccf50; compiler diagnostic explicitly rejects function alignment. Repair [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126) preserves function bodies and uses historical global -falign-functions=32; not equivalent to a per-function attribute, documented as a separate alignment scope. Warm successful run restored verified binutils and historical GCC installations, identical executable hashes to failed run, all 28 fresh fixtures passed. No weakening or removal of test families.

I2 accepted within executed public-source and source-inspected commercial attribution scopes. Remaining commercial SN Systems/MWCC binary identity and original assembler behavior, additional compiler flags, ABI, relocation and complete discovery generalisation, physical erratum correctness remain nonblocking research. No claim of full compiler validation or hardware execution. See [historical compiler audit](../analysis/phase-i-historical-compilers.md), [residual audit](../analysis/phase-i-residual-research.md), [CI policy](ci-cache-policy.md).
