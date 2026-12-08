# Phase J1 — Extended source inventory

Owner authorised 2026-12-08. Preserve [Phase I acceptance](../validation/phase-i-acceptance.md) and its [residual ledger](phase-i-residual-ledger.md). These ten repositories are additional to the G/H pinned inventories, not ten newly executed independent oracles. Revisions from exact GitHub ref lookups; metadata only unless domain audit identifies inspected blobs. No inferred reuse rights, source import or production integration.

| Repository and exact revision | Scope | Lineage and limits |
| --- | --- | --- |
| [TheBozos/BozoEngine](https://github.com/TheBozos/BozoEngine/tree/cfd8626f5a0dd1b10347fb3d5c778f647d6bf05d) | J2/J6: Function regions, alternate entries, symbol candidates and isolated replay | new lineage candidate; independence not established; licence metadata MIT |
| [glampert/oxide-vcl](https://github.com/glampert/oxide-vcl/tree/94361b28b29f8439fdeafb25d39496d482fe4cbc) | J3: VU scheduling, software pipelines, dependency and register allocation | historical VCL behaviour reported; no original compiler required; licence metadata Apache-2.0 |
| [marcosatti/orbum](https://github.com/marcosatti/orbum/tree/5286c1ad7ab258ea37ec65f23c3c005136bc9197) | J4: EE integer, COP0, VU and peripheral models | archived; implementation and provenance screen pending; licence metadata unestablished |
| [liuk7071/ChonkyStation2](https://github.com/liuk7071/ChonkyStation2/tree/309fd50b78655f1bd233fb8e78b3894904cfee7d) | J4: EE, timers, GIF and GS | incomplete historical emulator; capability unknown; licence metadata unestablished |
| [ARMSX2/ARMSX2](https://github.com/ARMSX2/ARMSX2/tree/fbecbf74de3d52caf1224b9bc3bbda25ae6d45a7) | J5: ARM64 JIT, SIMD and native memory paths | PCSX2 derivative (GitHub parent); not independent architectural vote; licence metadata GPL-3.0 |
| [danielgomesvieira2000/ps2-port-engine](https://github.com/danielgomesvieira2000/ps2-port-engine/tree/65c46e975a0c7f2c2eef67d283c97fe856a8040e) | J2/J6: Symbolic lifting, signature matching, replay and host contracts | new candidate; lineage and file-level rights pending; licence metadata NOASSERTION |
| [ps2build/tools](https://github.com/ps2build/tools/tree/db8a599daf1d6e0af908bc1c1a42ab3fbc59306c) | J7: DVP assembly, SRX fixups and executable packaging | README credits PS2SDK; distinguish implementation and inherited policy; licence metadata CC0-1.0 |
| [snuri00/ps2-web-recomp](https://github.com/snuri00/ps2-web-recomp/tree/d8a0a452274447b8e1da984bba1a82f7716e3e8f) | J2/J6: Entry discovery feedback, overlay identities, WebAssembly and WebGPU ordering | source lineage pending; do not infer independent correctness; licence metadata MIT |
| [mamedev/mame](https://github.com/mamedev/mame/tree/75cbe08489627920981d86c329fec75040c26a9b) | J4: R5900-specific and VU device models | scope exact supported selectors; no assumption of complete PS2 emulation; licence metadata NOASSERTION |
| [ps2dev/openvcl](https://github.com/ps2dev/openvcl/tree/f7ec7a9e8739317e13bf49c1048b79956c542416) | J3: VU compiler scheduling and parser behaviour | fork of jsvennevid/openvcl; compare inherited lineage once; licence metadata NOASSERTION |

The [version-1 JSON inventory](../../data/comparisons/phase-j-sources.json) preserves exact revisions. Branch names not confirmed for two projects are null; no pin depends on branch state.

## Unresolved candidates

- [hpsx64 official source archive](https://sourceforge.net/projects/hpsx64/files/Source/) and [historical GitHub mirror](https://github.com/Zero3K/hpsx64) are publicly indexed. Connector repository lookup returned 404; no exact mirror commit or authenticated archive digest established. Use an accessible source release and hash before making findings; avoid duplicate historical mirror votes.
- [naken_asm author PS2 page](https://www.mikekohn.com/software/playstation2.php) describes R5900/VU assembler support; attempted mikekohn/naken_asm lookup failed. Resolve canonical repository and exact revision before including it as a source pin.

## Review order and evidence

J2 BozoEngine and ps2-port-engine first, then web-recomp overlay feedback. J3 Oxide VCL and OpenVCL in parallel when possible; [initial timing and dependency source screen plus bounded checker acceptance](phase-j-vu-scheduling.md). [J2.2 BozoEngine and J2.3 signature artifacts verified, further overlay screening](phase-j-discovery.md). J4 bounded interpreter/selector and device-state tests, J5 ARM64 fork delta, J6 replay contracts, J7 object and format comparisons, J8 integrated differential runs. Require fresh original synthetic fixtures and independently inspect actual output before executable acceptance. Read existing licence and source attribution at the file boundary. Projects can remain source-only or unavailable if a required external dependency is inaccessible; explicitly record the boundary rather than claim tests. No new physical measurements or proprietary executables required.

J2.6 actual isolated web-recomp analyzer and J3.3 actual Oxide/OpenVCL arithmetic fragment executions are now documented in the respective domain audits. These are tool-specific executable comparisons, not additional independent architectural hardware oracles.

J4/J5 source and executable observations now tracked in [emulator/ARM64 audit](phase-j-emulator-arm64.md). orbum README establishes PCSX2-based rewrite lineage (not independent); MAME exact pinned headers exercised directly; ARMSX2 source policy kept separate from original host instruction experiments. No source pin advanced.
