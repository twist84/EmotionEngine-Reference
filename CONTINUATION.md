# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md), [I1–I9](docs/validation/phase-i-acceptance.md) and [J1–J9](docs/validation/phase-j-acceptance.md) accepted within their documented scopes.

- Latest native revision [28b856f](https://github.com/twist84/EmotionEngine-Reference/commit/28b856f77251b4a6935f7f55d64701cc99bb8d13); final integrated revision [946382a](https://github.com/twist84/EmotionEngine-Reference/commit/946382a0b24b4dc2f81b328d5c2f71311a96d212): [Linux 48040847285](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040847285) 141/141, 816/816 historical rows and both package consumers; [sanitizer 48040567435](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040567435) 141/141 and consumers; [VCL 48040847070](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48040847070) passed. All three latest archives digest/CRC checked; 103/103 instrumented commands, 20 loop value-flow evaluations (12 strict-window matches, eight extra reads).
- Windows matrix intentionally disabled by owner; retain all platform steps and cache policy. Last Windows pass [48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271) at de31088, 134/134, both consumers.
- Package 0.1.0; C++ interface, interchange and source schema 1. Original 141 include and seven CLI source blobs unchanged since Phase I; seven additive headers. Last measured legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52; no new binary measurement.
- [Phase J acceptance](docs/validation/phase-j-acceptance.md) links every domain audit, exact source pins, evidence boundaries and artifact identities. Existing AArch64 results retained; further host-specific work deferred.

## Current work — Phase K (authorised)

[Phase K](docs/roadmap.md#phase-k--guest-architectural-evidence) authorised. [K1/K2 audit](docs/analysis/phase-k-guest-evidence.md): hpsx64 v0500 archive verified by 48044052072; [63 PS2 file identities](docs/analysis/hpsx64-v0500-ps2-inventory.tsv) retained permanently. Technical source-content review remains. K2.1–K2.5 accepted within scope: abstract/linked guards, translated byte-level alias observations (65536 oracle cases), and explicit image lifecycle/capture binding. Latest native revision [ac7b501](https://github.com/twist84/EmotionEngine-Reference/commit/ac7b501da13e97ab68114dd87e99f4d6c86d1b22), integrated 48047208352 and sanitizer 48047208279 passed 146/146 and both consumers; integrated 816/816. Windows deferred. K3.1 isolated VI visibility at 1fb96cc passed 48048685395 (2160/2160 plus JR/JALR; artifact verified). K3.2 original 105000 Q/P common-T model controls added; integrated/sanitizer pending. K3.3 dynamic VI producer-distance observations and below-minimum trip controls added to the existing compiler loop probe; optional comparison pending. Next verify integrated/sanitizer/compiler gates and evidence. Existing primary placement and historical controls unchanged. Continue hpsx64 source-content review when useful; then K4/K5 device and format work. No host-specific research or shared legacy inspection changes.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
