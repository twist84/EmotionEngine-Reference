# G4.1 — VCL scheduling and VU storage overlap

Pinned [ps2build/vcl](https://github.com/ps2build/vcl/tree/6974db22ad67a13ffb8097263459fc71f001ffc2), inspected 2026-12-07. Peer scheduling rules are not physical timing evidence. No Go source imported.

| File | Git blob | Observation |
| --- | --- | --- |
| [sched.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vcl/sched.go#L183-L225) | 5e3a8542eb283a2e8ccd2ed3ce91318548e8c41a | RAW/WAR/WAW resource sets, optional flag WAW; memory ordering uses base identity and comparable offsets; distinct bases and load-before-store not ordered by this predicate |
| [sched.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vcl/sched.go#L259-L271) | same | Ordinary VF same-register pairing conflict even disjoint lanes; VF0 excluded |
| [pairing_test.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vcl/pairing_test.go) | 266d8b4482c69d28b1b4006f0c3fd9aa75f50efb | Directed same-register/disjoint-lane, distinct-register, flag/ACC cases |
| [gen.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vcl/gen.go#L78-L175) | cabc2a2ab1fb4b8daab2f17b96b132a060cdccd1 | Nominal ready clocks, special bypass credits and flag padding/interlock policies |
| [isa_table.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vcl/isa_table.go#L67-L90) | 6162be6fadcc3fb0b83bdfd429863a642294804d | FMAC/LQ nominal table latency 3 with ready +1, DIV/SQRT 7, RSQRT 13, ILW/ILWR 4 with ready +1 |
| [access.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vcl/access.go) | 9a798629ffe6e116ac335a15910010810d032631 | Operand lane sets, rotating masks, auto-update base writes |

Same-register ordinary write precedence agrees with existing EE-VU pp.44–45 primary query and bounded execution (lower destination suppressed even for disjoint masks). This corroborates the reference but does not resolve flags, ACC or simultaneous physical retirement. VCL nominal latency table is not a direct measurement: compare effective ready formula, not the raw integer alone. FMAC 3+1 agrees with nominal four-cycle reference; ILW 4+1 and Q/P interlock-dependent ready rules are scheduler-policy differences, not grounds to change R2 publication. The special bypass credits (FTOI-to-MTIR, load-to-FTOI, load-to-MINII) need separate primary and hardware review.

## Conservative address-overlap observation

The peer memory dependency predicate does not prove nonaliasing for distinct VI bases (e.g. VI1=5 and VI2=5 with zero offsets), and does not on its own establish safe load-before-store movement. Even distinct raw qword coordinates may alias under the separate existing observed-wrap model. These are scheduler assumptions, not asserted peer bugs; the rest of its scheduling context may constrain use.

Added independent native `vu_memory_overlap.hpp` using existing canonical/observed-wrap address projection, known optional raw qword values and caller-supplied lane masks. Reports distinct storage, read/read overlap, RAW, WAR, WAW, invalid input or unresolved. Preserves both address projections and optional overlap mask; refuses to infer local-storage overlap for aperture or unknown coordinates. No instruction scheduling, physical forwarding, address evaluation or safe reordering claim. The two access records describe already evaluated addresses; auto-update ordering must be supplied by the caller.

Directed tests cover 18,432 finite local coordinate/mask/access combinations (2 units × 3 × 3 addresses × 16 × 16 masks × 4 directions), canonical/observed-wrap alias difference, unknown addresses, aperture and invalid inputs. Integrated CTest pending. Existing ELF and execution paths unchanged.

## Next G4 work

Inspect object emitter/reader and actual assembler/decoder round-trip scope; compare special bypass evidence and static cost reports without equating issue-word counts with measured elapsed cycles. Then G5/G6/G7 high-value comparisons.

G4.1 validation: [library CI 47823559873](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47823559873) passed both Linux and Windows; structural CI 47823559962 passed. Native exact-source fixture passed locally in combined G6.1 and G5.1 Release builds.

## G4.2 initial object-format source review

Pinned [elfout.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/dvpas/elfout/elfout.go), blob 6374eefcf105e2b210ef8d29f19271b97f0e75f0: writer emits little-endian ELF32 ET_REL EM_MIPS, flags 0x20920024, .vutext PROGBITS ALLOC|EXEC, default alignment 8, .symtab/.strtab/.shstrtab; locals before globals, local section symbol, byte offsets within .vutext. This emitter has no relocation section output, and does not establish the complete Sony DVP ABI. Pinned [object.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vsm/object.go), blob 32fb73ba76e2c2435ec005560d77043be38129b0: Go ELF reader skips NULL sections, reads non-NOBITS bytes and named symbols/section symbols, declares Relocs without populating it in ReadObject. Do not infer relocation support from the type. Existing ELF/DVP read-only API is the foundation; next independently generated synthetic .vo profile and actual emitter/decoder interoperability where tooling is available.

### G4.2 actual object interoperability fixture

Original synthetic VSM source and independently laid out ELF32 .vutext fixture: seven instruction pairs, IADDIU immediate, ISWR lane mask, I-bit literal, branch target and E-bit delay word; local target and global begin/end symbols with byte offsets, no relocations. Native `ee-elf --jsonl` verifies raw section/table/symbol fields and bounds, `ee-disasm --jsonl` consumes the extracted exact bytes under caller-selected VU1 and zero base. This uses existing public interfaces rather than inventing a new DVP mapping. Lower NOP alias retains raw MOVE.0 identity; ET_REL does not prove runtime placement. A separate Linux CI workflow checks out exact pinned VCL, builds its Go tools, assembles the independently authored VSM, checks actual object metadata and raw words against the synthetic case and checks peer disassemble/reassemble payload and named-symbol parity. No Go or peer source required by the standalone library or its normal synthetic tests. Local Go 1.23.2 cannot build peer requiring Go 1.26; network unavailable in local runtime. Actual peer test pending dedicated CI; normal CTest covers independently generated object on both platforms.

G4.2 validation: exact archive 16063455218 inner SHA f3769acb2df8546cc9f6ee1b0dc0b5468c0e1421 verified; native tool source/include bytes identical to exact d8b6450 Release build, synthetic 7/7 raw pairs and 3/3 named symbols locally. [Dedicated VCL CI 47826509695](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47826509695) completed successfully, Go 1.26.11: actual assembly 7/7 pairs and 3/3 named symbols, disassembly/reassembly identical payload and named symbols. Standard library CI 47826509823 running at inspection. No physical result or inferred placement.

Final standard library CI 47826509823 completed successfully on Linux and Windows. G4.2 scoped object profile interoperability accepted; broader assembler coverage/scheduler and simulator comparisons remain separate.

## G4.3 — Simulator source review

Pinned [vusim.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vusim/vusim.go), blob `67e7f67246aaaa06805cbfa0b7c692a4af65a6fd`:

- Lines 304–354: lower same-register writes suppressed as in the primary whole-register precedence model; optional pending-load to FTOI (three-cycle credit), load to MINII (two), FTOI to MTIR (three) forwarding. Lines 561–563,957–982: default interlock waits on any mentioned VF/VI register including destination and disjoint lanes, independently of these bypass credits; stale-read mode skips that interlock. Do not infer primary lane-sensitive RAW or measured cycle behavior from either simulation mode.
- Lines 191–219,488–491: host float32 clamp, NaN-to-zero, MAC zero and sign masks shifted by 4 and 8, no U/O bit production in that function. Existing primary projection in vu_state.hpp lines 68–107 uses Z at 0–3, S at 4–7, U at 8–11 and O at 12–15; one active x lane with positive zero produces 0x0008 in the primary projection versus 0x0080 in the reviewed peer function. No claim about physical readback from peer model.
- Lines 750–771,918–923: DIV and RSQRT substitute 1e-30 for host zero divisor; no FDIV I/D update in that branch. Existing primary/numerical projection uses explicit raw zero classification and saturation/flags. Nominal Q publication delays 7/13 agree, not the numerical zero path. Lines 907–911 use fixed 1.0 RNG initialization and unchanged R for RNEXT; do not use simulator as full RNG oracle.
- Lines 529–611: out-of-range PC, max-kick threshold, E completion and cycle budget have different exit paths. A true return from the first two is not proof of a complete microprogram or physical stop. E completion includes four extra simulated cycles; no physical elapsed-cycle inference.

Pinned [dual_test.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vusim/dual_test.go#L8-L42), blob `7fc0a47fb77eff68302457101cc87cc18b8580a3`, tests upper-only write even with disjoint masks. Pinned [equiv_test.go](https://github.com/ps2build/vcl/blob/6974db22ad67a13ffb8097263459fc71f001ffc2/internal/vusim/equiv_test.go#L34-L119), blob `b2ef53a1fabb4ba77a258811d9bf702fd2a340ef`, compares 12 seeded initializations, skips missing input and incomplete runs, compares captured kick address/full memory or final memory when no kicks. It does not compare complete register/flag state; a skipped seed must not count as an exact match. The simulator supports a different scheduler-oriented contract, not complete VU hardware execution.

Disposition: existing primary dependencies, arithmetic/flag and RNG queries already represent the relevant architectural projections. No change justified based on these source differences. Next isolated actual simulator fixtures on independently authored VSM with explicit full observation/completion scope; no peer execution in this source review.
