# Phase M4.1 — Zword decoder source screen

2026-12-08. Pinned Zword 13399e63690f8a15fdede1657a841b2aa420dcf6. Source inspection only; no peer execution, no architectural change. Existing [H3 decoder evidence](phase-h-decoders.md) provides an executed Rabbitizer comparison corpus and contextual sidecars, not Zword results.

## Exact reviewed sources

- [src/r5900.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/r5900.rs), blob 6754c89c665a60b5862899fa84daa50ac194e8f7, lines 19–54,91–178,236–462: field extraction, special/product, immediate/memory, COP0/COP1 and dispatch.
- [src/r5900/vector.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/r5900/vector.rs), blob ff06e54f668b72d561afada98fc749c3b2b6e508, 6–197 MMI, 203–467 COP2 macro.
- [src/mips.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/mips.rs), blob f5e9bf0cf403e99fc415fca14041a217b334ef30, 310–400 and 468–582: inherited scalar SPECIAL and ordinary decode. R5900 dispatch selects the fallback for specific opcodes; do not infer all R3000A forms are inherited.
- Native baseline d06d513: reference.hpp 379d1dbf33e6c9af5cb8f6595c87879072656ff1; disassembly.hpp efc253f0230770bd985fb4a176c90e29eefde975; primary_constraints.hpp 333fba719a788980f712a66f2d0e2e324a164669; ee_encoding_audit.hpp d55ab00547de309a26d460e26e27292cb1bb0392; r5900-leaves.json 191558560eb0b593f58ad60a0c3158db3cfa6f99; cop2-operands.json 18a819ff5a405d74a29c9dd4797eacc4bcfac97a; cop2-macro.json 4df1c5424d725d35324b756ddc0c681694821d39. Existing [primary-manual audit](../isa/primary-manual-audit.md) records the actual manual reviews; no new primary page inspection claimed.

## Directed comparison

| Topic | Pinned source observation | Native evidence / next discriminator |
| --- | --- | --- |
| VCALLMSR | vector.rs 298–330: requires fs below 16, renders VI operand | EE-VU v6.0 p.250 previously reviewed: fixed 4a00d839 (fs=27, CMSAR0); 4a001839 has fs=3 and is outside. Enumerate all 32 fs values. Source predicts peer rejects canonical and admits low fs forms; not yet executed. |
| VSQRT | vector.rs 331–467: fs zero, mask low two bits equal 1 | EE-VU p.314 reviewed fixed mask fe60ffff, value 4a0003bd, fsf=0. 4a0303bd versus 4a2303bd; all 32 ft x four ftf values. Keep source-component extraction separate. |
| VWAITQ | vector_extended has VDIV/VRSQRT/VSQRT but no 3bf branch | EE-VU p.323 canonical 4a0003bf. Source-predicted omission, not actual peer failure. |
| VILWR / VISWR | vector.rs 331–467 requires one-hot mask and low VI for both | Previously reviewed VILWR single-lane rule, VISWR independent operand-mask rule not established. Enumerate all 16 masks separately; no transfer of load legality to store. |
| VIADDI | vector.rs 298–330 sign-extends five-bit fd, low VI source/dest | Native signed immediate width 5, independent high-VI constraint. All 32 immediates; later retain high field bits separately. |
| COP2 transfers | vector.rs 203–230 accepts tail 0/1, renders control transfers with vi prefix for all rd | Native vu_control distinguishes VI/CCR and raw interlock bit; existing reviewed physical extension/masks separate. Numeric register spelling alone not bank legality; compare rd=0,15,16,27,31 and tails. |
| MTSAB/MTSAH | r5900.rs 236–259 renders i16 | Native unsigned encoded 16-bit value and effective width 4/3. Native immediate_value intentionally returns encoded units, not masked effective value. Distinguish text policy from arithmetic. |
| MULT/MULTU and MADD family | r5900.rs 91–178, vector.rs 6–27 retain EE rd, omit textual zero destination | Native explicit rd metadata; zero-GPR suppression separate. Agreement on nonzero rd representation, no full effects claim. |
| PMFHL/PMTHL | vector.rs 93–197 enumerates formats and guards fields | Native aggregate selectors with primary/context checks; normalize only explicit format aliases, preserve outside-format cases. |
| Packed shifts | vector.rs 93–197 prints raw five-bit shamt | Existing native packed-shift-range query; test boundary 15/16/31 for halfword, do not interpret peer recognition as legality. |
| COP0 | r5900.rs 301–324 accepts MFC0/MTC0 with low 11 bits zero; fixed TLB/ERET/EI/DI | Native specialized debug/performance classifier from previously reviewed EE-ISA pp.317–336; include rd24/25 selectors and tails, distinguish generic recognition from specialized field coverage. |
| SQRT.S | r5900.rs 325–395 uses ft and requires fs zero | Native sqrt_s ft operand, previously reviewed fixed fields. All 32 ft values; compare normalized assembly name. |
| CVT.W.S | r5900.rs 325–395 calls funct 24 hex trunc.w.s | Native cvt_w identity; retain exact spelling difference, do not infer a second operation or rounding behaviour. |
| Other COP1 | r5900.rs 325–395 uses EE compare funct 30/32/34/36, distinct accumulator forms | Native primary diagrams and existing H3 comparison; preserve raw operands, implicit ACC and condition state. FCR index restrictions are separate from text recognition. |

No complete mnemonic inventory or peer recognition percentage claimed. Source reading identifies candidates for an executed comparison, including unknown and outside-subset words. Existing primary evidence is stronger than peer recognition for fixed fields; neither is physical execution evidence.

## Directed native fixture and next step

tests/zword_decoder_screen.cpp independently checks all 32 VCALLMSR register field values, 128 canonical VSQRT field combinations and 128 fsf=1 mutations, VWAITQ, both 16-mask integer memory projections, all 65536 encoded immediates each for MTSAB/MTSAH, 32 VIADDI immediates and 32 SQRT.S source values. Tests assert existing native metadata and reviewed constraints, not fabricated peer outputs. New ordinary CTest pending. No source-derived instruction implementation copied; no production API or CLI modification. Next generate bounded deterministic peer input from the native inventory and directed cases; reuse the H3 corpus/sidecar approach, run exact pinned peer only if toolchain and rights permit, retain raw words, explicit unknowns and original text with separate normalization. M5/M6 effects and flow remain distinct. Windows deferred by owner.

## M4.1 validation and M4.2 differential setup

792e49c: [Linux 48113342207](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48113342207) job 147644024579, [ASan/UBSan 48113341939](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48113341939) job 147644021499 passed 161/161 including the new directed native fixture and both consumers; Linux historical 816/816. Reference validation 48113342085 passed. Logs inspected. Windows deferred.

M4.2 reuses the unchanged H3 corpus output, unions directed original raw words (COP0 debug/performance tails, COP2 transfers, VCALLMSR, VSQRT, mask, immediate and SQRT.S cases), sorted and capped at 65536. Native JSONL reuses disassembly metadata plus separate primary/context statuses. Optional Linux workflow checks exact Zword revision and decoder blobs, installs pinned Rust 1.98.1, records Cargo.lock hash and builds with --locked. The observer is a new crate-local test module in the temporary peer checkout because the decoder is crate-private; no peer decoder edits, no mandatory Rust dependency. Each word is passed independently at PC 0x00100000; preserve null unknown results, original text, GPR masks, control/flow/target and opaque operation labels. Comparator requires identical sorted sets and positive controls; explicit mnemonic normalization is separate from original text and does not establish operand equivalence or legality. Raw streams and report retained as temporary CI artifact. No actual peer execution claimed until logs and artifacts verified. No external binaries or retail data used. Full operand rendering and effects triage follow.

## M4.2 actual executed differential

Implementation 38330d1. [Pinned peer run 48114767522](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48114767522) job 147649071877 passed the test-only observer, 2517 unrelated peer tests filtered; Rust 1.98.1 (48a229ceaefd4985c50990b14116b6d856af0985), Cargo 1.98.1 (797e8a9bc), host x86_64-unknown-linux-gnu, LLVM 22.1.8, locked dependencies. Cargo.lock SHA-256 74c093c679ab12dca898994968209c78ab0f227e5c049dad43ec58d71dff05ff. [Linux 48114767560](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48114767560) job 147649071602 passed 161/161, both consumers and historical 816/816. Logs checked; no fresh sanitizer run on this test-only revision.

| Relation (original report unchanged) | Words |
| --- | ---: |
| Exact | 7599 |
| Explicit alias | 1198 |
| Native only | 10629 |
| Neither | 1396 |
| Different | 44 |
| Peer only | 0 |

Total 20866 words and 387/387 native identities. Actual artifact 16190294978 outer SHA-256 d112897bf0e9292639cfff7b639f4869e91fe5556080bad50e24ddfa472eb68f, ZIP CRC passed. Word list, native and peer word sets sorted and identical. SHA-256 native.jsonl 315884077e40f8be5c50e84347c2f47f0c9718f9aea918eff91792d6c442ff6b, peer.jsonl ba7f073d88edb343537e07566fffe316f0e98fa896fc864d0eee1fe270895917, zword-report.json 5fa3b7114aa6d634c8597cf5189652e265a10c68b1648c1c1a954563b1916d0c, words.txt de4b316545072ca4e05b4830fea2e3fa5321029ed17b3b1be5d4c235f8cce517. Exact tracked-source archive 16192895538 outer SHA-256 18b9362736d3ada5f28a6738425e845283ea558286e80a3c07248f99982c42fc, outer/inner CRC and inner full commit comment checked. Local GCC 14.2.0 strict O2 zword_corpus build using original base.tsv word list reproduced native.jsonl byte-for-byte; local exact compare_zword.py reproduced report byte-for-byte. No local Rust execution claimed.

### Triage of actual words

10046 of 10629 native-only outside reviewed primary fixed fields, 583 fixed-field matches (not equivalent to legal forms). MFC0/MTC0 account for 8265 native-only, but broad selectors/fixed-field checks are not the specialized classifier. Independently invoked the existing native classify_cop0_transfer on every word (strict local C++23 helper reading hex words, recording status and bank). Among MFC0/MTC0 rows, 43 recognized reviewed field forms, 27 peer recognized (23 ordinary, two debug zero-low, two performance control zero-low), 16 peer missing (12 debug low 2–7 across both directions, four performance counters low 1/3). Other 8249 outside classifier fields and peer unknown. This distinguishes field recognition from physical register usability. No generalized missing-instruction count inferred.

Canonical VCALLMSR 4a00d839 peer unknown; all 16 low fs directed variants recognized despite outside primary fixed fields. Canonical VSQRT 128/128 peer unknown; corresponding fsf=1 mutations 128/128 recognized, outside primary fixed fields. Canonical VWAITQ unknown. Both directed lane-mask sets: four of 16 recognized in each, one-hot only; VILWR primary operand rule corroborated, VISWR remains unresolved. All 256 canonical COP2 transfer words for four families x 32 indices x two I values recognized; all 128 corresponding bit1-set cases unknown. Text labels high CCR as vi rather than native vu_control; no inference of wrong physical register access. VIADDI 32/32 directed numeric ordered VI/immediate matches; SQRT.S 32/32 directed numeric FPR matches. MTSAB/MTSAH 0xffff peer signed -1 versus native unsigned encoded 65535, separate effective width 4/3. Remaining 44 different-name rows are four COP1 compare names (c_f/c_eq/c_lt/c_le vs c.f.s/c.eq.s/c.lt.s/c.le.s, 11 each); original report retained, no identity or effect difference inferred. SYNC recognizes two canonical spelling choices only; other 30 common primary fixed-field rows require separate contextual class review, not automatically legal.

## M4.3 — Reference packed shift operand order correction

Scoped local operand review of all peer-recognized native r5900:mmi* rows matching primary fixed fields (1643 rows). Compare ordered explicit GPR raw indices against peer text numeric ABI aliases, treating only six product-family mnemonics' omitted zero rd as a separate category. Before correction: 1538 ordered matches, 66 omitted-zero destination aliases, 39 different. All 39 are PSLLVW, PSRLVW, PSRAVW, with reversed source order. Direct rendered [EE-ISA v6.0](https://docs.alexrp.com/mips/ee_insns.pdf) printed pp.262,265,268 reviewed on 2026-12-08; all three use rd, rt, rs, with rt data and rs shift count. Corrected source JSON operand order and regenerated instructions.inc; raw field coordinates, access, identities, selectors and execution semantics unchanged. Justified version-1 text/array ordering correction documented, not a schema bump. Three distinct-register disassembly regressions added to existing test. Local strict GCC 14.2 disassembly fixture and generator --check passed. Rebuilt exact-source native corpus with just the correction, reused unchanged peer stream: 1577 ordered matches, 66 omitted-zero aliases, zero differences. 60 full native rows changed (20 per identity, including identical-register order metadata); only text and operand order changed, all other fields and word set unchanged. Corrected native JSONL SHA-256 209eba353f38f84c8f42811028397b785929266c2e6dc5f15749e62388d60d11. Expected local corrected Git blobs: r5900-leaves.json ea623b03331cdafa47276e15e8e9f2a8d3f18f77, instructions.inc 5913733edc262ee90b62816ba9986af7bb8dc04c, disassembly.cpp bb3908e794db155468c521214e2c0240f4b02a84. Integrated validation pending. No peer changes or submission. MMI comparison concerns explicit ordered GPRs only (not immediate, implicit state, memory or execution). Further scalar/COP numeric operand and primary contextual review next; do not claim complete operand/effect equivalence.

## M4.3 integrated acceptance — 2026-12-08

Exact implementation [2194f561](https://github.com/twist84/EmotionEngine-Reference/commit/2194f561baed2952e0cfc52cdbb1f888a055eb77): [Reference validation 48116757469](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48116757469) job 147656145274, [Linux 48116757629](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48116757629) job 147656150372 and [ASan/UBSan 48116757462](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48116757462) job 147656147024 all passed. Integrated and sanitizer CTest 161/161 each, including disassembly and Zword fixture; installed/embedded 1/1 each; Linux historical scalar/MMI 816/816; generated table and metadata steps successful. Actual job logs inspected. Existing known historical floating-point mismatch remains unchanged. Source artifact 16193027311 SHA-256 188639287292ecabf43e4549d7cb969e24c54427e2c7430c86c9b261767df4ab; sanitizer artifact 16193961281 SHA-256 f240caf28d4861d6c0798e84807701e8adf3801e5607e15835e34226f3a45f33. Both independently hashed and ZIP CRC verified, exact source inner ZIP CRC and revision comment checked, sanitizer revision marker and CTest log checked. Windows deferred. Exact local GCC 14.2 strict C++23 O2 corpus regenerated 20866 words/387 identities and reproduced corrected SHA-256 209eba353f38f84c8f42811028397b785929266c2e6dc5f15749e62388d60d11.

## M4.4 — Offline typed operand projections

Reuse peer artifact 16190294978 without new Rust execution. Outer digest and ZIP CRC independently rechecked; original mnemonic comparator reproduced original report byte-for-byte. New tests/compare_zword_operands.py uses existing bounded sorted-set loader and mnemonic classifier, native structured operands, and explicit parsing of the peer's retained text (the peer observer has no typed operand array). Native text is not parsed. It preserves separate original mnemonic relation, fixed-field status, six contextual statuses and support status on every row. Input SHA-256 values accompany the report. Unknown/unmatched and outside-fixed-field rows are retained rather than coerced into matches. This is optional offline Python evidence tooling consistent with the existing comparator; native code, runtime/package dependencies and version-1 interchange are unchanged.

| Relation | Words |
| --- | ---: |
| Numeric match | 7249 |
| Explicitly normalised projection | 1440 |
| Signed encoded-value policy | 8 |
| Common recognition outside reviewed fixed fields | 144 |
| Native only | 10629 |
| Neither | 1396 |

8697 common-recognised rows matching reviewed fixed fields were compared; 144 other common rows are all outside (not unreviewed). No remaining unexplained operand projection differences in this subset under the stated policies. Of the 7249 numeric matches, 22 have at least one contextual outside status: CTC1 11, CFC1 5, four branch-link source cases, PSRLH and PSRAH one each. They are not legal-instruction claims.

| Group | Numeric | Normalised | Encoded policy |
| --- | ---: | ---: | ---: |
| Scalar/other | 3712 | 73 | 8 |
| MMI | 1561 | 82 | 0 |
| COP0 | 118 | 0 | 0 |
| COP1 | 139 | 376 | 0 |
| Scalar COP2 | 218 | 166 | 0 |
| COP2 macro | 1501 | 743 | 0 |

Numeric projection normalises ABI GPR names and decimal/hex notation, checks explicit operand order and register kind, memory base and displacement, branch/jump absolute text and separately recorded peer target, VF component/mask and VI address updates. Policy notes are nonexclusive: 1242 mnemonic rendering, 88 omitted zero product destinations (66 MMI), 48 encoded biased shifts, 27 VCALLMS byte addresses versus native instruction-pair units, 66 high COP2 control indices printed as VI, ten PMFHL layouts in suffix, two implicit SYNC types, one zero NOP, eight MTSAB/MTSAH signed versus unsigned encoded values (kept as a distinct relation, not numeric equality). Raw immediate widths/effective widths remain native metadata, not peer-measured execution widths. Zero destination masks omit the peer suffix; native .0 is a rendering choice. COP1 ACC is implicit for the compared scalar forms; no implicit effect equivalence asserted. VCALLMSR canonical remains peer-unknown and is not normalised to low VI forms. Specialized COP0 coverage remains the earlier independent classifier result (43 reviewed field forms, 16 peer missing). VISWR one-hot legality still unresolved. Retain raw streams for complete text, operands and opaque effects, rather than replacing them with normalized output.

Reproduction (in exact source, extract the original M4.2 artifact to a temporary directory, replace ART with its path):
```sh
c++ -std=c++23 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude tests/zword_corpus.cpp -o /tmp/zword-corpus
cut -f1 "$ART/base.tsv" | /tmp/zword-corpus > /tmp/native-corrected.jsonl
python -W error tests/compare_zword_operands.py --native /tmp/native-corrected.jsonl --peer "$ART/peer.jsonl" --report /tmp/zword-operands.json
python -W error tests/test_compare_zword_operands.py
```
Local repeated report byte-identical, SHA-256 7dee3b23d4cec8553d8d9cc4d91e78d4d580c58ba00c102dca26eab57bdc175f. Comparator Git blob c6a7db2e2e6f467665b2642701d5edad1b06351d, test blob 0121ec33f3cc6cc420235d0f8b98083e6228683a. Five independent original parser test groups passed; additional real-stream row mutations detected swapped GPR, VI immediate and interlock differences, and preserved the signed MTSAB policy. Standard Linux workflow runs the small parser controls without a peer rebuild. New ordinary CI pending; final scoped acceptance to follow. No new primary claims or native corrections from M4.4.

M4.4 integrated acceptance: implementation fe1aa9dd, [Linux 48119569128](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48119569128) job 147666154901 and [reference validation 48119568990](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48119568990) job 147666154500 passed. Actual logs checked: five parser-control groups, 161/161 CTest, historical 816/816, both consumers and interchange checks. Historical archive 16195540762 SHA-256 07d9195fed90562e19ec80718b7d79642e2dd44f435661b534a3f13a5ff091e9 independently verified, ZIP CRC passed. No native changes after accepted sanitizer revision 2194f561; no fresh sanitizer or Windows run claimed. [M4 scoped acceptance](../validation/phase-m4-acceptance.md) records residuals.
