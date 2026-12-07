# G6.4 — Recompiler discovery source comparison

Source-only review of the exact G1 pins, 2026-12-07. No game input or peer execution. The projects have code-generation/runtime objectives different from the reference's advisory evidence inventory.

## EERecomp / PS2-Recomp-Tool

Pinned [danny199012/PS2-Recomp-Tool 71aaba36](https://github.com/danny199012/PS2-Recomp-Tool/tree/71aaba36d61201c3b023f74333d2e0eaa469ffb1).

[libs/analysis/src/analysis.cpp](https://github.com/danny199012/PS2-Recomp-Tool/blob/71aaba36d61201c3b023f74333d2e0eaa469ffb1/libs/analysis/src/analysis.cpp), blob `d054c4ca9982a3f03831a83e64df6b39944da747`:

- 63–76,108–135: executable sections, negative ADDIU/DADDIU SP frame shape, imported entries can authorize a 4 KiB lexical data window. A data blob later copied to executable RAM requires explicit mapping identity; our mapped executable evidence does not widen from import alone.
- 139–252: eleven-word lexical jump-table lookback, partial base propagation across shifts and unknown index, scan until non-executable/misaligned target, 64 KiB radius from first valid target and caller limit. No proof of a dominating index bound or current register definition from that pattern alone. Adjacent valid targets can still belong to a different table.
- 271–363,387–423: entry/symbol/import seeds, recursive direct traversal and prologue sweep, single claimed owner map; indirect JR table candidate, JALR unresolved, backward unclaimed jumps may become call seeds. Code-generator policy rather than function identity proof.
- 434–499: truncate overlapping linear emission ranges and create rescue entries for claimed PCs outside the truncated owner range. This may preserve runtime registration, but does not establish independent functions or remove shared architectural bodies. Do not classify rescue rows as confirmed call provenance.

## PS2Recomp

Pinned [ran-j/PS2Recomp ccc1655f](https://github.com/ran-j/PS2Recomp/tree/ccc1655f4fe015b1615eb1a5d63e15acf6d69561).

- [ps2xRecomp/src/lib/elf_parser.cpp](https://github.com/ran-j/PS2Recomp/blob/ccc1655f4fe015b1615eb1a5d63e15acf6d69561/ps2xRecomp/src/lib/elf_parser.cpp), blob `565ccfe8ea9440bd6635418c587b9897b7169365`: 505–594 delayed SP/GP prologues, leaf and short tail candidates; 1404–1590 switch-table source words excluded from data pointer scanning using provisional code ranges and bounded lexical shape; 1597–1830 dedicated initializer sections, 32-byte neighboring anchors, class-descriptor and alternating pointer/ID patterns, periodic record triples up to 64-byte stride with distinct targets and entry-like checks. These are empirical source policies, not object identity or ABI specifications.
- [control_flow_analyzer.cpp](https://github.com/ran-j/PS2Recomp/blob/ccc1655f4fe015b1615eb1a5d63e15acf6d69561/ps2xRecomp/src/lib/control_flow_analyzer.cpp), blob `f493863ccffe8464e0e3842e6d226021798201c0`: 328–352 configured table target evidence; 364–455 lexical bound checks (30/256 instruction windows, at most 1000 cases); 467–493 unresolved indirect fallback registers all known instructions in the coarse function extent. This is runtime reachability support, not an assertion that every registered PC is a function.
- [ps2xAnalyzer/src/analysis_passes.cpp](https://github.com/ran-j/PS2Recomp/blob/ccc1655f4fe015b1615eb1a5d63e15acf6d69561/ps2xAnalyzer/src/analysis_passes.cpp), blob `bf50f195ede3b9dddd2dae753f9ee7b83e646e84`: lines 94–338 separate jump-table analysis pass; 341–444 strongly connected call-graph components and self-recursion classification. Call graph completeness remains dependent on supplied edges.

## Reference disposition

Existing discovery stages 0–7 retain raw evidence, independent overlapping ordinary/delay walks, guarded switch shapes, pointer/slot provenance, structural families, thunk observations and optional runtime correlation. See [acceptance](../validation/discovery-acceptance.md). Do not import the peers' exclusive ownership, lexical widening, or fallback registration policy.

One scoped extension is justified: current pointer_entries.hpp lines 144–196 records noncontiguous families at strides 8–32, while PS2Recomp's periodic table evidence considers strides through 64. Add an optional caller-selected native query for 36–64 byte stride, with raw already-mapped rows, distinct target requirement, maximal chains, source section/program/file-coordinate continuity and independent stride alternatives. It excludes previously marked contiguous runs and does not require neighboring candidates to be adjacent in the candidate vector. It does not infer the peer's callable-entry or class-descriptor conditions. No new seeds, classification, default discovery, public version-1 schema or ee-elf change. Synthetic fixture covers all eight strides, interleaving, maximality, duplicate targets, mapping separation, malformed ordering and bounds. CI and exact-source local validation pending. Additional class-descriptor, overlay, runtime and peer execution research remain separate.

G6.4 validation: exact tracked-source archive 16072030142 inner SHA 7931e1120885cd286a2a0d2543f50c5021f45f03 verified; GCC 14.2/Ninja Release strict target, focused CTest 1/1 passed (0.01 s). Library [CI 47844495981](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47844495981) Linux in_progress, Windows in_progress at inspection. New header not included by shared inspection/discovery sources; no private regression required. No actual peer or game execution.

Final library CI 47844495981 both Linux and Windows passed before owner-directed Windows deferral. Scoped G6.4 accepted.
