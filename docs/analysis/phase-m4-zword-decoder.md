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
