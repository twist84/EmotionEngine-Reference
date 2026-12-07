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
- I7.1 whole-reference ASan/UBSan workflow added: all CTest targets/tools and installed/embedded consumers, fatal diagnostics and leak detection, bounded CI timeout, optional workflow separate from Release gate. Initial sanitizer CI 47932920574 failed before runtime: GCC ASan constexpr pointer comparison in decode_ee. Reproduced on local GCC 14.2; equivalent selector-status branch compiles and focused sanitized test passes. Rerun 47933470779 failed at another constexpr pointer check (encoding observations); use Clang for full sanitizer instrumentation while retaining GCC Release and compile-time assertions. I7.2 seeded bounded mutation test added, exact-source local and CI validation pending. H1 rendered GS, H2/I2 toolchain residuals and H7.4 evidence residuals remain open; preserve earlier acceptance and H6-D1/H7-D1 source-only disposition.

Windows CI remains deferred by owner direction; preserve compatibility, resume only when authorised. Linux remains the active gate.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

Keep this handover concise. No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
