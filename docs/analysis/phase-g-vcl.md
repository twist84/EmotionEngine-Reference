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
