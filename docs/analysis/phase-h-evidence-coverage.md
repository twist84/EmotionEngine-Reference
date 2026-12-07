# Phase H7.4 — Evidence coverage and residual inventory

Checkpoint: implementation/consumer revision [224a1774](https://github.com/twist84/EmotionEngine-Reference/commit/224a1774c558aca4941ec98d2402f8bd2fc5d8ed), [Linux CI 47888331044](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47888331044), job 146871417902. Job log confirms 118/118 CTest and both external consumers passed; exact-source artifact 16089229043 available for H8. No new Windows or hardware execution. This is a scoped index, not a percentage of architectural completeness.

## Pinned project dispositions

The following covers the 21 distinct records in [phase-h-sources.json](../../data/comparisons/phase-h-sources.json). Exact revisions are in that catalogue; no pin advanced. Assign each project the strongest **documented Phase H evidence at its catalogue revision**, not presumed completeness. Related historical revisions are explicitly distinguished.

| Project | Disposition | Evidence / residual |
| --- | --- | --- |
| Decompollaborate/rabbitizer | Executed decoder comparison | [H3](phase-h-decoders.md): 11981-word selector/context corpus and separate 37019-word targeted operands; exact pinned peer CI; not execution or universal encoding legality |
| ps2max32/llvm | Executed compiler/assembler fixture | [H2.3](phase-h-llvm.md): 14 original objects, five negative controls, 75 recognized words; not guest execution |
| gcc-mirror/gcc | Source-inspected | H2.4 seven exact blobs; actual GCC/GAS run and distinguishing erratum control residual |
| frno7/linux | Source-inspected | [H5.1](phase-h-kernel-mmu.md), kernel policy not CPU proof |
| frno7/qemu | Source-inspected | H5.1 generic and R5900-related model observations; actual scalar execution differential remains open |
| Arawn-Davies/kernelreloaded | Source-inspected | H5.1 boot/service conventions |
| andruxaster/ps2-linux | Source-inspected | H5.1 kernel policy |
| TamaribaEmu/OpenPS2BIOS | Source-inspected | H5.1 service observations, no boot |
| ps2dev/gsKit | Source-inspected | [H6.1](phase-h-device-runtime.md), submission/cache policy |
| ps2dev/ps2gl | Source-inspected | H6.1 VIF/graphics publication policy |
| libretro/parallel-ps2 | Source-inspected | H6.2 PCSX2 lineage, no independent physical timing |
| m7kor/Zmbor | Source-inspected | H6.2 PS2Recomp lineage and H6-D1 comparator witness, reachability untested |
| SandstoneDev/PS2RC | Source-inspected | H7.4 comparator and oracle harness below; no execution |
| ninjadynamics/PS2Docs | File identity only | GS manual/supplement blobs pinned; rendered review blocked; 4kbyter fork same pin not another oracle |
| OpenRAC/rac1-decomp | Candidate identity | Toolchain recipe technical screen still open; no game code |
| kira-502/decomp-kit | Candidate identity | Compiler/overlay tooling technical screen still open |
| Decompollaborate/spimdisasm | Candidate identity | Phase H pin not established as technically reviewed; symbol/relocation comparison residual |
| ethteck/splat | Candidate identity | Phase H segmentation/profile technical screen residual |
| LostTemplarRH/sce-symbol-scanner | Candidate identity | SDK recognition methodology residual; no SDK extraction |
| open-goal/jak-project | Candidate identity | Analysis methodology residual, no game assets |
| llvm/llvm-project | Candidate identity at catalogue main pin | H2.1 actual historical merged revision f4b593a792a61a53068f43b83854b39e304c03f9 inspected; do not attribute to catalogue main pin |

Totals: 2 executed tool/decoder fixture projects, 11 source-inspected, 1 file-identity archive, 7 candidate identities at their catalogue revisions. Two executed projects do not mean two physical oracles. Earlier Phase G actual peer runs remain separately indexed; no new actual emulator/console execution in H7.3.

## PS2RC validation methodology source screen

Pinned [SandstoneDev/PS2RC 8cd56bb6](https://github.com/SandstoneDev/PS2RC/tree/8cd56bb6feee32f963d6e430ff0eda85565d1005). Complete recursive tree returned without truncation. Four exact test/harness blobs inspected; no source copied or tests executed.

| File / blob | Scoped observation |
| --- | --- |
| [tests/poc1/run_oracle.py](https://github.com/SandstoneDev/PS2RC/blob/8cd56bb6feee32f963d6e430ff0eda85565d1005/tests/poc1/run_oracle.py#L24-L37), f39fa54bb91105900c800f22efb873c9a394f38c | Derives read extent from metadata, reads result memory in PCSX2 interpreter and recompiler modes, records mode/timing/shutdown/TLB misses/version; modes share lineage |
| [tests/poc1/compare.py](https://github.com/SandstoneDev/PS2RC/blob/8cd56bb6feee32f963d6e430ff0eda85565d1005/tests/poc1/compare.py#L11-L26), 6c541bf62f478328134494befde298cf35f968b4 | Test-major 32-byte output slices, per-test mismatch list; uses first test vector count for all; no exact input extent assertion |
| [tests/poc1/test_poc1.py](https://github.com/SandstoneDev/PS2RC/blob/8cd56bb6feee32f963d6e430ff0eda85565d1005/tests/poc1/test_poc1.py#L30-L70), 2fe7820cefdad60830c412ab04c83a1b52d43c15 | Nine host variants compared with PCSX2 interpreter; skips absent capture; special QFSRV/MFSA representation rule, not raw equality |
| [tests/oracle/test_pcsx2_smoke.py](https://github.com/SandstoneDev/PS2RC/blob/8cd56bb6feee32f963d6e430ff0eda85565d1005/tests/oracle/test_pcsx2_smoke.py#L139-L241), 300b7b813c11c514a3c184ac6eac8b728125a691 | Separately modelled expectations, hand-checked controls, explicit mode/done/stage/TLB checks; unavailable emulator/BIOS skip; BIOS fingerprint checked before/after; no fresh result available here |

### H7-D1 — Equal incomplete result blocks

Both PoC-1 comparators iterate expected rows and continue when corresponding slices compare equal without checking both file lengths first. Minimal constructed input: metadata declares one test with one 32-byte result; both result files empty. The only row consists of two empty equal slices, so the mismatch mapping is empty. Identical short rows and identical omitted suffix rows can likewise evade the comparison. This follows from the pinned source, not a run of the peer test suite. Actual runner may independently guarantee read extent; this is a comparator precondition gap, not evidence a published run was invalid. A caller can require exact expected total extent and matching per-test vector layout before comparison; missing rows must not become matches. The existing native checkpoint APIs already preserve absent/unknown/extent distinctions and reject empty known payloads. Do not normalize MFSA into bit count in the native architecture merely to match the peer rule. No external issue or proposed patch submitted.

## Stage coverage and reopening criteria

| Stage | Scoped evidence | Still unresolved |
| --- | --- | --- |
| H1 | Pinned manual identities; existing primary transcription retained | Render GS manual and supplement, verify revision/page and diagrams; no new GS legality or scanout claim |
| H2 | Source screen and executed pinned LLVM fixture | Useful-delay distinguishing short-loop case, GCC execution, SN Systems and broader recipe/toolchain identities |
| H3 | Actual Rabbitizer decoder/context/operand runs | Broader independent decoder/effect and execution comparisons, contextual legality, unresolved descriptor differences |
| H4 | Native/static/CLI synthetic tests, actual compiler-object inspection and byte-identical legacy ee-elf | Further candidate source audits; actual runtime receiver/ownership/indirect targets, dynamic overlays, linking and full reachability |
| H5 | Five pinned projects plus primary TLB field/probe/sequence projections | Scratchpad mixed probe, physical TLB/exception timing, actual QEMU/kernel execution |
| H6 | Four source projects, synthetic stream/transport/order fixtures | Physical GS/DMA/VU/worker ordering, cache/SIF/IPU timing, H6-D1 queue reachability |
| H7 | Bounded deterministic parser tests, scoped sanitizers, multi-oracle grouping, source comparator screen and this inventory | Actual multi-emulator/physical captures, broader grammar and mutation coverage, whole-library sanitizers |
| H8 | [Accepted within delivered scope](../validation/phase-h-acceptance.md) | Exact-source final Release, version-1 and legacy ee-elf parity verified; Windows explicitly deferred, no closure of earlier residuals |

No synthetic result, compiler object, source agreement or peer comparison establishes new hardware observation. Retain earlier discrepancies/withdrawals and do not close residuals by majority vote. H7 accepted within bounded infrastructure scope; H8 accepted the delivered scope only, not H1/H2 unfinished evidence. Further major research requires owner authorisation.
