# Phase M6.1 — Preliminary Zword effects screen

2026-12-08. Independent work during the final M5 test-only CI. No native effect code or peer source changed, no new peer execution. The existing M4 actual decoder artifact provides GPR hazard mask observations; it does not contain complete architectural effects.

## Exact source scope

Pinned Zword 13399e63690f8a15fdede1657a841b2aa420dcf6:

- [src/mips.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/mips.rs), blob f5e9bf0cf403e99fc415fca14041a217b334ef30, lines 167–225: reads/writes are GPR bit sets, zero excluded by register_mask; delayed_write refers to R3000 availability, not EE pipeline semantics; transfer writes link bit.
- [src/r5900.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/r5900.rs), blob 6754c89c665a60b5862899fa84daa50ac194e8f7, lines 63–88, 273–359: opaque operation effects, GPR inputs/outputs, partial-load old destination inputs, COP branch and register-transfer masks. Zero masks on COP arithmetic/control do not establish absence of FPR, COP0 or other effects.
- [src/r5900/vector.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/r5900/vector.rs), blob ff06e54f668b72d561afada98fc749c3b2b6e508, lines 93–157,203–246: MMI explicit GPR masks, opaque HI/LO effects, COP2 transfer GPR direction. Macro VU register effects require separate bank evidence.

Existing native explicit operand access, implicit operands and effect hints are distinct metadata fields. They are not a full execution model. Reuse existing EE dataflow, integer, COP0/COP1, VU and memory reference interfaces where applicable; don't interpret a register-index bit as a width, lane mask, preservation or actual read/write.

## Preliminary local projection

Reused authenticated original M4.2 artifact 16190294978 SHA-256 d112897bf0e9292639cfff7b639f4869e91fe5556080bad50e24ddfa472eb68f, ZIP CRC reverified. Original native.jsonl and peer.jsonl matched by raw word. Original native metadata precedes the M4.3 packed-variable-shift order correction; this preliminary projection is order-independent and the correction changed neither GPR field coordinates nor access roles. Durable comparator should use the corrected exact native stream and retain original baseline.

Scope: all 8697 common recognized rows with reviewed primary fixed-field match; not exhaustive legality or context. Construct explicit read/write bit sets from GPR operands with nonzero raw index, read/read_write and write/read_write respectively. Compare peer numeric reads/writes.

| Relation | Count |
| --- | ---: |
| Exact explicit read and write projections | 8541 |
| Reads match, write masks differ | 156 |
| Read mismatch | 0 |

All 156 differences fit the following independently separate projection policies: JAL 42 and BLTZAL/BGEZAL/BLTZALL/BGEZALL 26 each (146 implicit link-write bits), MOVZ and MOVN five each (ten explicit conditional destination write bits). When projecting potential write hazards, include GPR31 for those five link mnemonics and nonzero explicit conditional_write destination. Recomputed 8697/8697 read and potential-write mask equality. No peer delayed_write value present in these 8697 rows. Twenty-two rows have at least one outside contextual constraint: CTC1 11, CFC1 five, four REGIMM link source cases, PSRLH and PSRAH one each. Keep them marked; the hazard comparison does not assert execution legality. This is a local exploratory Python calculation from retained observations, not yet a committed reproducible comparator or accepted effect model.

## Next discriminators

1. Implement bounded reproducible report with exact inputs, original explicit masks, separate implicit link and conditional-write projections, contextual statuses, selector and support. Test negative changed masks and zero register policy; preserve unrecognized and outside-field observations without assigning effects.
2. Compare scalar/MMI storage and effective widths, HI/LO/SA, old-destination merge and GPR preservation against primary specifications and existing native execution/effect models. Do not equate GPR mask equality with width or upper-bit semantics.
3. Separate COP0 specialized fields, COP1 FPR/FCR/ACC and COP2 VF/VI/CCR, interlock, destination masks and implicit Q/P effects. Zero GPR mask or opaque operation leaves other banks unknown. Distinguish memory address input, size, read/write, merge, alignment and possible fault; use original directed fixtures.
4. Retain uncertainty and evidence types, record exact primary pages for any correction, add regressions, run native/peer gates only as required. M6 acceptance must explicitly limit observed dimensions; no new execution equivalence or hardware claim.

No production changes, third-party implementation copying, new mandatory dependency, or inferred complete effects.

## M6.2 — Reproducible typed hazard projection

The new optional offline tests/compare_zword_effects.py reuses the sorted bounded raw-word loader and the existing mnemonic classifier. It retains separate explicit read/write masks, conditional destination masks and implicit link-write mask, then compares their potential-write union to the peer's hazard mask. Zero GPR contributes no hazard bit; other banks are not projected onto GPRs. Raw word, selector status, mnemonic relation, six contextual statuses, support, operand kind/access/raw/encoded width/effective-width metadata, native implicit-operand and effect-hint strings, peer operation and delayed_write remain distinct observations. In particular operand width is an encoded field width, not an architectural register value width. Unknown or non-common and outside-fixed-field observations retain their relation without assigned native hazard projections. Each row explicitly identifies unmeasured value width, upper-bit preservation, implicit non-GPR state, memory, exceptions and execution. No inferred absence of side effects from zero masks.

Exact input SHA-256: corrected native stream 209eba353f38f84c8f42811028397b785929266c2e6dc5f15749e62388d60d11; unchanged actual peer stream ba7f073d88edb343537e07566fffe316f0e98fa896fc864d0eee1fe270895917. Original peer artifact 16190294978 outer SHA-256 d112897bf0e9292639cfff7b639f4869e91fe5556080bad50e24ddfa472eb68f. Local files rehashed, matching authenticated M4 evidence. No new peer execution. All 20866 words retained; report repeated byte-identically.

| Relation | Count |
| --- | ---: |
| Explicit mask match | 8541 |
| Potential-write projection | 156 |
| Outside/unreviewed common fixed fields | 144 |
| Native only | 10629 |
| Neither | 1396 |

No different hazard mask in the 8697 common reviewed fixed-field observations. The 146 implicit link writes and ten conditional writes from M6.1 remain separate, not unconditional execution claims; 22 contextual-outside rows are retained. Original explicit masks are preserved even when the potential mask differs. No new native correction justified by this projection.

Reproduce from the M4.3 corrected native JSONL and M4.2 retained peer JSONL (see M4 audit for regeneration):

```sh
python -W error tests/test_compare_zword_effects.py
python -W error tests/compare_zword_effects.py --native native-corrected.jsonl --peer peer.jsonl --report zword-gpr-hazards.json
```

Six local unittest groups passed: zero/merge, five implicit link mnemonics, conditional destination, four deliberately altered masks, non-GPR and unknown/fixed-field/mnemonic scope controls, malformed masks/register/access/word controls. Repeat full report SHA-256 8c07fa10d80fb88ab118d68e3ce60e439c7bef1f8ff05c4aeb4d90aa33a5ac03. Locally tested comparator and test Git blobs 01296f83768ddf682a3d61e3e718a528087eb287 and af5dfd21a3996d03e9945e03e4d0bced478f7672 matched published blobs. Ordinary CI runs six small unit-test groups without rebuilding Rust. No native header, runtime, public interface or existing interchange changes; integrated gates pending. Value-width and preservation evidence, HI/LO/SA, memory and coprocessor bank effects remain distinct M6 follow-up work.

## M6.2 integrated acceptance

[8d9b5f93](https://github.com/twist84/EmotionEngine-Reference/commit/8d9b5f93f2a21b86f3635614efb70c00ef506a49), [Linux 48127708977](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48127708977) job 147695148458: actual logs confirm six new hazard projection test groups, 161/161 CTest, both consumers and historical scalar/MMI 816/816. [Reference validation 48127708953](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48127708953) passed. No native code change; previous native sanitizer baseline retained.

## M6.3 — Native width, preservation and bank metadata cross-check

Retained corrected native and actual peer streams and M6.2 report rehashed locally against documented SHA-256. Join the common fixed-field rows to the existing source-inspected R5900 metadata by domain and mnemonic: 3107 have a selected writeback description (including 1115 also having packed lane observations), 273 have packed HI/LO descriptions, and 5317 match none of those three inventories. All 128 writeback names, all 61 lane names and all 19 packed HI/LO names occur in the joined scope; the 3380 described rows are a metadata association, not an independent peer effect comparison. Other domains and missing descriptions are not interpreted as no effect. No native or peer stream altered. The selected writeback inventory comprises 62 low-64-bit destinations preserving the upper 64 bits and 66 full-128-bit destinations. Encoded register index width remains five bits independently of result width. Source-inspected records retain their existing limitations and provenance.

Expanded tests/metadata.cpp checks all existing writeback descriptions against exactly one typed GPR destination, checks conditional access and width/preservation consistency, checks all 19 packed HI/LO records' stated GPR result widths against the presence of a typed GPR write, and verifies all 61 lane records remain findable. Uses the existing generated metadata rather than duplicating it. This does not independently establish every described writeback or bank operation.

All 32 operations of the existing numerical candidate, ten scalar and 22 packed, exercised with six source/destination layouts and four input snapshots (768 cases), including aliased sources/destinations and poisoned GPR0 storage. Each case checks unrelated-register preservation and alias equivalence against a disjoint-register evaluation, low-64-bit preservation, applicable sign/zero extension and independence from changed old destination bits. The arithmetic model is unchanged; this is consistency/state isolation, not a new independent numerical or hardware oracle. Existing exact integer oracle and historical corpus remain controlling.

Remaining HI/LO and SA review: scalar MADD/MADDU/MADD1/MADDU1, MULT1/MULTU1 and DIV1/DIVU1 retain review hints; do not infer precise bank read/write masks from absent typed control operands. The existing 19 packed HI/LO records include partial bank preservation, layout selection and recorded-vector counts, not a new bank execution model. QFSRV, MFSA, MTSA, MTSAB and MTSAH already carry typed SA control accesses. MFSA and QFSRV have no entry in the selected writeback inventory; absence is not evidence of no destination. Do not change the existing source-inspected inventory on the basis of peer masks.

## M6.3 — Independently specified semantic SA and funnel-shift query

Direct rendered EE-ISA v6.0 April 2002 printed pp.148,151–153,286 reviewed 2026-12-08. MFSA writes the low 64-bit GPR destination with the saved representation; MTSA restores from low 64 bits and is restricted to a previously saved value. MTSAB uses low four source/immediate bits and byte units, MTSAH low three bits and halfword units. QFSRV writes the full 128-bit destination from the low portion of a shifted concatenation, rs above rt. The manual separately constrains nearby SA accesses; no scheduling or hazard timing implemented. MTSAH p.153 repeats MTSAB in its restriction sentence and uses byte wording in its last example despite the halfword operation; retain these textual inconsistencies and do not infer a new pipeline rule.

New header ee_reference/ee_sa.hpp provides specified_sa_setup_bits(word, source_low), accepting only the two setup selectors, ignoring caller source for GPR0 and producing a semantic count in bits, not a saved register encoding. specified_qfsrv_value(rs, rt, semantic_bits) accepts numerical low/high 64-bit limbs and only setup-derived byte multiples from 0 through 120; returns an optional 128-bit result, rejecting other counts. Uses bounded four-limb shift without host-order or shift-by-64 assumptions. Neither function retires an instruction, assigns raw SA, suppresses destination writes, proves a prior save/restore, schedules an instruction or establishes contextual legality. Existing raw MFSA/MTSA semantics remain unresolved.

Expanded metadata fixture: every 16-bit immediate x 16 source low-nibble values x four setup/source choices (4194304 checks), three non-setup rejection controls; independent byte-window oracle across four-by-four operand patterns and all 16 valid counts (256 cases, including rotation), plus 257 count-validity checks. GCC 14.2 strict C++23 O2 compile and complete fixture passed locally; Clang 17 ASan/UBSan O1 non-PIE, no recovery, leak detection and UBSan halt-on-error also passed. GCC sanitizer compilation itself rejects a pre-existing constexpr pointer assertion in tests/metadata.cpp; the existing sanitizer CI uses Clang, so no GCC-instrumented pass claimed. Exact previously authenticated M5.4 archive with relevant original header, generated instruction/metadata and test blob identities verified against live 8d9b5f93; new locally tested header 9f28fee814c7e7012016780e85c3286cfde58e6c and expanded fixture 1228937a3550586dccb5b40d3ef89d8536a107b9 match published blobs. New integrated and sanitizer gates pending. No change to existing integer execution, decoder, dataflow, writeback metadata, CLI or interchange. No new peer execution, raw-SA encoding, physical hardware result or production change.

## M6.3 integrated acceptance

[a075e257](https://github.com/twist84/EmotionEngine-Reference/commit/a075e2579437d98de6118726d86ce9d4a00a25a8): [Linux 48129646531](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48129646531), job 147702041560, [ASan/UBSan 48129646828](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48129646828), job 147702043270, passed 161/161 each, including reference_metadata and both package consumers. Linux six effect-parser groups and historical 816/816 passed. [Reference validation 48129646556](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48129646556) passed. Actual Linux/sanitizer logs inspected. Source archive 16199341019 SHA-256 1467905517233c18b52fbd3d39ede3883e11e5b368c6b202a2ab81e6c358d8ef, outer/inner ZIP CRC clean, exact inner commit comment verified. Windows deferred.

## M6.4 — Scalar HI/LO result and bank preservation

Direct rendered EE-ISA v6.0 April 2002 printed pp.51,53,138,140,142–145,154–157 reviewed 2026-12-08. The scalar multiplication and multiply-accumulation families use the low input words and the selected logical bank; multiplication and accumulation write sign-extended low/high result words into that bank and the low word into the low 64-bit destination (unless rd is zero). Accumulation uses only the low word of each bank limb, treating their concatenation as a modular 64-bit value. Division stores quotient/remainder in the selected LO/HI bank, has no explicit GPR destination and documents signed minimum divided by minus one. All twelve forms require sign-extended 32-bit inputs in the low 64 bits, including unsigned forms; divide-by-zero numerical results are unspecified. MADD1 p.143 prose mentions bank zero contrary to the heading, formula and bit ranges; follow the bank-one operation, retaining the existing discrepancy. MULTU p.156 introductory sentence says signed despite unsigned mnemonic, description and zero-extended formula. No new silicon claim or asynchronous scheduling interpretation.

Additive header ee_reference/ee_hilo.hpp provides specified_scalar_hilo(word, rs, rt, hi, lo) returning expected<s_scalar_hilo_result,e_scalar_hilo_error>. Input HI/LO use numerical low/high 64-bit limbs as bank 0/1. Accept only twelve explicitly reviewed selectors and canonical reserved bits; zero source overrides supplied low64, non-word input and zero divisor return distinct errors rather than a result. Unsigned modular accumulation avoids signed overflow; signed division widens before computing the documented minimum/-1 case. Return both HI and LO arrays with untouched bank retained and optional GPR destination index/low64 value. GPR0 suppresses only destination evidence, not bank results. The caller supplies actual source snapshots; high GPR halves are not read or overwritten by this pure query. Undefined arithmetic is not an exception simulation. No changes to existing GPR candidate, metadata, decoder, discovery, CLI or interchange; no retirement, interlock timing, packed HI/LO execution, or raw MFHI/MTLO transfer semantics added. Existing packed bank observations retain their evidence class.

Expanded metadata fixture: twelve selectors x eight word values per input x four HI and four LO snapshots x four destination choices = 49152 evaluations (division repeats the reserved-zero destination for each choice); 47104 defined results and 2048 zero-divisor refusals. Separate oracle uses unsigned product with high-word sign correction, split-word carry, and unsigned magnitudes for signed quotient/remainder. Compares full four-bank state and optional destination, including poisoned bank upper words, signed minimum/-1, accumulation wrap and suppressed GPR0 destination. Additional 24 non-word inputs, 12 reserved-bit mutations, 12 poisoned zero-source cases, unsupported selector and reserved division destination (50 controls). All passed strict GCC 14.2 C++23 O2 and Clang 17 ASan/UBSan O1 with no recovery, leak detection and halt-on-error against exact authenticated M6.3 source archive. New locally tested header blob c0a9ee9f06070857e266d1e567d89ba24e1a74ff and fixture blob e3d4037d36a8ea70d4c2d00d70dcfe80efe7fe5c match published blobs. No new Rust or console execution, no peer equivalence inference from masks. Integrated gates pending. Next memory effects and coprocessor banks.
