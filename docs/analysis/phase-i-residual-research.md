# Phase I — Residual research and independent verification

Owner authorised Phase I after [H8 acceptance](../validation/phase-h-acceptance.md). Retain the accepted implementation and evidence distinctions; no production migration.

## I1 — Primary manual access

2026-12-07: alternative public GS manual catalogue at [DarrenRainey/PS2-Programming-Docs](https://github.com/DarrenRainey/PS2-Programming-Docs) identified; direct raw supplement endpoint and the previously pinned ninjadynamics/PS2Docs main-manual endpoint were inaccessible to the web retrieval tool. No PDF pages rendered, no alternate exact byte identity established. Existing H1 evidence remains unchanged. Reopen when an exact source is accessible; never redistribute manuals.

## I3.1 — Three candidate source screens

Complete recursive Git trees returned without truncation for all three existing Phase H catalogue pins. Seven exact blobs inspected. No peer implementation copied, no third-party code execution or licence determination. These are additional Phase I observations, not retroactive changes to historical H7.4 evidence classification.

| Pinned source / location | Git blob | Observation |
| --- | --- | --- |
| [spimdisasm Relocation.py L16–50, L96–156, L158–197](https://github.com/Decompollaborate/spimdisasm/blob/999252b56aa8c40a2da51626d30cff22a5a03692/spimdisasm/common/Relocation.py#L16-L197) | fb44b73d63425427a15c845f7f25b4ad93d90e39 | Distinct relocation type enumeration, symbol/static reference and addend fields; unknown enum values return None; assembly output depends on relocation class and migrated-function policy. Custom negative constant types are presentation constructs, not ELF types. |
| [spimdisasm CompilerConfig.py L13–73, L92–97](https://github.com/Decompollaborate/spimdisasm/blob/999252b56aa8c40a2da51626d30cff22a5a03692/spimdisasm/common/CompilerConfig.py#L13-L97) | 628431fde2fb4e611ba991870b456e985e93aa40 | MWCCPS2 previous jump-table alignment exponent 4 and disables large-addend workaround; EEGCC exponent 3 for jump tables, strings and functions. Multiple HI-to-LO pairing is configurable. Alignment fields are analysis policies, not universal ABI requirements. SNC profile is labelled PSP, not direct PS2 SN compiler evidence. |
| [splat platforms/ps2.py L5–9](https://github.com/ethteck/splat/blob/b35a4414b31725c3b3f423829427b08ccde119dc/src/splat/platforms/ps2.py#L5-L9) | adee3bb92a578d224b549bdb4298a8fc52f35a64 | Configures EABI64, section alignment constraint and disables Rabbitizer toolchain treatment of J as unconditional branch. Shared tool lineage; not independent decoder evidence. |
| [splat vtables.py L7–27](https://github.com/ethteck/splat/blob/b35a4414b31725c3b3f423829427b08ccde119dc/src/splat/segtypes/ps2/vtables.py#L7-L27) | afbdbd17657c00ab2ca3e8d1604e92eda8db8910 | Explicit allocated .vtables section policy, disables string guessing and renders owned symbols as signed 32-bit data. Does not itself establish a C++ receiver or method target. |
| [splat overlay_metadata.py L13–79](https://github.com/ethteck/splat/blob/b35a4414b31725c3b3f423829427b08ccde119dc/src/splat/util/metadata/overlay_metadata.py#L13-L79) | fb219682f7739066008d00cef664fd1f46d01e93 | Caller-supplied exclusive RAM group; stores segments by ROM start, diagnoses duplicate start and computes bounding ROM/VRAM intervals; half-open interval checks. Bounding envelope can include holes. |
| [decomp-kit cc.sh L13–20, L32–60](https://github.com/kira-502/decomp-kit/blob/3ae9a231d887f187617e25756c7fa866703fa5a1/templates/ps2/tools/cc.sh#L13-L60) | 3b75df8cefa4d669e6f454ca857c46da7459a3ca | Configured EE GCC version, separate GCC 2.96 preprocessing, native or Windows/wibo compiler assembly output followed by little-endian GNU as with R5900/EABI and configurable -G; MWCC route instead emits object then applies padding and jump-table postprocessing. SN Systems build identity is described by recipe comments only; no exact executable or actual run established. |
| [decomp-kit pad_functions.py L18–37](https://github.com/kira-502/decomp-kit/blob/3ae9a231d887f187617e25756c7fa866703fa5a1/templates/ps2/tools/pad_functions.py#L18-L37) | 9ebbedbbec02855af413fb170a4d0bc3f956561b | Chooses first non-NON_MATCHING STT_FUNC name per text section, derives target slot bytes from matching assembly comment count, zero-extends short sections; does not truncate oversized sections. Explicit reconstruction policy, not original compiler function-size evidence. |

### Independent follow-up targets

- Distinguish assembly rendering workarounds from raw relocation evidence. For future directed fixtures compare signed-low addends at -32769, -32768, 32767 and 32768 and retain raw relocation identity and unresolved pairing. No change to existing ELF projection until actual compiler/assembler evidence warrants it.
- Keep overlay identity, per-member half-open interval and group envelope separate. For synthetic members [0x1000,0x1100) and [0x1200,0x1300), address 0x1150 is inside the group envelope but neither member. This is a constructed distinction, not a reported splat failure; inspect callers before claiming a defect.
- Treat explicit vtable segment/type hints as separate from automatically discovered pointer families and runtime receiver provenance. Compiler-produced section padding, source symbol size and reconstructed slot extent are separate facts. Do not expand legacy ee-elf ownership from these heuristics alone.
- Continue with exact OpenRAC recipe, SDK scanner methodology, OpenGOAL analysis and upstream LLVM catalogue pin. GCC/GAS execution, useful-delay loop control and actual SN Systems identity remain I2 work.

Cumulative coverage at unchanged 21 Phase H pins is now 2 executed tool/decoder projects, 14 source-inspected, 1 file-identity screen and 4 candidate-only identities. This is a scoped source screen, not coverage of every file, actual runtime or physical accuracy.
