# Discrepancy and open-question ledger

These are evidence-backed source observations, not verified bugs in released tools or hardware. Keep each issue open until independently resolved.

| ID | Observation | Next verification |
| --- | --- | --- |
| EE-001 | PS2SDK VU code/data aperture labels are reversed relative to PCSX2 and our runtime | Primary manual or independent hardware read/write probe |
| EE-002 | IDA public ELF header omits Sony relocatable variants defined by PS2SDK | Test synthetic IRX/ERX variants in a supported IDA version |
| EE-003 | Original and forked IDA COP2 plugins extract VIADDI immediate without sign extension | EE-VU v6.0 pp.159/258 confirms signed Imm5; live IDA regression outstanding |
| EE-004 | Fork BC0 positive displacement truncates scaled offset to 16 bits | Synthetic branch cases across 0x3fff/0x4000 and negative boundaries |
| EE-005 | Fork branch-likely delay-slot analysis incomplete; CACHE displacement unfinished | Directed IDA regression with delay-slot flow and signed displacement |
| EE-006 | PCSX2 labels COP2 SPECIAL2 index 31 vclipw; IDA fork labels it vclip | Check preferred manual mnemonic and explicit W lane operand |
| EE-007 | Static VU plugin branch mapping unreliable across wrap and interleaved VIF commands | Synthetic MPG/DMA streams and micro-memory-coordinate CFG |
| EE-008 | Our EE ELF loader symbol parsing lacks complete bounds/stride validation | Synthetic malformed ELF corpus; fix in consumer separately |

Sources and exact revisions are in [source catalogue](sources.md), [COP2 audit](isa/cop2.md), [hardware overview](hardware/overview.md), [ELF audit](formats/elf.md) and [discovery](analysis/discovery.md).

A nomenclature discrepancy is not necessarily a semantic defect. No upstream issues have been opened.

## Additional findings

- **EE-009:** PS2SDK defines MHI16/ADDEND (250/251) and emits them for certain repeated-HI relocations. The pinned IOP loader only handles types 0/2/4/5/6. Determine whether generated IRX modules exercise these extensions and construct independent chain fixtures before adding support. See [ELF audit](formats/elf.md).
- **EE-010:** PCSX2 interpreter signed PMADDW/PMSUBW arithmetic differs from the modular 64-bit model in our tests. The latter matched all 64 existing recorded signed MAC tuples in this batch; the broader ten-instruction set matched 320/320. Neither result proves behaviour outside the recorded inputs. See [MMI audit](isa/mmi.md).

- **EE-011:** Generic V3 UNPACK in the pinned runtime leaves W zero, while PCSX2 models source-alignment-dependent W. Pinned ps2autotests unpack.cpp lines 9–34, 98–102, 118–129 and unpack.expected lines 13–17, 40–44 corroborate W=0 for ten padded single-vector cases across both units; they do not discriminate zero-padding from alignment-dependent lookahead. Determine exact V3-32/16/8 behavior for nonzero trailing data, source alignment, terminal vector, masking and fill cycles using independent console-recorded tests before changing the runtime. See [DMA/VIF/GIF audit](hardware/dma-vif-gif.md).

- **EE-012:** IPU PACK is defined by the peer command enum but has no handler in our pinned runtime; the default logs the unsupported command and returns completion. Retail applicability is unverified.
- **EE-013:** Pinned IPU CTRL accepts bits 16–29 (mask 0x3fff0000), whereas PCSX2's peer write mask is 0x47f30000 with separate reset handling. Verify reserved/read-only bits and reset behavior before changing either policy.
- **EE-014:** Selected PS2SDK GS packing macros merit independent audit: SYNCHV exposes overlapping bit masks, DIMX masks entries to two bits, FMSK16 references G twice, and PMODE_EXT uses a mismatched parameter spelling. Record these as source findings, not verified hardware defects; excluded from generated layout observations.

- **EE-015:** Ghidra's DVP overlay reader models name/LMA/VMA records and maps overlays into VU1 apertures, but the loader invocation is disabled in the pinned revision (changelog v2.1.30 cites symbol-tree problems). Its text/data bases also merit comparison against EE-001. The historical assembler corroborates the record layout, not runtime mapping. Keep shadow-section bytes, linked LMA and VU destination separate. See [DVP comparison](formats/elf.md#dvp-overlay-payload-historical-emitter-and-reader-comparison).

- **EE-016:** The vutrace v3 writer emits four-byte memory patches at every aligned word through 0x3ffc; the pinned reader requires address < 0x4000 - 4, excluding that last word. The standalone format reader instead checks the complete four-byte range and tests acceptance at 0x3ffc and rejection at 0x3ffd. This is a source-observed format boundary discrepancy, not hardware evidence. See [CCC/vutrace audit](analysis/ccc-vutrace.md).

- **EE-017:** In the pinned Ghidra MMI macro table, PHMSDH at 0x70000549 matches the reference's PHMSBH (MMI2 selector 21), with identical selector mask. EE-ISA v6.0 p.211 independently confirms PHMSBH at the same selector; naming correction justified, execution semantics not tested. See [Ghidra comparison](analysis/ghidra-reloaded.md#scoped-mmi-sleigh-comparison).

- **EE-018:** Ghidra COP0 line 104 labels the true-likely selector 0x41030000 BC0FL; the reference identifies BC0TL. Four VMINIBC broadcast observations use a different spelling from the VMINI lane names. No selector is missing. EE-ISA v6.0 p.293 confirms BC0TL; VMINI spelling remains open. See [COP comparison](analysis/ghidra-reloaded.md#cop0-cop1-and-cop2-selector-comparison).
- **EE-019:** The pinned Ghidra TLBR derives PageMask from the EntryLo1 helper (cop0.sinc lines 233–237). Correction: reinspection of cop2.sinc shows BC2FL/BC2TL test the condition before their delay-slot declaration; the earlier claim of reversed order was incorrect and is withdrawn. EE-ISA v6.0 p.338 confirms independent PageMask and EntryLo1 fields. This does not independently verify compiled SLEIGH semantics.

- **EE-020:** Ghidra's unaligned pair pre-analysis uses mnemonic prefix and absolute displacement difference, without explicitly testing complementary sides or directional offsets; intervening clobbers are not comprehensively checked. Our static candidate model requires opposite sides and directional little-endian offsets, matching registers and NOP-only gaps. It does not fuse accesses or establish safety across control-flow boundaries.

- **EE-021:** Eight Ghidra MMIO labels are absent from the current reference inventory (two VIF, four DMA TADR, two MCH). The peer also declares VIF FIFO storage as eight bytes, unlike its sixteen-byte GIF/IPU FIFO labels. Preserve as review candidates; label sizes are not validated hardware access widths. See [MMIO comparison](analysis/ghidra-reloaded.md#mmio-address-comparison).

  **EE-021 follow-up:** Restored VIF1_BASE from the existing SDK source;
  remaining seven labels and the FIFO width observation retain scoped
  review dispositions. See the [MMIO resolution](analysis/ghidra-reloaded.md#follow-up-mmio-resolution).

- **EE-022:** Ghidra COP0 slots 23/24 use BadPAddr/Debug while PCSX2's generic storage union uses Debug/DEPC; PS2Tek names match Ghidra. Ghidra's VF aliases are ordered w,y,z,x and ACC w,z,y,x in its storage, while PCSX2's vector union uses x,y,z,w. EE-CORE v6.0 pp.79–80 confirms BadPAddr and multiplexed breakpoint register 24. Distinguish storage, architectural names and semantics. COP2 slots 19/24 runtime readback must not be conflated with PCSX2 dependency flags. See [register comparison](analysis/ghidra-reloaded.md#cop0-and-vu-register-storage-comparison).

## Local reproduction reports

See [report index](reports/README.md). The Ghidra selector and register
reports retain separate dispositions for EE-017/018/019/022; source
reinspection does not establish a released-tool or hardware result.

Additional local packets cover EE-020, EE-016 and EE-002, with original
synthetic fixture generation and separate native verification. Other
ledger entries remain individually open until justified verification.

## Primary specification internal discrepancies

- **EE-023:** EE-CORE v6.0 p.94 Table 4-3 lists debug EXC2=4, while the Cause layout p.75 and detailed debug entry p.98 give 3. Retain both observations; 3 is the corroborated manual interpretation, not a new hardware result. No level-2 cause write API yet.
- **EE-024:** EE-CORE v6.0 p.109 trap operation paragraph gives ExcCode=12, but its heading table, p.75 Cause layout and p.94 Table 4-3 give 13; p.110 assigns 12 to overflow. Existing level-1 source inventory retains 13 for trap. Hardware confirmation remains independent.

- **EE-025:** EE-ISA v6.0 p.351 C.LE.S prose omits equality, while its mathematical description and operation explicitly include equality. The pinned ps2autotests comparison output also includes true equal cases. Use inclusive comparison; retain the prose discrepancy as documentation evidence, not a hardware fault.

- **EE-026:** EE-CORE v6.0 p.121 address-translation prose reverses the G-bit condition for ASID comparison. The detailed G/ASID description on p.120, flow chart on p.122, register description on p.65 and field description on p.124 agree that a global entry bypasses ASID comparison. The scoped ordinary TLB query follows the corroborated interpretation. No new hardware observation.

- **EE-027:** EE-CORE v6.0 p.150 section 7.2.4 prints a counter-exception expression with ERL asserted. Sections 4.1.3 (p.92), 7.2.1 (p.146), and 7.2.6 (p.151) explicitly inhibit counter execution/recognition during level-2 handling. Use ERL clear for pending recognition; retain the contradictory expression as evidence, not a new hardware result.

- **EE-028:** EE-ISA v6.0 p.376 specifies negative zero for SQRT(-0); pinned ps2autotests sqrt.expected records positive zero for both explicit and symbolic negative zero. The new numerical candidate follows the historical result; retain the primary specification separately. Additionally p.163 of EE-CORE and p.375 of EE-ISA differ on zero-over-zero RSQRT flag description, so no RSQRT flag oracle is introduced in this batch.

- **EE-029:** Pinned sqrt.expected records one-ULP differences relative to different RSQRT mathematical candidates. Rounded SQRT then truncated quotient gives 21/22 explicit matches but predicts 0x3e4ccccc for 1/sqrt(25) rather than recorded 0x3e4ccccd. Combined nearest-even instead misses four maximum-magnitude cases. Keep both the limited candidate and known mismatch; no proof of the FDIV algorithm or general rounding.

- **VU numerical residual:** Outer-product staging and FDIV candidate reuse the independent mathematical FMAC/root/quotient primitives. The manual permits multiplication error and does not establish internal rounding; the existing COP1 RSQRT discrepancy must not be silently treated as VU evidence. VU signed-zero root/divisor behavior, hidden ACC precision and exact STATUS visibility still need independent raw-word probes. EFU production 208/208 evidence does not close these reference-model gaps.

- **EFU numerical residual:** EE-VU p.132's printed EATANxy reduced numerator uses y-1 despite the y/x operation and xz analogue on p.134. Reference uses y-x as an explicit algebraic interpretation. Manual coefficients and nominal latencies are not proof of arbitrary-input precision. The independently staged candidate does not reproduce the production model's asymmetric multiplication; actual 208-word comparison is still required. Out-of-domain projections are candidates only, not normative results.

The 208-word separate EFU candidate evaluation yielded 141 exact and 67 unequal words. For example, EATAN(0) candidate 0x34738000 vs recorded 0x33e60000, and EATAN(1) candidate 0x3f490fdb vs recorded 0x3f490fda. The production model at the pinned R5900 research baseline matches all 208; its primitive differences warrant independent investigation. See validation ledger for per-op counts and reproducible native comparison command. Not a hardware regression or a newly observed console result.

Source-observed EFU candidate separately matches 208/208 in an independently expressed integer evaluation, including the former 67 baseline differences. This is corroboration of the pinned model on the same historical corpus, not closure of general hardware precision. EEXP accumulation grouping remains empirical and exact hardware nanocode, FMAC flags/hidden ACC and arbitrary inputs remain open. Original mathematical model and differences preserved.

- **VU local execution scope:** EE-VU pp.191–192 SQD/SQI operation pseudo-code uses is rather than it in the update line; mnemonic, surrounding prose and examples consistently identify it. The local implementation uses it. JALR's pair-address units and alias read-before-write are supported by the historical VU0 branch fixture; out-of-range targets/links, aperture routing and undefined branch placement remain separate research.

- **IAND operand prose (EE-VU v6.0 p.161):** operation expression names VF[it], unlike the encoding's integer it field, mnemonic, description and example. Interpret the operand as VI[it] as already implemented. SQD/SQI is/it prose inconsistency is recorded above; no new hardware discrepancy asserted.

- **VSUBq operand prose (EE-VU v6.0 p.317):** description identifies VF[ft] as destination although ft is fixed zero and the diagram/mnemonic specify fd. Use fd, consistent with SUBq. This is a manual prose inconsistency, not hardware evidence.

- **VU numerical models (F2.14):** pinned TriAce sequence (unknownbrackets/ps2autotests 97469ffbed8631277b94e28d01dabd702aa97ef3, triace.cpp edcbcedfd796f81ca959e335eb89031ab6203643 and transcript 4ef03ce9c88899236afe9d57c3d75a9eb85f50ea) yields mathematical VF3.x 42546665 vs recorded 42546666; source-observed one-guard add yields exact 42546666. Both-platform CI 47685940324. R5900 model pin 5493a60a04d8483de0f90c64d47806e4b40bc755, src/runtime/ee_vu_fmac_fp.h blob ceed4f52fced752e43ede954398beb83e990d8e6 lines 17–62,85–152,155–184; src/runtime/ee_vu_scalar_fp.h blob 68a33c6b3c73e8b4300e0dfb5fb0d9ce88cf332c lines 92–101; ee_vu0.cpp lines 3474–3481. Source model distinguishes a saturated ACC word from explicit overflow history, and negative-zero SQRT/RSQRT invalid from mathematical zero classification. Independent candidate captures those differences without choosing a physical hidden ACC representation or flag timing. Actual silicon flags/precision need independent hardware evidence.

- **Hidden ACC discriminator (F2.14):** raw inputs 3f800001,3f7ffffe and ACC bf800000 give exact algebraic -2^-46 (a8800000), versus staged mathematical -2^-24 (b3800000). The source-observed rounded MAC result is reported separately. This is a synthetic discriminator suitable for future hardware measurement, not evidence that the physical ACC is fused, staged or represented by the software overflow latch. A separate deterministic raw-word comparison reports model differences; no tolerance or fitted correction.

- **Same-pair FSSET precedence:** direct rendered EE-VU v6.0 pp.40–41 and 157 rechecked on 2026-12-06. General priority excludes simultaneous upper effects on the flag being set, but FSSET specifically replaces only sticky bits and its flag table preserves current bits. The exact simultaneous FMAC current STATUS outcome is not fully resolved by those statements. Keep the existing bounded rejection; do not infer a complete STATUS/MAC suppression rule. FCSET replacement and separate MAC effects are distinguishable. FDIV retirement coincident with FSSET is a different event from same-pair upper/lower issue and remains separately unresolved.

## Subsequent Phase F findings

- **FDIV/FSSET S-stage coincidence (F2.15):** the public `vu_fdiv_fsset_coincident` query identifies an older pending Q result scheduled to retire with a queued FSSET. Adjacent events follow chronological ordering; exactly coincident events use the existing provisional Q-before-FSSET order. This preserves current D while clearing sticky D if FSSET writes zero; the opposite order would preserve sticky D. Neither synthetic result establishes silicon priority. Same-pair FMAC+FSSET is rejected by both the raw and public timed-value executor, including when the rejected issue would otherwise consume a stall.

- **VU debug and M controls (F2.16):** explicit FBRST snapshot and opt-in primary M=1 VU0 release semantics are separate from source-model observations. The latch records permission history until normal termination, not actual EE access time. D/T event records unit, byte resume PC and stop-cause mask; branch events become visible after the delay pair. Simultaneous enabled D/T, enabled debug with E/M or PATH1, debug within a pending delay, and E/XGKICK overlap remain rejected. Debug restart/force-break/reset, global IRQ delivery and physical stop/drain timing are not inferred.

- **VU control boundaries:** ordinary sequential PC and E-delay successor use nominal modulo byte coordinates, while wrapped branch/E starts and out-of-range executable targets are rejected. Static flow can still report wrapped candidate targets; no silicon boundary result inferred. E with locally pending/published PATH1 is rejected until explicit completion, not a hardware FLUSH timing model. Debug unit/cause/resume state must be consistent even during explicit elapsed advancement.

- **Internal reference MAX dispatch correction (F2.17):** the raw executor's final-character heuristic selected x broadcast for base MAX. Primary EE-VU v6 pp.93–95 distinguish MAX vector from MAXbc. Correct base selection and retain encoded distinct-lane fixture comparing MAX with MAXx. This is a reference implementation defect, not an upstream or physical discrepancy.

- **F3 device candidate boundaries:** GS nominal-order vs source-snapshot, VIF V3 zero-W vs peer lookahead, raw TTE high64 vs runtime zero-padded qword, GIF tag vs EOP switching, IPU prefix invalid-code vs padded lookup timing, and SIF reply correlation without universal ID echo remain distinct observations. See [F3 audit](hardware/f3-reference-acceptance.md) for minimal probes. None chooses physical hardware arbitration or asserts an active RPC identity.

- **COP0 BED polarity (F1):** EE-CORE v6.0 p.170 §9.2.1 describes BED=1 suppressing exception generation, while figures 9-3/9-4 pp.172–173 route BED=1 to exception generation. BPC trigger controls and condition flags are independent. `observe_cop0_breakpoint` returns no established exception decision by default; `prose_disable` and `diagram_enable` are explicit conflicting candidates. Probe both BED values, trigger bits, flags and actual level-2 entry on hardware, including precise instruction versus imprecise data-value cases.

- **COP1 ACC finite versus saturated maximum:** primary MADD/MSUB exponent tests do not uniquely identify an overflow history. Pinned PCSX2 recompiler iFPUd.cpp lines 641–695 describes distinct outcomes for identical raw maximum ACC words from different producers. Existing raw-max proxy remains a distinct candidate; opt-in explicit overflow-latch model reproduces source-described sequences with mathematical arithmetic. The source observations are not hardware traces; retain both and probe ACC-producing sequence, FCR writes and subsequent MADD/MSUB result/flags.

- **R3 external GPREL16 formula discrepancy:** MIPS ABI third edition p.4-19 Figure 4-11 prints external sign-extended A + S + GP. Historical EE BFD pinned 3d6b34a8 `bfd/elf32-mips.c` lines 1241–1298 uses subtraction for final relocation; pinned MCLinker gprel16 likewise subtracts GP. Independent arithmetic candidates retain both, with no default selection. Local-section GP0 term and modular signed-16 fit are separate. No physical evidence or automatic linker policy claim.

- **R3 PC16 model distinction:** printed ABI Fig.4-11 and historical EE BFD HOWTO shift 0 contrast with modern LLVM word-scaled PC16. Retain explicit scaled/unscaled models rather than assume historical objects use a particular convention. For R26 distinguish printed local P-region addend reconstruction from architectural P+4-region decoding at 256 MiB boundaries. No physical execution evidence or released linker regression claimed.

- **R1 ADDI primary diagram conflict:** EE-ISA v6.0 printed p.25 shows opcode zero in the ADDI diagram, while p.396 places ADDI at opcode 8. Preserve both observations. The independent fixed pattern uses the appendix and existing selector agreement; the contradictory diagram is not silently accepted. No hardware behavior inferred.

- **R1 ORI and SLTI/SLTIU description conflicts:** EE-ISA v6.0 p.95 describes a sign-extended immediate but its operation explicitly zero-extends it. Pages 107–108 encode RT and show RT in the instruction format but use RD in descriptions/operation; RD is not a separate encoded register. Retain these observations, no new execution semantics or hardware conclusions.

- **R1 MADD1 bank prose conflict:** EE-ISA v6.0 p.143 names HI0/LO0 in part of the description despite specifying HI1/LO1 in the symbolic description and operation bit slices. Encoding independently verified; no new execution or timing behavior inferred.

- **R1 memory manual conflicts:** EE-ISA p.79 LW restriction uses halfword terminology although the operation tests both low address bits as a field; p.116 SW prose says both bits nonzero, while operation tests field != 0. The independent address query follows the bit-level word-alignment checks. LWR p.82 operation tests byte=4 although byte is 0–3; prose specifies sign extension if bit 31 is loaded. Preserve discrepancy; no merge data or physical exception model introduced.

- **R1 PADDSW operation conflict:** EE-ISA v6.0 p.166 prints an impossible underflow interval (lower bound 0x100000000, upper bound 0x80000000). The stated signed 32-bit saturation endpoints remain a separate primary observation; no new numerical implementation or hardware conclusion follows from this encoding audit.

- **R1 PDIVBW remainder extension conflict:** EE-ISA v6.0 p.192 describes zero extension of the 16-bit remainder but the operation replicates its sign bit into the upper 16 bits of each HI word. Preserve both observations; no numerical implementation or hardware claim changed.

- **R1 PSUBSH/PSRLW description conflicts:** EE-ISA p.274 PSUBSH description indicates truncation, contrary to the signed saturation operation; p.269 PSRLW introductory description calls the shift arithmetic, contrary to the logical mnemonic and zero-fill operation. Encoding evidence is unaffected; no numerical behavior changed.

- **R1 TLBWR/SWC1 description conflicts:** EE-ISA v6.0 p.340 TLBWR description mentions Index while heading and operation use Random; p.379 SWC1 operation supplies LOAD to address translation despite writing memory. Preserve the observations without changing existing TLB or memory execution semantics.

- **R4 timer OVFF acknowledgement ambiguity (EE-HW p.36):** the overflow flag's clearing sentence names the equal flag. The primary-only write projection withholds flag results for writes touching OVFF; the existing source-observed same-flag W1C policy is available as an explicitly selected reconciliation candidate. No new hardware observation. INTC primary fields are limited to sources 0–14 (pp.28–31), whereas the existing source-observed helpers model all 32 bits; neither projection establishes behavior of writes to reserved fields.

- **R4 VIF documentation conflicts:** EE-HW p.87 summary restricts MSCALF to VIF1, p.116 table lists both VIF units. The primary query marks VIF0 MSCALF conflicting. MARK p.110 table says no stall, following prose describes stalling subsequent non-MARK commands; with i=1 the stall observation is withheld. MODE=3 is undefined on p.129, whereas the existing historical STMOD corpus includes mode 3 observations (retain separately). The p.89 introduction counts 11 UNPACK formats but lists 13; the 13 explicit entries are used. No new silicon result.

- **R4 VIF register description conflicts:** EE-HW p.138 VIF1_NUM diagram identifies bits 7:0 but DIRECT/DIRECTHL initialize from a 16-bit immediate. Retain diagram mask and width conflict, do not infer hardware readback. OFFSET p.133 names TOP while pp.105,135 specify TOPS; p.135 DBF sequence wording is ambiguous about pre/post toggle, while pp.99,143 support post-toggle alternate buffer selection. Explicit launch projection follows the latter for in-range sums only; no overflow wrapping or physical timing inferred.

- **R4 GIF zero-loop PRE discrepancy:** EE-HW p.151 excludes all GS output when NLOOP=0, except that EOP still identifies packet termination. The source-observed `plan_gif_batch` emits a primitive event for PACKED PRE before checking zero logical items. The primary `specified_gif_tag` suppresses that emission; existing candidate is unchanged; G2.2 adds opt-in primary PRE event planning, preserving legacy behavior. FLG=3 is designated disabled but has IMAGE-equivalent behavior in the same table; preserve both. No console proof.

- **R4 GS transfer evidence:** GS-HW pp.74–76 excludes four-bit downloads and constrains transfer start X/width for upload/local copies. The existing F3 logical transfer candidate describes raw payloads without these primary legality restrictions; preserve separate queries. GS-HW p.77 readback procedure says write zero to clear FINISH, while p.145 CSR field table describes write-one event enable. Keep acknowledgement requests separate from actual flag transitions; do not infer a complete FINISH handshake.

- **R4 GS FINISH flag conflict:** GS-HW p.95 assigns zero at FINISH completion, while pp.77,145 describe one as the observed generated event. Preserve the caller-supplied completion boundary independently and withhold the resulting flag. Second SIGNAL ID publication remains unknown in the scoped primary projection. No physical timing inferred.

- **R4 IPU primary CTRL (EE-013):** rendered EE-HW p.185 establishes writable configuration bits 0x07f30000 and independent RST bit 30. The primary mask including reset is 0x47f30000; this agrees with the pinned peer mask but does not establish reserved writes, reset ordering or actual readback. PACK is explicitly documented on p.198 (EE-012); production implementation remains unchanged.

- **R5 peer cancellation-underflow question:** PS2Float a5b2c0c8 main.cpp line 65, ADD 0a7ffff8 + 8a800001: peer expected 80000000, mathematical candidate 80000000, existing source-observed candidate 80200000 (retained raw exponent-zero fraction). Exact peer expectation, not an authenticated hardware outcome. Keep both models; direct physical result/MAC/STATUS and subsequent operand flush evidence needed. See [R5 numerical audit](validation/r5-numerical-audit.md).

- **G4 VCL scheduler memory assumptions:** pinned VCL sched.go lines 208–225 treats distinct symbolic base registers as independent and omits load-before-store ordering in its memory predicate. Equal effective qword values or source-observed wrap can alias despite those distinctions. Keep peer scheduling context separate; use conservative known-coordinate observations, not a blanket correctness or hardware claim. Nominal ILW ready time and Q/P interlock policy also differ from primary publication convention; see [G4 audit](analysis/phase-g-vcl.md).

- **G6 MWo3 placement and discovery boundary:** ps2kit mwo3.py reports header-inclusive loading but its introductory BSS formula omits the header term. Preserve both raw BSS words and candidate intervals; do not infer overlay identity from shared PT_LOAD reservations. Peer JAL seed calculation uses overlay-start upper bits; general R5900 J/JAL target uses PC+4 upper bits. See [G6.1 audit](analysis/phase-g-ps2kit.md).

- **G5 GS repeatability:** libgpu2 reports 143 varying and 60 stable differing words in six repeats on a DTL-T10000. Model matches one sampled value for 125/143 varying words. Distinguish exact sampled membership, stable disagreement and varying unseen output; do not choose a tolerance or infer a physical blend/AA mechanism from the report. See [G5.1 audit](analysis/phase-g-gs.md).

- **G6.2 MDEBUG FDR signedness/address association:** ps2kit reads ipdFirst signed/cpd unsigned; pinned historical BFD declares the reverse, CCC reads both unsigned. Retain raw 16-bit fields, refuse disputed high-bit count interpretation, validate table ranges. The reported file-relative PDR address and absolute SYMR value are separate candidates; preserve disagreement, no offset repair or inferred function ownership. See [G6.2 audit](analysis/phase-g-ps2kit.md).

- **G3/G6 MWo header words 0x18/0x1c:** pinned Decompedia reports static initializer bounds in a CodeWarrior 2.4 runtime header; ps2kit reports BSS start and repeated BSS start for MWo3. Both remain source interpretations; version-1 BSS labels are explicitly ps2kit-profile-specific, never universal format facts. Preserve raw words and add separate observations only. The shared MW linker comment does not uniquely identify the compiler. See [G3 audit](analysis/phase-g-mwcc.md). N1.3 updated web-recomp 36006f7 extends a captured window's declared code range toward the candidate constructor start under a narrow numeric predicate; corroborates initializer interpretation as source policy only. Six native regression controls preserve raw words and declared text/data bounds. No peer overlay execution or new universal field meaning. [N1.3 audit](analysis/phase-n-upstream-refresh.md#n13--executed-elf-comparison-and-overlay-profile-disposition).

- **G3.3 DWARF 1 short record interpretation:** pinned historical BFD treats DIE lengths under six as padding; CCC treats lengths under eight as padding. Preserve the ambiguity until primary format audit; do not assume an arbitrary short length represents a valid record or advance through unbounded data. See [G3 audit](analysis/phase-g-mwcc.md).

G3.3 reconciliation: DWARF 1.1.0 §4.3 explicitly sets the short-record threshold below eight, corroborating CCC rather than BFD. The primary prose also describes short zero runs; distinguish framed 4–7-byte records and final 1–7 zero bytes in the bounded reader, without guessing interior padding or asserting every producer conforms. See G3 audit.

- **G2.1 COP1 peer zero-divisor handling (EE-028/029):** pinned Play!, DobieStation, Iris and Reliquary host paths use host finite maximum instead of EE raw maximum. RSQRT zero sign is respectively FS xor FT, FS, FT and FT; Reliquary software uses FS and distinguishes zero-numerator invalid plus a negative-FT wrapper flag. These are source observations, not new console results. Preserve existing reference and manual/historical conflicts; directed cases in [G2 audit](analysis/phase-g-emulators.md).

- **G3.7 GAS short-loop erratum:** pinned modern binutils reports a workaround for short loops (up to six instructions including delay). Static shape query is not physical bug detection; CPU revision, dynamic conditions and actual assembly history are not inferred. See [G3.7 audit](analysis/phase-g-binutils.md).
- **G4.3 VCL simulator scope:** source-inspected MAC layout and zero-divisor handling differ from primary projection; simulator interlock and completion policies are not physical timing or complete execution observations. See [G4.3 audit](analysis/phase-g-vcl.md).

- **G3.8 DVP shadow fill:** the pinned assembler's shadow fragment fill byte is not assigned in the reviewed source path; ICO documents a patch and reported build-dependent uniform bytes. Shadow content is separate from the table-directed load payload. No inferred emitter identity or physical VU evidence. See [toolchain audit](analysis/phase-g-toolchains.md).

- **G2.2 GIF peer ordering:** Play! stops before the second SIGNAL qword; Reliquary queues it and increments its parser offset; neither proves DMA acceptance timing. DobieStation admits masked PATH3 qwords into a bounded FIFO and suppresses zero-loop PRE; Play! PRE policy differs. See [G2 audit](analysis/phase-g-emulators.md). No inferred complete arbitration or timing.

- **G5.3 GS publication and ordering:** paraLLEl-GS supports partial upload flush, host readback timeline and optional unsynced zeros; automatically flushes certain texture hazards and resolves copy WAW by dispatch order. These are renderer policies, not physical visibility or safe reorder evidence. Existing reference transfer candidates retained; new ordered storage dependencies distinguish exact and conservative block conflicts. See [G5 audit](analysis/phase-g-gs.md).

- **G2.3 DMA IRQ predicate differences:** primary unmasked BEIS and paired stall/MFIFO causes differ from inspected Play!, DobieStation and Iris pending-line predicates; Iris fixed callback delays and Reliquary zero-count/mode normalization are peer policies. No physical timing or full CPU delivery inference. See [G2 audit](analysis/phase-g-emulators.md).

- **G7.2 HardwareTests:** modified VCLIP destination encoding has the reported same low-six-bit judgment but is outside primary fixed fields; undefined VIF 0x12 ER1/no-wait is a reported finding, not newly observed; progressive FIELD report retracts SMODE2-only explanation and points to VFP parity; TEXA display merge report is distinct from texture sampling. No physical execution or new legality/timing rules inferred. See [G7 audit](analysis/phase-g-differential.md).

## Phase G disposition

[Phase G acceptance](validation/phase-g-acceptance.md#residual-evidence-disposition) groups the residuals above by the evidence required to reopen them. Scoped acceptance does not resolve the disputed physical mechanisms or confer execution legality; no residual is closed by peer agreement alone. Earlier corrections and withdrawals remain controlling.

## Phase H observations

- **H2.1 LLVM short-loop policy:** merged R5900 delay-slot filler counts machine instructions in a same-block branch and conservatively permits five preceding instructions (seven including branch and slot), whereas G3.7 observes at most six raw instruction words. Compiler policy and physical erratum shape remain distinct. See [LLVM audit](analysis/phase-h-llvm.md).

- **H3.2 Rabbitizer differential:** pinned actual run distinguishes mnemonic spellings, raw C1 rendering of SQRT.S, inherited generic MIPS recognition, aggregate lane/mode restrictions and generic MULTU/SYSCALL operand policy. VILWR/VI range and primary fixed fields do not establish complete contextual legality. VISWR source effect flags require targeted review. See [decoder audit](analysis/phase-h-decoders.md); no default model or peer correctness claim.

- **H3.3 Rabbitizer actual contextual/effect evidence:** 461 spelling/zero aliases separated from 20 SQRT.S raw-name rows. All eight peer-valid VSQRT words render raw .word, distinct from identity and validity. VILWR one-hot and PMFHL format outside subsets explain 42 native-only words; VISWR mask policy remains separately unresolved. Four VISWR descriptor loads and 64 missing VU macro memory directions; 11 MULTU encoded rd=0 metadata omissions, not physical zero writes. See [decoder audit](analysis/phase-h-decoders.md). No native legality or execution changes.

- **H2.2 LLVM later fork:** source-inspected single-float finite-operation gating, MMI shuffle lowering, optional VF ABI, schedule assertions, and conservative delay-slot handling differ in scope from merged soft-float support. Alignment policy and source-reported timing are not hardware proof. Local compiler lacks R5900 target; [LLVM audit](analysis/phase-h-llvm.md) records exact pin and object fixture requirements.

- **H3.4 selected Rabbitizer operands:** 12416/12416 numeric matches within reviewed fixed-field/VI subset, 128 canonical VSQRT rendered after policy override, 27 noncanonical transfer/VSQRT words still peer-invalid. VIADDI 24576 outside-VI words render full five-bit fields in peer versus native low-four-bit projection; no inferred execution alias/legality. [Decoder audit](analysis/phase-h-decoders.md).

- **H6-D1 Zmbor GIF comparator:** pinned queue comparator makes ordinary PATH2 precede PATH3 IMAGE, IMAGE precede PATH2 DIRECTHL, but ordinary DIRECT and DIRECTHL equivalent. If all three coexist it violates strict transitivity required by stable_sort. Source-inspected three-class witness, queue reachability and actual outcome unverified; no hardware winner or external report inferred. See [H6.2 audit](analysis/phase-h-device-runtime.md#h6-d1--gif-sort-ordering-precondition).

- **H7-D1 PS2RC incomplete result comparison:** pinned PoC-1 result comparison and pytest check compare slices without an exact total extent precondition; a pair of empty files with one declared result row yields no mismatch by source inspection. Actual runner read completeness may be independently enforced; no observed false pass or external submission. See [H7.4 audit](analysis/phase-h-evidence-coverage.md#h7-d1--equal-incomplete-result-blocks). Preserve missing/unknown/extent distinctions; no architecture change.

## Phase H disposition

[H8 acceptance](validation/phase-h-acceptance.md) retains the [H7.4 residual inventory](analysis/phase-h-evidence-coverage.md). H6-D1 and H7-D1 remain source-inspected comparator precondition findings, not observed runtime failures. Earlier corrections and withdrawals (including EE-019) remain controlling. No architectural question closed by CI, binary parity or peer agreement alone.

- **I3-D1 scanner nested trace interval grouping:** at the pinned source revision, previous-member end replaces running coverage end, and group end is the last entry end. Constructed nested interval witness in [I3.2 audit](analysis/phase-i-residual-research.md#i3-d1--nested-interval-trace-grouping). Inspected trace logging caller only; actual scanner overlap reachability and impact unverified, not a symbol-resolution failure or external submission.

- **I6-D1 Play! actual VF and flag differences:** pinned strict original VU1 captures reproduce 108 programs/112 VF words (FTOI saturation and MUL overflow). Guest flag reads reproduce 24 excluded raw overflow differences; 8640/8640 supported flag projections agree. See [I6.2 and I6.4 audit](analysis/phase-i-peer-execution.md). Actual peer observations, not established hardware errors; no model change.

- **I6-D2 QEMU ADDU zero-source shortcut:** pinned Linux-user R5900 automatic/explicit modes reproduce two distinct low64 differences for ADDU r3,r0,r2. Source zero-source path copies 64 bits rather than sign-extending 32-bit result. See [I6-D2 witnesses](analysis/phase-i-peer-execution.md#i6-d2--qemu-addu-zero-source-shortcut). Scoped peer discrepancy; no inferred physical behaviour, no external submission.

I6-D2 additional actual corroboration: pinned DobieStation direct interpreter agrees with native/math on all 480 low64-initialized overlap cases including both QEMU ADDU witnesses; no changes to reference semantics or hardware disposition. See [I6.6–7 audit](analysis/phase-i-peer-execution.md). QEMU auto/explicit remain one lineage.

I6-D2 additional Iris evidence: current pinned cached EE single-step agrees with native/math and DobieStation on all 480 common scalar cases, including both QEMU ADDU witnesses. Project lineage and execution modes retained separately; no physical inference or model change.

I6-D2 PCSX2 corroboration: pinned isolated original scalar handlers agree on both QEMU ADDU witnesses and all 480 common low64 cases. Final eight-stream grouping retains exactly the two QEMU-only disagreements, no lineage conflicts; no reference model change or hardware inference.

I8.1 historical integer review: broader pinned ps2autotests scalar/packed transcript rows corroborate the mathematical projections (816 scoped observations, offline comparison; native replay pending). No exact encoded QEMU witness or Play VU conversion/overflow hardware transcript inferred. New physical measurement is not an acceptance prerequisite; residuals remain open.

I8.2 [evidence reconciliation](analysis/phase-i-physical-evidence.md): retain I6-D1 conversion/overflow and I6-D2 exact ADDU witnesses, historical RSQRT and TriAce differences, raw excluded flags and unknown packed capability. No directly matched physical observation for the I6 discrepancies established; broader primary/historical/peer agreement cannot resolve their exact physical behavior. No new model change, and new physical measurement is explicitly nonblocking for Phase I acceptance.

- **I1.2 GS rendered corroboration:** [scoped acceptance](validation/phase-i1-acceptance.md) reproduces the FINISH conflicts above from actual diagrams/prose. TRXPOS p.133 buffer-width wrap wording and p.75 modulo-2048 coordinates are retained as distinct addressing concerns; do not infer physical stride wrapping. No implementation change or physical result.

## Phase I disposition

[Integrated scoped acceptance](validation/phase-i-acceptance.md) does not resolve the disputed architectural observations above. [Current residual ledger](analysis/phase-i-residual-ledger.md) records reopening criteria and evidence limitations. Retain the EE-019 withdrawal, I6-D1/I6-D2, FINISH conflict and H6-D1/H7-D1 source-only precondition findings. No new physical observation, external submission or architecture change inferred.

## Phase J — scoped additional implementation differences

See [J4/J5 exact source and raw executable audit](analysis/phase-j-emulator-arm64.md). Chonky clear-on-compare can assert overflow without natural wrap, and flag/zero-return behavior is enable-dependent in the isolated timer model (52 directed controls). Orbum exact scalar division bodies with a minimal resource adapter leave HI/LO unchanged on divisor zero and call bank-zero methods for DIV1/DIVU1 (324 controls, 180 differences from the explicitly labelled selected-bank/defined-zero comparison policy). These are bounded implementation observations, not new physical EE discrepancies; orbum real dispatch/accessors and hardware timer/zero-divisor semantics remain outside this evidence. No upstream report submitted.

### Additional Phase J assembler controls

[J7.2 raw assembler audit](analysis/phase-j-assembler.md): exact naken_asm accepts VF32 destination and emits a word with fd=0; both naken_asm and ps2build/dvp-as accept VI16 in IADDIU, emitting lower 0x10100001. Seven other malformed tool/input combinations reject. Ordinary VI documentation covers 0–15; noncanonical hardware outcome remains unknown. J7.3 SRX parser extent/link concerns were initially source-only; subsequent original malformed file execution is recorded below. Do not treat emitted bytes as architectural legality.

### Phase J capture and SRX reader observations

[J6.2](analysis/phase-j-replay.md): exact Bozo capture reader recovers a valid prefix without END by design; five malformed observation-only controls demonstrate acceptance of excess/reserved context mask bits, unknown external-call kind, unconsumed declared exit bytes and mismatched uncompressed size. These do not establish complete replay-driver acceptance. [J7.3](analysis/phase-j-assembler.md): exact SRX converter panics on three original tiny bad section/link/index fixtures; wrong machine rejects cleanly, no output emitted. No hardware claim or external submission.

### J7.5 explicit VU unit policy

[Unit comparison](analysis/phase-j-assembler.md): exact naken_asm VU0 mode rejects documented common XITOP and accepts documented VU1-only MFP and WAITP. Four VU0 rejections and three acceptances total; all 17 accepted instruction pairs match field expectations across unit modes. DVP unspecified-unit results do not establish VU0 legality. No physical execution or upstream submission.

### J3.6 — Loop read-window observation

[Compiled loop audit](analysis/phase-j-vu-scheduling.md): exact OpenVCL default and -L emit identical code with one extra prefetch beyond the processed elements in all four tested trip counts. Explicit generic-disable option removes the extra read. All modes match padded-memory value flow; strict read windows expose eight additional-read observations. This does not establish physical fault behaviour, timing or general compiler correctness.

### Phase J disposition

[Integrated scoped acceptance](validation/phase-j-acceptance.md) retains all preceding observations, including same-pair WAITQ/MULQ timing, strict extra-read windows, malformed capture/SRX/assembler policy, replay kind and completeness policies, orbum adapter limitations and actual overlay residency/CFG guard proof. No architectural discrepancy is closed by peer or compiler agreement. Phase I residuals and EE-019 withdrawal remain controlling. No further host-specific research or external report authorised.

### Phase K3 residuals

[Guest VU evidence audit](analysis/phase-k-guest-evidence.md#k32k33-executable-acceptance): 168 of 2160 isolated PCSX2 conditional branch controls discriminate the backed-up VI policy from a current-value-only model. This does not settle hardware behavior outside the documented conditional producer gap or arbitrary large-stall handling. Native common-T Q/P regression remains a modeled timing contract; same-pair WAITQ/MULQ hardware timing unresolved. Compiled-loop branches satisfy the scoped dynamic pair-gap observation; the single Oxide one-trip refusal is outside the declared minimum, not a compiler correctness defect. No upstream submission.

### Phase K4 boundaries

[Ordered device observations and acceptance](analysis/phase-k-guest-evidence.md#k42k43-executable-acceptance) keep documented unmasked DMAC bus error distinct from the observed ten-channel pending policy, preserve IRQ eligibility versus actual delivery, and distinguish DIRECT/DIRECTHL acceptance, GIF EOP, VIF retirement and explicit DMA completion. hpsx64 source operator matches do not establish whole-handler semantics; initial unqualified screen returned no matches. No new hardware timing or external report.

### Phase K disposition

[Phase K acceptance](validation/phase-k-acceptance.md) retains all prior architectural residuals. Sony group conflicts are conservative immutable-window refusals, not actual loader ordering or legality findings. Explicit additive placement is a candidate, not discovered runtime placement. No new upstream defect or hardware verdict; no external submission.

### Phase L2 targeted witnesses

[Exact executable witness audit](analysis/phase-l-peer-evidence.md#l2-executable-results): I6-D2 ADDU extended to symmetric encoded-zero and aliased writable destinations; additional pinned QEMU SUBU rt=0 low-word sign-extension differences, 10/110, with DADDU 110/110 controls. I6-D1 Play! exact 108 original programs reproduce and conversion/multiply boundaries add 180 differing programs; physical saturation and flags unresolved. New isolated PCSX2 TLBP observation: 1764/4032 ordinary comparisons differ, explained by pinned probe-local versus stored bitfield coordinates in exact source adapter; all 24 scratchpad observations unjudged. Not full CPU dispatch or current-release evidence. Retain primary constraints and no upstream submission.


- **L3.1 — ERX prelinker versus SRXGEN-derived chain projection:** exact pinned title-specific relocation methods executed with synthetic input. All 100 multi-high forward/backward chain cases differ from the immutable chain candidate (154 words); all 50 single-high cases and one disjoint-group case match final output. No traversal of arbitrary chain links in this peer's tested methods. Last signed low can overwrite an earlier ORI-derived high, so intermediate/ORI-last policy is not established. Eleven unjudged malformed/conflicting cases retain observed outcomes. See [L3.1 evidence](analysis/phase-l-peer-evidence.md#l31-first-executable-result). This is not a general Sony loader finding, no reference change or resolution of EE-009.

- **L3.1 follow-up:** exact SRXGEN fixed-location handler (pinned upstream header and body) matched 251/251 source-model projections under recorded GCC configuration. ERX prelinker differs in 100 replayed chain cases plus 30 new ORI-only/ORI-last cases (one high word each); signed-last cases match. This establishes distinct bounded converter/prelinker policies, not universal loader semantics. See [L3.1 disposition](analysis/phase-l-peer-evidence.md#l31--srxgenerx-executable-result-and-disposition). EE-009 remains unresolved.

- **L3.2 — PCSX2 raw DMAC scheduling predicate:** isolated exact pinned handler agrees with documented cause eligibility for tested bits 0–9,13–15 including unmasked bus error; 12 synthetic paired reserved-bit contexts (10–12) also request scheduling in the peer. This is not proof of actual reserved-bit writeability, interrupt generation or delivery. Raw writes match the legacy split-halfword candidate on all 1296 inputs; documented fields agree. GIF DIRECT/DIRECTHL distinction retained. See [L3.2 evidence](analysis/phase-l-peer-evidence.md#l32-first-executable-result).

- **L3.2 VIF retirement:** exact pinned DIRECT/DIRECTHL handler executes 470 controls without unexpected output; in 280 partial-progress contexts remaining tag words decrease while the handler returns zero. This distinction is not a new hardware timing or DMA completion claim; real caller cursor and external acceptance remain residuals. See [L3.2 disposition](analysis/phase-l-peer-evidence.md#l32--vif-executable-result-and-disposition).

[Phase L acceptance](validation/phase-l-acceptance.md) retains all prior unresolved evidence and the withdrawn EE-019 claim. No new native implementation or upstream submission.

### Phase M3 — unwind qualification and residuals

ELF32 does not settle EABI64 native pointer width; pinned binutils distinguishes long32/long64. Native-width observations are limited to established 32-bit width, otherwise explicit supported fixed-width zR only. No 64-bit pointer parsing, general augmentation/CFI execution, dynamic relocation interpretation or relocation application; linked report observes original bytes, not post-load values. Nonempty section-targeted REL/RELA rejected conservatively even if emitted by a final link. Actual PS2 compiler-generated relocation fixtures and Zword executable differential not yet run. Missing named frame metadata in four private SDBZ builds is not proof of absent embedded metadata. See [M3 acceptance](validation/phase-m3-acceptance.md).

### Phase M4 — Zword decoder source screen

Pinned Zword source accepts low VI VCALLMSR operands instead of the documented fixed CMSAR0 selector, tests VSQRT fsf=1 rather than zero, and lacks an explicit VWAITQ selector in the inspected macro path. These are source-derived hypotheses, not executed peer findings. Existing primary constraints already record the relevant fixed fields; no decoder changes warranted from this evidence alone. VISWR one-hot restriction remains independently unresolved, unlike reviewed VILWR. MTSAB/MTSAH signed rendering differs from the native unsigned encoded-value/effective-width metadata, not an observed execution difference. See [M4 source screen](analysis/phase-m4-zword-decoder.md).

M4.2 actual peer run confirms canonical VCALLMSR, 128 canonical VSQRT and VWAITQ missing in pinned Zword, plus 16 specialized COP0 forms identified by the native field classifier; 10046/10629 native-only rows outside primary fixed fields. M4.3 found a reference-side assembly operand order defect for PSLLVW/PSRLVW/PSRAVW (39 distinguishable compared rows). Primary EE-ISA v6.0 pp.262,265,268 directly visually reviewed, order corrected to rd, rt, rs in source/generated metadata; field locations/access/identity unchanged. Local strict disassembly fixture, deterministic generation and re-comparison passed; integrated correction validation pending. Version-1 operand array order and text intentionally corrected for these three identities only. See [M4 actual evidence](analysis/phase-m4-zword-decoder.md).

M4.3 integrated Linux 48116757629 and sanitizer 48116757462 passed 161/161 and both consumers, historical 816/816; validation 48116757469 passed. M4.4 typed operand projection of unchanged actual Zword stream: 7249 numeric matches, 1440 explicit normalisations, eight MTSAB/MTSAH signed encoded-value policies, 144 common recognitions outside fixed fields and 22 numeric matches outside contextual constraints. No unexplained projection differences in the compared subset; 66 high control register indices render with VI spelling, 27 VCALLMS byte-versus-pair units, 48 biased shift counts, and implicit accumulator/zero-destination policies remain rendering observations, not effects evidence. No new architectural defect established. See [M4.4 evidence](analysis/phase-m4-zword-decoder.md#m44--offline-typed-operand-projections).

M4.4 integrated Linux and reference validation passed; [scoped M4 acceptance](validation/phase-m4-acceptance.md). M5.1 source-screen candidate: Zword retains a possible annulled PC+8 path when a likely taken delay slot is missing/unmodelled, whereas the native bounded flow currently stops both paths in that case. Local native observations confirmed; no correction or legality inference yet. Setup-syscall continuation remains separate policy evidence; see [M5 flow screen](analysis/phase-m5-zword-flow.md).

M5.2 actual Zword flow graph artifact confirms four unresolved likely-slot continuation differences, three provisional startup syscall continuations and separate direct-slot-entry/call policy differences. M5.3 adds a library-only opt-in seven-form scalar false-path refinement, preserving default boundaries; primary EE-ISA v6.0 p.42 BLTZALL prose contradicts operation, so new policy excludes it and COP likely forms. No new effect or physical behavior claim. See [M5 flow audit](analysis/phase-m5-zword-flow.md).

M5.3 Linux/sanitizer 161/161 and both consumers passed; opt-in entry-target projection 23/23 against retained actual peer, original 46 graph records unchanged. M5.4 graph-local nontraversed startup syscall observation recognizes three exact PS2SDK conventions, rejects known competing incoming edges/slot contexts and qualifies mapping separately. Actual peer resume markers agree in eight shared startup cases per native policy; this is not a native return edge or BIOS result claim. Remaining tail and graph-context policy differences open. See [M5 audit](analysis/phase-m5-zword-flow.md).

M5.4 accepted at caa5e573 (Linux/sanitizer 161/161, both consumers, historical 816/816). M5.5 pinned source review confirms the Zword seed_tail_jumps collector and invocation are X86 PE-specific, not R5900. Preserve separate EE direct transfers, independently supplied entry seeds, ordinary/delay membership and provisional thunk shape. Additional native original ELF controls passed strict local compilation/execution; no new tail heuristic, ownership inference or peer discovery execution. See [M5.5 audit](analysis/phase-m5-zword-flow.md).

M5 scoped acceptance complete: final test-only Linux 48125844524 passed 161/161, 816/816 historical and both consumers; focused local ASan/UBSan tail controls passed, native sanitizer baseline caa5e573 retained. [M5 acceptance](validation/phase-m5-acceptance.md) preserves graph-context, syscall, tail and ownership limits. [M6.1 effects screen](analysis/phase-m6-zword-effects.md) distinguishes explicit operand access from potential GPR hazard masks and wider architectural effects.

M6.2 reproducible offline hazard projection confirms the preliminary 8697/8697 common fixed-field GPR mask matches after explicit potential-write projection (8541 explicit, 146 implicit link and ten conditional write differences). Six local test groups passed, full report repeated byte-identically. Encoded field widths and wider architectural effects are not peer comparisons; 22 contextual-outside rows remain separate. No native defect established. See [M6 audit](analysis/phase-m6-zword-effects.md).

M6.3 selected writeback/lane/packed HI/LO metadata consistency controls and independent numerical integer-candidate preservation checks passed locally. Primary EE-ISA v6.0 pp.148,151–153,286 distinguish opaque saved SA from semantic setup counts; new pure setup/funnel-shift queries exclude raw MTSA restore and scheduling. MTSAH p.153 restriction wording repeats MTSAB, and final example uses byte wording despite halfword operation. Scalar HI/LO accumulation and precise bank effects still require review; no raw SA representation or peer width equivalence inferred. See [M6 audit](analysis/phase-m6-zword-effects.md).

M6.4 scalar HI/LO primary result query explicitly distinguishes logical banks, 32-bit input sign-extension restrictions, optional low64 GPR destination and undefined zero divisor. MULTU p.156 introductory signed wording conflicts with unsigned formula/description; existing MADD1 bank prose discrepancy retained. Local strict and Clang sanitizer controls passed. No asynchronous retirement, packed arithmetic or physical result claim. See [M6 audit](analysis/phase-m6-zword-effects.md).

M6.4 integrated Linux/sanitizer 161/161 accepted. M6.5 additive integer byte projection uses the existing address policy, distinguishes selective memory and register writes and preserves unaffected bytes. LWR p.82 sign-extension condition interpreted from loaded sign bit rather than impossible byte=4; SWR p.119 diagram label/shift expression interpreted from stated right-store direction. 2688 local valid/refusal cases and existing alias tests passed strict GCC and Clang ASan/UBSan; no bus or fault-ordering model. See [M6 audit](analysis/phase-m6-zword-effects.md).

M6.5 integrated 161/161 Linux/sanitizer accepted. M6.6 retains existing COP0/COP1/COP2 bank models; typed non-GPR operands occur even where peer GPR masks are both zero. New pure coprocessor memory projection distinguishes raw FPR word and VU0 VF quadword, requires alignment and retains FPR0/VF0 distinction. 8192 local cases passed strict GCC and Clang ASan/UBSan; no new arbitration or full effect equivalence. See [M6 audit](analysis/phase-m6-zword-effects.md).

M7.1 actual pinned discovery confirms 16/16 raw hint set agreement, 10/16 retained audit set agreement; four missing hidden leaves, two called alternate-entry observations, 14 partial peer observations. Candidate and extent policies differ, no exclusive ownership or defect inferred. M7.2 scoped ELF/declared frame controls distinguish missing-section refusal, fallback and unqualified range observations. [M7 audit](analysis/phase-m7-zword-discovery.md).

M7.2 actual peer execution corroborates ABI2 named-section requirement, EABI64 sectionless LOAD fallback, and ABI2-only frame seeding on original fixtures. This is peer policy, not a universal EE scope rule. Native M8 fresh four-build parity 28/28 and four missing_section observations preserve EABI64 mixed WAX policy; no private Zword comparison or new production run. See [M7](validation/phase-m7-acceptance.md) and [M8](validation/phase-m8-acceptance.md).

### Phase M9 — Boot provenance scope

ECMA-119 permits repeated recording of a primary descriptor. Native bounded policy accepts identical repeats and refuses differing descriptors as ambiguous; pinned peer rejects multiple primary descriptors. BOOT2 case folding, explicit version spelling, unique unversioned selection and duplicate handling are model policies, not established firmware behaviour. Caller supplies cooked geometry; no raw/XA, interleaved or multi-extent mapping, complete directory/allocation validation or boot ELF validity/identity. Only traversed path metadata and selected contiguous extents are qualified; early ambiguity can precede later malformed data. No actual peer ISO execution. [M9 audit](analysis/phase-m9-boot-provenance.md) and [final Phase M acceptance](validation/phase-m-acceptance.md) preserve these and all earlier unresolved observations.


- **N1 CLIP/FCSET candidate timing divergence:** updated ps2-web-recomp models FCSET immediately and selects latest eligible effective CLIP timestamp; existing F2.15 native adjacent-pair model retires FCSET nominally later. Source and synthetic expectation comparison only; not a confirmed hardware discrepancy or reason to change native timing. [N1 audit](analysis/phase-n-upstream-refresh.md#n12-planned--clip-chronological-visibility-discriminator). Local isolated executable comparison: 110 modeled samples, native/old 25, native/new 36, old/new 21 differences; independent event-list oracle 110/110. No whole peer dispatch or physical observation. Optional full-header extraction gate passed, report artifact independently verified. Rendered primary EE-VU v6.0 pp.40,45,75,150 supports nominal four-cycle FCSET retirement; retain native model, peer immediate policy remains separate. No physical verdict.

- **N1.4 DMA completion and SPR tag policy:** authenticated isolated old/new web-recomp DMA runs differ on 16 VIF completion and nine SPR SADR observations. Revised completion uses a supplied software queue count and terminal status; this is not physical FIFO occupancy or IRQ timing. Updated toSPR tag-before-payload matches primary source-chain ordering; no new native completion predicate, physical wrap verdict or implementation-wide correction. [Audit](analysis/phase-n-upstream-refresh.md#n14--integrated-scoped-acceptance).
- **N1.5 lifecycle and feedback (source-only):** peer executable selection/reset may precede failure; no transactional rollback assumed. A VU lookup recording missing pretranslation may have a callable JIT implementation, and a deduplicated capture does not establish execution count, generation or complete reachability. No native correction asserted. [Audit](analysis/phase-n-upstream-refresh.md#n15--initial-executable-lifecycle-and-vu-feedback-source-review).

- **N1.5.1 isolated launch confirmation:** actual pinned loader slice passes ten original cases, including disc-read failure after supplied registry selection and ELF failure after supplied reset callback, with earlier segment writes retained. No assertion that peer callbacks or BIOS are transactional; adapter supplies their state changes. [Results](analysis/phase-n-upstream-refresh.md#n151--isolated-execution-results).

- **N1.5.2 lookup recording predicate:** pinned actual old/new comparison confirms six changed recording decisions per enabled sink without callable/cache changes. Two matrix cases newly record successful fallback/forced JIT with missing pretranslation; one old forced-JIT failure record is suppressed when pretranslation exists; three new cache-sequence records. Same-key changed bytes can be deduplicated, and unchanged reachable spans can reuse a candidate across different full resident images. Key, reachability and JIT results supplied by adapter; neither lookup nor recording establishes execution, whole-image identity or trace completeness. [Results](analysis/phase-n-upstream-refresh.md#n152--executed-lookup-results).

- **N2.1 Fortran VU1 runner layout and copy diagnostics:** common MAX_NQ 500 exceeds add/mul capacity-only maximum 341; copy writes fixed diagnostic qwords 16–18, and raw decrement/IBNE pair adjacency triggers existing native conservative branch-gap refusal in ten cases. 38 add/mul/scale/dot runs match exact small-number arithmetic and full memory; does not qualify all inputs or actual wrapper/physical scheduling. First-word sentinel poll not full completion evidence. [Audit](analysis/phase-n-upstream-refresh.md#n21--executed-kernel-results).

- **N2.2 Fortran annotation count/semantic boundary:** actual pinned vu1pp substitutes a four-element scalar loop with an unchanged four-qword count. Original and actual transformed source compiled against a bounded host-only qword-copy stub modify 4/16 and 16/16 elements respectively. Accepted non-unit initial bound, repeated/empty body, missing region end and duplicate count are lexical observations; no semantic equivalence or actual SDK/PS2 execution. GCC sentinel patch routes aliases into OpenMP parsing, source-only; compiler design draft not executable evidence. [Results](analysis/phase-n-upstream-refresh.md#n22--executed-annotation-results).
- **N2.3 evidence correction:** earlier N2 source screen misread test matrix hardware PASS as build PASS. Full header and row establish an upstream-reported real PS2 hardware PASS (0.24 s) for test_vu1_kernel, emulator NOT RUN, build size 274652/4210544 bytes. No independently authenticated console transcript; not contradicted by scoped native refusal or host-only stub tests. [Audit](analysis/phase-n-upstream-refresh.md#n23--evidence-reconciliation).

- **N3 renderer projections:** actual pinned helpers match independent selected-mask bit and bounded rectangle pixel-set oracles. Page rectangles discard incomplete rows; joined rectangles select later rectangle for nonrectangular union, so neither is a conservative physical storage coverage oracle. Alpha shader selector mapping matches integer predicates in six nontrivial modes for both passes, never/always draw handling external; depth helper preserves caller write flag when no target or test disabled. Supplied native geometry/x86 SIMD conversion and host-only predicate adapter; no GPU/physical GS claim. [Audit](analysis/phase-n-upstream-refresh.md#n32--executed-projection-results).

- **N5.2 ps2n pause-menu coordinator:** actual isolated coordinator prioritizes successful ready completion over cancellation; publication failure deletes readiness/compile-manifest markers and preserves pending baseline, successful ready/nothing resets it. Controlled adapters confirm callback ordering but not actual atomic rename, module loader rollback, worker synchronization or guest-state invariance. [Audit](analysis/phase-n-upstream-refresh.md#n52--executed-coordinator-results).

- **N5.3 provider replacement observations:** actual isolated EE history transfer unions in-range prior missing PCs and exact function-start/id history; IOP uses first duplicate compiled key, preserves prior interpreted counts and unrelated flags; VU uses last duplicate per-unit key, recomputes existing plan/block bindings and prioritizes stop blocks. Original synthetic layouts, inert callable identities and supplied traversal; no full provider, guest execution or publication atomicity claim. [Audit](analysis/phase-n-upstream-refresh.md#n53--executed-provider-results).
