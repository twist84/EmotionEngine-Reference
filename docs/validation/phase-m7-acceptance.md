# Phase M7 — Scoped executed discovery acceptance

Accepted 2026-12-08. Detailed fixture generation, source pins, toolchain, artifact identities and exact observations: [M7 discovery audit](../analysis/phase-m7-zword-discovery.md).

| Stage | Actual peer workflow | Integrated Linux | Reference validation |
| --- | --- | --- | --- |
| M7.1 [883f49be](https://github.com/twist84/EmotionEngine-Reference/commit/883f49bec4c3053b1e1d6c98eade08da3468df94) | [48140446695](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48140446695) | [48140446564](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48140446564) | no native changes |
| M7.2 [4ee8736f](https://github.com/twist84/EmotionEngine-Reference/commit/4ee8736f3fbeea3fc7f308c6b862dab0e476bd7a) | [48142514284](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48142514284) | [48142514266](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48142514266) | 48142514300 |

Listed runs passed. Both Linux runs 161/161, historical 816/816, installed and embedded consumers. Native baseline unchanged since final M6; no new native sanitizer run required for these optional evidence scripts. Windows deferred.

- Actual pinned Zword revision 13399e63690f8a15fdede1657a841b2aa420dcf6, locked Rust 1.98.1. 16 original ABI2/EABI64 candidate observations: 16/16 raw hint sets agree, 10/16 retained audit sets agree; 14 partial; four intentionally hidden leaves missing; no budget exhaustion.
- Eight additional original ELF scope/frame observations: seven admitted partial discoveries and one explicit ABI2 sectionless open refusal; EABI64 sectionless fallback, ABI2 named VU exclusion and qualified ABI2-only FDE seed confirmed. Native mapped/unmapped declaration evidence separate.
- Artifact 16207886262 digest/CRC and all 24 ELF hashes independently verified; original 16-case manifest/report reproduced byte-for-byte.
- No peer-derived native policy change, no claims of exclusive function ownership or completeness, no external corpus licensing assumption, no mandatory Rust dependency. No private images or raw retail observations in public CI. Original synthetic fixtures satisfy the M7 scoped acceptance; a separately licensed real-toolchain corpus remains optional.

Continue to [M8](phase-m8-acceptance.md).
