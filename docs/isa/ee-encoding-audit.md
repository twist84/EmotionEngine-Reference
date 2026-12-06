# EE encoding and operand audit

The scalar inventory contains 267 R5900 leaves; the public selector identities and decoder behavior remain unchanged. The independent audit exposes the source selector, encoded operand, primary fixed-pattern, peer zero-field and pinned implementation support masks separately, including overlaps and unclassified bits. It does not silently turn unexplained bits into reserved zeros. A fixed pattern constrains an encoding, not exception behavior or physical legality.

Rendered EE-ISA v6.0 (April 2002), printed pp.67–68,121,150–153,227–229,231,233,244 reviewed for this batch. Independent canonical queries cover JALR/JR field placement and source/destination restriction, target fetch alignment and link projection, SYNC.L/P classes and delay-slot restriction, PMFHL's five formats (LW/UW/SLW/LH/SH) and PMTHL.LW, MTLO1, MTSA and MTSAB/MTSAH encoded versus effective widths. A source register of zero supplies zero; no memory, pipeline or delay-slot execution. MTSA restoration provenance and SA access spacing remain context requirements, not inferred from static fields. The generic PMFHL leaf is not split.

Tests enumerate all 267 leaves with a per-bit operand membership oracle, all 32 PMFHL format fields by all 32 destination registers, 32 SYNC fields, 1024 JALR register combinations and 2097152 MTSAB/MTSAH effective-value evaluations. Other context restrictions, instruction encodings lacking independent fixed-pattern evidence, implementation support differences and unexplained bits remain explicit. No new hardware evidence.

