# Phase L — Executable peer discriminators

Authorised continuation 2026-12-08 after [Phase K acceptance](../validation/phase-k-acceptance.md). Target discriminating guest MIPS/PS2 observations, not host backends. No mandatory new dependencies, physical hardware or proprietary inputs.

## L1.1 — Exact hpsx64 INTC expression isolation

Reuse the verified v0500 archive and [qualified source screen](phase-k-guest-evidence.md#qualified-hpsx64-screen-result). Optional workflow verifies the archive and selected INTC source SHA-256, isolates exact statements at lines 228, 245, 268, 274 and 299, and compiles them unmodified in a deliberately narrow original adapter. Reject unsupported register/operand grammar instead of substituting a guessed expression. Raw mask versus bit-index inputs remain distinct. The adapter uses supplied 32-bit register and operand storage, avoids signed-literal high-bit shift, compares clear/toggle against existing latch helpers and set against raw mask union. No call to the complete handler, branch preconditions, bus mask, full register layout, IRQ delivery or hardware timing is claimed. Only metadata, identities and output rows are retained; no upstream code in the repository or artifact. CI pending.

### L1.1 executable result

[fcb7a86](https://github.com/twist84/EmotionEngine-Reference/commit/fcb7a86d7ae60fc8fee8011b42876224b801a64d), [48054725928](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48054725928), job 147437171770, passed 1800/1800 comparisons. Artifact 16163534540 ZIP SHA-256 `ec8b0bd96777a2488552f4f5bd09b2166bbfc9df829986bca191f8594113541f`; downloaded digest/CRC checked; results JSONL SHA-256 `7c440d4f42a07030bd2bc51edb1dd9b5f330709118168ae81df3e1f66904c5cd`. Independently recomputed all 1800 unique coordinates, mask transforms and expected words; 360 per line, zero mismatches. All five operands are direct raw masks, not indices. Lines 228/245 take Data; lines 268/274/299 take Interrupt. Register member is Value in each. The two set statement hashes coincide after comment removal. This confirms raw leaf operations with the supplied widths, not the entire peer handler or calling convention.

## L1.2 — Exact pending condition and ordered latch composition

Attempt to isolate the exact one-line condition at line 327, requiring the same qualified status and mask Value operands connected by bitwise AND. No stream-output expression is used. Refuse any other grammar rather than inferring a predicate. Execute 360 pending checks and 600 explicitly ordered five-statement sequences (3000 steps) with the existing original latch helpers. The caller orders statements, not upstream control flow or interrupt delivery. Optional CI pending.

### L1.2 executable result

[8e72796](https://github.com/twist84/EmotionEngine-Reference/commit/8e727962429d04544f2a26374eaf5a451612410f), [48055081710](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48055081710), job 147438423089, passed 1800 repeated leaf comparisons, 360 pending checks and 3000 ordered steps in 600 sequences. Artifact 16165825087 (44757 bytes), ZIP SHA-256 `adadca88459456db3bbef85132b3dc40d2c650ce5e1a7f080e0108a990bc82d6`; independently verified digest and CRC. Results JSONL SHA-256 `3192ebbe3656d1b805133d5ff3225430f95491c2c814fbae75a67b9ba234bbb0`. Recomputed all results, all pending coordinates and ordered state continuity; no differences. Exact line 327 condition matched the two qualified register Value operands and bitwise AND, condition SHA-256 `cf3e3a70904622cc6749b754bf68d2a1fd9562fb998dfe3f5c254a28485d2f10`. This strengthens the earlier lexical observation without executing actual IRQ delivery or whole-handler branch paths. All five expression operands remain raw masks. No native reference implementation changed.

Integrated reference 48054726072 at fcb7a86 passed; final adapter revision integrated 48055081930 passed. Existing Phase K native/sanitizer baseline remains valid for unchanged native implementation. L1 scoped accepted for INTC leaves and predicate; deeper actual hpsx64 handlers, COP0 and VU comparisons remain residual. Next L2 prioritize exact I6-D1 FTOI/MUL and I6-D2 ADDU witness coordinates rather than broad duplicate historical checks; preserve all unresolved physical results.

## L2.1 — Targeted I6-D2 ADDU zero-source witnesses

Preserve the two original exact encoded witnesses (ordinals 37 and 39, 00021821) from [I6.3](phase-i-peer-execution.md#i6-d2--qemu-addu-zero-source-shortcut). Extend the existing pinned QEMU Linux-user fixture script without changing the workflow/cache key: 330 new combinations across ADDU, SUBU and DADDU, eleven register layouts (encoded zero on either side, value-zero nonzero register, aliased destination, discarded destination, both encoded zero) and ten low64 values. Each mode must complete with exact output extent; numerical differences remain observations, not hardware defects. Keep raw ELF/stdout and exact coordinates in a separate report; auto/explicit modes are one lineage. CI pending.

## L2.2 — Targeted I6-D1 VU conversion and multiply witnesses

Reuse unchanged pinned Play! adapter and ten-pair flag capture. Preserve all 108 original discrepant programs from [I6.2/I6.4](phase-i-peer-execution.md), then add 240 conversion cases (four widths, five raw words around positive/negative fixed-point saturation, three lane masks, distinct/aliased destination) and 144 multiply cases (four magnitude pairs, four sign combinations, three masks, three destination layouts). Separate 492-program report contains exact raw operands, upper word, all VF words and guest FMAND/FSAND/FCGET observations. Independent exact-rational VF projection gates native result; complete peer termination required but differences remain report-only. No precision model changes or physical claims. Optional CI pending.

## L2.3 — Exact PCSX2 TLBP and register-layout comparison

Source inspection: pinned PCSX2 ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880 [COP0.cpp lines 457–486](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/COP0.cpp#L457-L486), blob d68512beeccb8c3d6423a0ec85ca13938c82cdad, and [R5900.h lines 167–229](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/R5900.h#L167-L229), blob b3aa90d2da04254d8760fba96e85d94354eef38c. The probe-local bitfield declaration and stored EntryHi bitfield declaration have different ordering in this exact source; VPN2 helper returns shifted coordinates. Do not infer runtime behavior from that screen alone. Isolate the exact source body AND exact upstream types together; verify host layout, initialize full 48-entry table and execute original body against independent ordinary-probe reference. 4032 ordinary controls (seven masks, three bases, three slots, four G pairs, two permission shapes, two ASIDs, four query offsets, including repeated normalized queries); 24 scratchpad observations with no primary probe expectation. Compare known Index bits only. No actual full emulator dispatch, COP0 usability, TLB storage write, timing or architectural verdict. No source redistributed. Optional gate pending.

## L2 executable results

### L2.1 — Exact scalar witnesses and additional SUBU coordinates

[04ab989](https://github.com/twist84/EmotionEngine-Reference/commit/04ab98950bb1cf17b0e91aca626308e01118e711), [48056185203](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48056185203), both execution and multi-oracle comparison passed. Verified warm exact executable cache, binary SHA-256 e5648b27fc56e1f50b86584a0a6e9b94d5a5a10fe37d61bb282b80e02c602f2b. Downloaded artifact 16166275624, ZIP SHA-256 `73ed77159c6f138b3a93af6d7263312bd8b4d7386763c8f53adcc51bd15b5618`; report SHA-256 `cf54b00637a62314ee62549fb0c504953abeee12ae96f70c27835bcab99d783c`. Verified CRC, both embedded revisions, ELF and stdout digests, actual encoded instruction and loaded operands for each case; independently recalculated the low64 mathematical expectation and match flags for all 332 rows per mode. Auto and explicit raw streams byte-identical, SHA-256 ca35f3b6b9a17f2d3d4744455fdfd9382e03a73aab2d79863badaacda2076235.

| Operation | Cases per mode | Different |
| --- | ---: | ---: |
| ADDU | 112 | 22 |
| SUBU | 110 | 10 |
| DADDU | 110 | 0 |

Both original ADDU witnesses reproduce; 20 additional differences across both zero-source orientations and distinct/aliased writable destination. All ten SUBU differences use encoded zero on the right, five per distinct/aliased writable destination. Value-zero nonzero-register, discarded-destination and both-zero controls agree. New witness ordinal 125: SUBU word 00401823, R1=0000000000000000, R2=0000000080000000, R3=abcdef1234567890, expected ffffffff80000000, peer 0000000080000000. Pinned [translate.c lines 4169–4182](https://github.com/frno7/qemu/blob/5f48e76da75409ac7aa23716c8a626d8f40539ef/target/mips/translate.c#L4169-L4182) (existing blob 25b595a17ddcd250e7be3f758c42b2dcfda691bb) confirms move shortcut on encoded rt=0 without the extension used for subtraction and negation. Same lineage/mode evidence, no full128 or physical result.

### L2.2 — Exact VU witness and threshold observations

[48056185272](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48056185272) at 04ab989 passed upstream smoke and all capture gates. Artifact 16165971799 ZIP SHA-256 `f62fd37ddd7b3af9dff0d059c66a1b75906746334b02cb018b37a82fad9ca911`, targeted report SHA-256 `398b93eba482851aa4df3958de356370cb21ae9be4c3a03dfc0996cd6f5b8318`. Verified CRC/digest, exact reference/peer revisions, fixture hash, all 492 input rows and 19-word output rows in each stream, independently recomputed difference field indices. All 108 retained cases match exact original ordinal/input and both raw ten-pair flag outputs in the rerun corpus. Targeted native stdout SHA-256 a0307936189e1a7e81409bf23b74f7ae0302bad12d52b605be47a9a8d32d89f6; peer 0c957bf48af9af72804e98a04b3b0b2837f4fbf09ef7e1645e73129aaab4f463. Native exact-rational VF gate passed in workflow; local archive check is not independent execution.

| Group | Programs | Differing programs | VF word differences | Raw flag differences |
| --- | ---: | ---: | ---: | ---: |
| Original FTOI (four widths) | 96 | 96 | 96 | 0 |
| Original MUL | 12 | 12 | 16 | 24 |
| New FTOI (each width) | 60 | 18 | 42 | 0 |
| New MUL | 144 | 108 | 252 | 72 |
| Total (all four new FTOI widths) | 492 | 288 | 532 | 96 |

FTOI positive threshold and two adjacent greater raw words differ for every width and mask/layout combination; tested negative thresholds and below-threshold positives agree. Example FTOI0 4effffff -> 7fffff80 in both, 4f000000 -> reference 7fffffff, peer 80000000, cf000000 -> 80000000 in both. New MUL witness ordinal 456, upper 010208ea, VF1 lanes 7fffffff, VF2 lanes 40000000, VF3 initial 3f123456/bf234567/12345678/87654321: VF3.x reference 7fffffff, peer 7f7fffff; FMAND 8000 vs 0, FSAND 0208 vs 0, other fields equal. Flag overflow differences remain outside prior supported Z/S projection. This does not resolve physical saturation or precision.

### L2.3 — Isolated TLBP executable result

[f568d9a](https://github.com/twist84/EmotionEngine-Reference/commit/f568d9a77cf85d889fbcfa29f2ed320d22277fde), [48056583661](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48056583661) passed source hash, exact extraction, strict compile and upstream type-layout controls. Artifact 16165057956 ZIP SHA-256 `67af52fc359c771bd6af3a2854b7dd68a85b4ef72fb78160ea81d2221aa3ebef`, results JSONL SHA-256 `6a3d1a4d1a792e036bdf6728ec2496e050fd057779b1f4b58e822bb44e66cece`. Verified CRC/digest and exact reference revision. GCC 15.2 little-endian host, exact upstream type definitions and body; adapter supplies CP0 register storage and full TLB array. Recorded executable SHA-256 a20c2644e06ca0abeea7a95ddb9820dc886fe3dc64ff45e06af86814da711dd2. Independently recomputed all ordinary reference hit/miss known bits and actual peer field-expression results from raw inputs; no report inconsistency.

| Entry base | Ordinary cases | Reference hits | Missed hits | False hits |
| --- | ---: | ---: | ---: | ---: |
| 00000000 | 1344 | 600 | 516 | 48 |
| 02000000 | 1344 | 600 | 600 | 0 |
| 40000000 | 1344 | 600 | 600 | 0 |
| Total | 4032 | 1800 | 1716 | 48 |

2268/4032 agree in the tested host adapter; 1764 differences. The exact pinned probe's local VPN2 reads low 19 raw bits and local ASID reads upper 8, while stored EntryHi and shifted VPN2 helper use different coordinate representations. Case 0: slot 0, mask 0, EntryHi/query 00000012, Lo0/Lo1=18, reference hit 0, peer miss 80000000. Case 1779: slot 0, MASK=63, EntryHi=00000012, Lo0/Lo1=19, query 00080012, reference miss, peer hit 0. These are raw field/isolated handler observations, not full emulator CPU dispatch evidence; no general statement about current PCSX2, recompilers, or other compiler bitfield layout. All 24 scratchpad observations return miss; no primary expected scratchpad probe result, so do not count those as matches or differences. No native semantics change or external issue.

Integrated gates [48056185201](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48056185201) and [48056583697](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48056583697) passed 151/151, 816/816 historical, both package consumers. No new native library code, Windows or physical execution. L2 scoped accepted as targeted comparison evidence, not closure of the architectural discrepancies.


## L3.1 — Exact single-title ERX prelinker relocation methods

Pinned [erx_prelink.py](https://github.com/idiazraz/ufe3-recomp/blob/88d0e29cf0272bffe5d0e849a9c6937e44d40c68/erx/erx_prelink.py), blob 3a53030a3e282ecfe145231eb500ee50e4a36629, methods at lines 133–205; original helpers and constants are compiled from unmodified AST nodes at runtime. Adapter supplies only synthetic image bytes, raw relocation section records, explicit additive base and counters. Matrix: single, forward and backward chains, ADDIU/ORI low words, five bases and five addends, two low sites per group (150 cases), plus disjoint groups (one). Eleven additional duplicate, missing, mismatched-symbol, unaligned and malformed-extent observations are deliberately unjudged. The independent candidate projects the immutable chain and additive low fields according to the existing SRXGEN source-derived model; it is not a new execution of SRXGEN or the native C++ helper. Preserve all raw bytes, differences, anomalies, exceptions, exact source and adapter identities. Peer execution and artifact verification pending. Not a complete prelink, runtime loader, architectural verdict or claim of universal ERX semantics.

### L3.1 first executable result

[bb882e0](https://github.com/twist84/EmotionEngine-Reference/commit/bb882e0f72e9a72a718d6a0c590dccf628d194ff), [48064164431](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48064164431) passed isolated method execution. Actual AST coordinates: u32 43–44, su16 47–48, _apply_relocs 133–185, _patch_hl 187–207. Source SHA-256 4e3c99885f48a3e1972b9e1e629c53e00f314935d14e9a20a5839187282507ce; adapter SHA-256 373b3809e065997dda0ac268412c29a7258ea232e3694a2beff09e6bec0a9913. Artifact 16168768966, ZIP SHA-256 f3a2c6ba9cdef183d95e6641bd72451d3d4d90f629c6a1da66181efb461ed9a3, report SHA-256 85727d15c65e9f5707150be9aa66b173aa03b75ecff51978190748b2d04bba05. Downloaded CRC/digest verified, all 162 ordinals checked, exact 150-case matrix and all 151 candidate projections/difference indices independently recalculated. Independently reproduced final peer words for all 150 single-group cases from the observed first-high/last-low rule, with exact relocation counts and no anomalies in these cases.

| Fixture | Compared | Different cases | Different words |
| --- | ---: | ---: | ---: |
| Single high | 50 | 0 | 0 |
| Forward chain | 50 | 50 | 76 |
| Backward chain | 50 | 50 | 78 |
| Disjoint groups | 1 | 0 | 0 |
| Total | 151 | 100 | 154 |

The prelinker patches only the first high coordinate when it handles each associated low, leaving other chain link words unchanged. The candidate projects all chain highs. Some untouched links happen to equal the projected immediate, so raw differences are fewer than the number of omitted sites. All matrix fixtures finish with a signed ADDIU low, including those whose first low is ORI: final-state agreement of single highs does not establish ORI intermediate or ORI-last agreement. Test these independently in a follow-up. No actual SRXGEN execution or native helper execution in this batch; prior J7.4 converter execution is separate.

Eleven unjudged observations retain exact input/output, exception and anomaly details: duplicate high/low, missing low, missing ADDEND, orphan low, different raw symbol, unaligned low, partial record tail, out-of-image high, partial low and truncated relocation extent. Duplicate and unaligned cases changed image bytes without anomaly; missing low and orphan low left bytes unchanged (orphan logged); missing ADDEND fell back to ordinary HI with anomalies; raw symbol mismatch logged but still processed; trailing byte ignored. Out-of-image high and partial low raised four-byte unpack errors; truncated record extent raised eight-byte unpack error. These are bounded prelinker method outcomes, not module acceptance or actual loader policy. Existing reference refusals and EE-009 remain unchanged. Integrated Linux 48064164362 passed.

### L3.1 — Exact SRXGEN fixed-location handler and LO16 order controls

Use the exact pinned PS2SDK [srxgen.c](https://github.com/ps2dev/ps2sdk/blob/50896537637a35f7df44585803bbbc5026e65b23/tools/srxfixup/src/srxgen.c) blob 8bb6fa04740ad1f08a864d61b2a65ad8686649d1 and srxfixup_internal.h blob 90f05bc43f90b1d405fad21132b13e50dd9cd3b0. Isolate the complete unedited fixlocation_an_rel definition using the real upstream declarations; provide original aligned word storage and explicitly constructed relocation/section structs, no actual ELF loader. Build C11 GCC with -fno-strict-aliasing, retain compiler identity and raw output. Backward-link extraction depends on the pinned host compiler's signed shift behaviour; not a portable C arithmetic or hardware claim. Only valid disjoint bounded fixtures execute in C; malformed peer-only cases are not passed to the unchecked native body. Replay 151 original valid inputs, add 100 single-high controls across one signed low, one ORI low, signed then ORI, ORI then signed, five bases and five addends. Compare each raw image to the independently calculated candidate and rerun the original ERX methods on identical bytes. Preserve discrepancy observations rather than fail on numerical disagreement. Optional CI pending; no upstream code published in artifacts.

### L3.1 — SRXGEN/ERX executable result and disposition

[49da145](https://github.com/twist84/EmotionEngine-Reference/commit/49da145ccc9959e6b867606ca445f70d903c569a), [48064942213](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48064942213) passed. Verified artifact 16169103968 ZIP SHA-256 aa46c71e3b916dc9e9a24e0f2e7d067be97ed91a690964cdd05d555355d66c61, SRXGEN report SHA-256 a8c21a5e2f38300e274f0e20b0643aff91df75739454f67cc3802c6cbef9bee2. Downloaded CRC and digest verified, both reports present; all 162 previous raw rows byte-value identical and 151 valid replay rows agree with original observations. All 251 ordinals, original links, raw relocation order, independent candidate and ERX final-word projection, output extents and both difference-index lists independently checked. No anomalies or exceptions in valid matrix.

Exact SRXGEN body lines 374–502, SHA-256 4daf8f13b09ba1383ba4e2640d814a93acf72f9ff236003e15b4a245a8f9d628; source SHA-256 7f4115a6ed3a25875cac51a6c85d9b96a430ebc50372836afeedacaa7f4a3d7b, upstream header 56aef298850b77ec4a6d8f310935531579471f05f9c4817d88f96dc6078fcdb4. GCC 15.2.0, C11 -Wall -Wextra -Werror -fno-strict-aliasing -O2 (report flags slice omits -O2; actual adapter command includes it). Binary SHA-256 65a9be7b6d3b6ae45316e62e0b28283cdcfcd5d5779c9717eba8cd1c24ff47cd. Python adapter ee345f10247e696393309953f2d8af012e84bfbedf730e4c29011288a0aa469b; C adapter 8b221fbdb9cb137b966d9e9e7f0fb69dbf9925f5a39a98a28a12a12fcd313aaa.

| Coordinates | Cases | SRXGEN differing | ERX differing |
| --- | ---: | ---: | ---: |
| Replayed valid inputs | 151 | 0 | 100 |
| Signed low only | 25 | 0 | 0 |
| ORI low only | 25 | 0 | 15 |
| Signed then ORI | 25 | 0 | 15 |
| ORI then signed | 25 | 0 | 0 |
| Total | 251 | 0 | 130 |

All 30 new differing cases differ at one high word only; low words agree. Final high in the title-specific prelinker depends on the last associated low opcode when the relocated low half has bit 15 set; SRXGEN uses one carry-adjusted high and additive low fields independent of opcode in these fixtures. The isolated SRXGEN implementation therefore corroborates the existing mathematical chain candidate over this bounded domain, including negative links and disjoint groups. The original 151 coordinates are a replay, not 151 additional independent fixture inputs. Negative-link signed shift and aliasing constraints remain compiler-specific. No real module placement, complete ELF processing, actual runtime loading, hardware result or malformed C handler execution. EE-009 remains open: public converter execution does not establish a Sony runtime loader contract. L3.1 scoped accepted; next L3.2. Integrated 48064942088 pending at checkpoint.

## L3.2 — Exact PCSX2 DMAC and GIF boundaries

Use pinned ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880 [Dmac.cpp lines 539–540](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Dmac.cpp#L539-L540), [R5900.cpp lines 351–357 and 478–495](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/R5900.cpp#L478-L495), [Gif_Unit.h lines 858–881](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Gif_Unit.h#L858-L881); verify source blobs and preserve extracted coordinate digests. Execute exact unedited write leaves, cpuIntsEnabled and cpuTestDMACInts with original adapter supplying raw halfword registers, independently decoded COP0 fields and recording event callback/IOP budget. This is isolated scheduling eligibility, not actual IRQ delivery, full MMIO dispatch or upstream bitfield layout. 1296 write pairs compare raw legacy and documented fields; 8192 contexts cover every raw cause bit, status/mask presence, 32 gates and four IOP/event contexts. Reserved-bit differences remain distinct from documented primary cause semantics. Seven exact GIF admission functions operate on named synthetic path states and flags (1024 cases); expected is independent source-predicate projection, not a packet scheduler. DIRECT versus DIRECTHL during intermittent IMAGE, path masks, PSE/DIR/SIGNAL, and continuation of active PATH3 are retained. No actual transfer, packet parsing, GS effects or physical timing. CI pending; no upstream code in evidence archive.

### L3.2 first executable result

[d674ee6](https://github.com/twist84/EmotionEngine-Reference/commit/d674ee6c4138a64f9f28222349df57a733265f27), [48065872953](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48065872953), exact expressions and handler compiled/executed. Artifact 16170606433 ZIP SHA-256 28c2f61487fec5cbbd237293eba0bffa81399b143a933d83c1162a10eab1b207; raw results SHA-256 abaadb0d805bb5e835ffb86a17c22af502fc7874cba20b10667db0967f0f0733. Verified downloaded CRC/digest, all 10512 unique coordinates, raw results and independent arithmetic/predicate projections. GCC 15.2.0 binary a5df6990cec6761837494046efe061c8f57ece617dd0004f8740316190ea702f. Four source blobs, hashes and exact extracted line hashes in coordinates.json. All 1296 raw writes match legacy full-halfword W1C/toggle and documented-field projection. All 8192 raw scheduler callback and IOP budget outcomes match independent source expectation; 12 differ from the primary cause eligibility projection, exclusively synthetic paired reserved bits 10, 11 and 12 (four contexts each). No difference for documented causes including unmasked bus error. Reserved bits supplied artificially, no claim that actual MMIO can raise these bits or cause a hardware interrupt. All 1024 named GIF states (7168 Boolean observations) match independent predicate projection; four states admit DIRECT but not DIRECTHL during eligible intermittent IMAGE, and 12 active PATH3 cases allow continuation despite a positive idle/wait masking predicate. Not complete packet admission, scheduling or hardware arbitration. Integrated 48065873048 pending at inspection.

### L3.2 — Exact VIF DIRECT/DIRECTHL retirement handler

Add exact pinned [Vif_Codes.cpp lines 13–21 and 141–185](https://github.com/PCSX2/pcsx2/blob/ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880/pcsx2/Vif_Codes.cpp#L141-L185), blob 6f71cb33f477197ebb5869465910178b621adf64. Compile original macros and VIF1-only template, with explicit synthetic tag/command state, named timing-break value, stubbed VifStallEnable and GIF transfer callback returning a bounded accepted byte count. Sweep ten initialization cases including IMM=0, then all accepted word counts up to min(remaining,available), 5x5 remaining/available choices, both commands and stall-enable states. Record requested/accepted sizes, remaining tag words, return count, pass/cmd, VGW, timing break and warnings; test whether partial progress updates tag size despite zero return. No caller cursor, real FIFO, GIF transfer implementation, DMA completion, IRQ delivery, VIF0 behaviour or timing inference. Original fixture adapter only; no upstream code in artifacts. Optional CI pending.

### L3.2 — VIF executable result and disposition

[93939b3](https://github.com/twist84/EmotionEngine-Reference/commit/93939b3b41a4618b0a0e4392e0c19b034308ca88), [48066344920](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48066344920) passed. Downloaded artifact 16170840545 ZIP SHA-256 e9adf0fbb8cbc328fcda837ee9199575c07fcf51c6cd5a17dd0438a5f9353675, VIF raw output SHA-256 77a6afe39e45624d4466fe4a085e4dd5e7cf03b805c94fcb1767f919b087fd34; binary 84b5f887a2525699edbe68ecdd0b71c62f3dc73db65cd7b793d4ad333bdab50b, adapter 963f2b3ff9961be3c102a041d2cf97cabaf80adb4a88fbdcb7fa4a9c2b03b5dd. Vif_Codes.cpp source SHA-256 659e95720d49b7f047f499fa31770e522dccb610c2d595647231e1f28748396c. Exact coordinates and digests in archive. Independently verified CRC, digest, reference identity, all 10512 previous rows byte-identical and recalculated, all ten initialisation and 460 transfer fixture coordinates and each reported output independently recomputed. No unexpected results.

| Transfer outcome | Contexts |
| --- | ---: |
| Nonzero partial progress, zero return | 280 |
| Zero acceptance stall | 80 |
| Completed fragment, command not retired | 60 |
| Command retired | 40 |
| Total | 460 |

A partial accepted amount reduces tag.size even though the exact handler returns zero and sets VGW/timing break. A complete fragment only retires the command if remaining tag size becomes zero; zero IMM initializes 262144 words. DIRECT and DIRECTHL preserve distinct callback transfer identity. Supplied GIF return values are synthetic; no actual caller cursor advance, DMA completion, packet admission, VIF0 execution or IRQ delivery inference. L3.2 scoped accepted. Integrated 48065873048 and 48066344736, reference validation 48066344739 passed. See [L4 integrated acceptance](../validation/phase-l-acceptance.md).
