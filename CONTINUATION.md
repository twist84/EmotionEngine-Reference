# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-07

- Phase H8 [integrated acceptance](docs/validation/phase-h-acceptance.md) complete within the delivered scope. Latest validated implementation/consumer revision [224a1774](https://github.com/twist84/EmotionEngine-Reference/commit/224a1774c558aca4941ec98d2402f8bd2fc5d8ed).
- [Linux library CI 47888331044](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47888331044) passed 118/118 CTest, subsequent checks and both external package consumers. Verified exact-source artifact 16089229043: GCC 14.2/Ninja Release build 168/168, local CTest 118/118, installed/relocated and embedded consumers 1/1 each, all 14 new installed public headers independently compile in ISO C++23.
- Package 0.1.0; C++ interface, interchange and source schema version 1 unchanged. Legacy ee-elf SHA-256 matches accepted private baseline `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`; no fresh retail replay required.
- Original A–F, discovery stages 0–7, R1–R5 and [Phase G](docs/validation/phase-g-acceptance.md) remain accepted within their documented scopes.

## Next action — Phase I

Owner authorised Phase I on 2026-12-07. [I1/I3.1 audit](docs/analysis/phase-i-residual-research.md): rendered GS retrieval still blocked; seven exact source blobs inspected across spimdisasm, splat and decomp-kit, increasing cumulative source-inspected pins from 11 to 14. I3.2 completed the four remaining candidate screens (13 blobs); cumulative 2 executed, 18 source-inspected, 1 manual file-identity, zero candidate-only pins. I3-D1 nested-range trace grouping witness is source-only. I2.1 optional pinned GCC/GAS build and original object fixtures added; exact archive 16091274228 verified; local harness self-test, py_compile and strict inspector build passed; Linux CI 47893970655 passed 118/118 and both consumers; optional 47893970684 failed building pinned binutils due to C23 static_assert identifier. Corrected binutils host dialect GNU17. Reuses independent native inspector; directed signed-low relocation and GAS useful-delay toggle gates, GCC small-data/spill/loop observations. Local target tools absent, direct Git DNS unavailable. Corrected optional GCC/GAS CI 47894586418 passed all 16 fixtures; actual GAS useful-delay toggle distinguished, four signed-low addends verified; local independent inspection reproduced 16/16 raw reports. GCC loop toggle remains inconclusive. I4.1 native bounded interval coverage and symbol provenance adapter committed at 11092b6; verified archive 16095620357, local strict Release focused tests 2/2 passed. Linux CI 47897644316 passed 119/119 and both package consumers. I4.2 additive ee-fingerprint --coverage and version-1 JSON writer implemented; native/CLI/consumer validation pending. Next candidate dependency evidence. Continue I5–I7 independently. Preserve earlier acceptance. H1 rendered GS primary documentation, H2 distinguishing short-loop/GCC/GAS/SN Systems evidence and the other residuals remain open; see [H7.4 inventory](docs/analysis/phase-h-evidence-coverage.md) and [H8 acceptance](docs/validation/phase-h-acceptance.md). H6-D1 and H7-D1 remain source-inspected precondition findings, not observed runtime failures.

Windows CI remains deferred by owner direction; preserve compatibility, resume only when authorised. Linux remains the active gate.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

Keep this handover concise. No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
