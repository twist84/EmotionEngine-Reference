# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Verified checkpoint — 2026-12-07

- Phase H8 [integrated acceptance](docs/validation/phase-h-acceptance.md) complete within the delivered scope. Latest validated implementation/consumer revision [224a1774](https://github.com/twist84/EmotionEngine-Reference/commit/224a1774c558aca4941ec98d2402f8bd2fc5d8ed).
- [Linux library CI 47888331044](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47888331044) passed 118/118 CTest, subsequent checks and both external package consumers. Verified exact-source artifact 16089229043: GCC 14.2/Ninja Release build 168/168, local CTest 118/118, installed/relocated and embedded consumers 1/1 each, all 14 new installed public headers independently compile in ISO C++23.
- Package 0.1.0; C++ interface, interchange and source schema version 1 unchanged. Legacy ee-elf SHA-256 matches accepted private baseline `cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52`; no fresh retail replay required.
- Original A–F, discovery stages 0–7, R1–R5 and [Phase G](docs/validation/phase-g-acceptance.md) remain accepted within their documented scopes.

## Next action — Phase I

Owner authorised Phase I on 2026-12-07. I1 primary rendered GS material remains blocked; I2 pinned GCC/GAS 16/16 actual object fixtures accepted within scope (GCC useful-delay loop remains inconclusive); I3 source screen accepted (21 pins classified, 2 executed tool projects, 18 source-inspected, 1 manual file-identity). See [residual audit](docs/analysis/phase-i-residual-research.md). I4 [scoped acceptance](docs/validation/phase-i4-acceptance.md) at 8683361; Linux 123/123 and both consumers; exact legacy ee-elf parity. I5 [scoped acceptance](docs/validation/phase-i5-acceptance.md) at 721c875: 249,472 independent mathematical/native execution cases, zero mismatches; Linux 128/128 and both consumers. No inferred physical accuracy.

- I6.1–12 [scoped peer acceptance](docs/validation/phase-i6-acceptance.md) and [detailed audit](docs/analysis/phase-i-peer-execution.md): five pinned peer projects actually executed. Play VF 112 word differences, excluded flag overflow 24, supported flags 8640/8640 and CLIP 7930/7930 match; QEMU two ADDU low64 witnesses and 22 unsupported packed selectors; Dobie/Iris/PCSX2 each 74208 full128 results match, no unrelated GPR changes. I6.12 56f066f exact archive 16109929447 verified; GCC 14.2/Ninja Release 4/4 and four-peer joint 49-partition import passed, older three-peer mode retained. Linux 47931984834 and PCSX2 47931984829 passed; final I6.12 Linux 47932385323 passed 132/132 and both consumers. I6 accepted within scope. No model changes or physical inference.
- I7.1–5 [robustness acceptance](docs/validation/phase-i7-acceptance.md) and [detailed audit](docs/analysis/phase-i-robustness.md): original decoder restored (2b30517), exact legacy ee-elf parity; Linux and Clang ASan/UBSan 134/134 and both consumers at 68837d8; 4096 seeded mixed cases, transport sequences, 350000 libFuzzer campaign executions (parser and structured interval/oracle), zero observed failures. Final 76c0bc7 source archive 16112732033 and fuzz artifact 16112701127 verified; CI corpus replay 274+513 files passed locally. Final Linux 47936573664 passed; I7 accepted within recorded scope. All 141 include and 7 CLI files byte-identical to accepted I6.12. I8 authorised with no new physical hardware requirement. I8.1 historical integer offline 816/816 scoped observations agree (70 scalar low64, 120 scalar full128, 594 packed full128, 32 zero-readback); exact native and grouping CI added, execution pending. Next reconcile I6 discrepancies and residuals, then I9; preserve H1 rendered GS, H2/I2 toolchain and H7.4 residuals, H6-D1/H7-D1 source-only disposition.

Windows CI reinstated by owner direction on 2026-12-07; both Linux and Windows matrix gates are active. First resumed matrix 47937471502 passed 134/134 CTest and both package consumers on Linux and Windows. Optional Linux-only peer, sanitizer and fuzz workflows unchanged.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

Keep this handover concise. No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
