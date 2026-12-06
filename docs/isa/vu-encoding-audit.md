# VU encoding acceptance matrix (F2.13)

Primary basis: EE-VU User's Manual v6.0, April 2002. Printed pages, not PDF indices. See [primary audit](primary-manual-audit.md), [source catalogue](../sources.md) and [validation ledger](../validation/index.md). The counts are selector leaves, not distinct mnemonics or hardware execution coverage.

| Family | Upper | Lower | Macro | Transfer | Primary pages (micro; macro) | Operand/context scope |
|---|---:|---:|---:|---:|---|---|
| ADD, MADD, MSUB, MUL, SUB and ACC variants | 70 | 0 | 70 | 0 | 67–74,85–92,99–114,118–125; 241–248,270–277,287–294,296–303,315–322 | VF, independent destination lanes, broadcast, scalar I/Q; numerical precision F2.14 |
| MAX/MINI | 12 | 0 | 12 | 0 | 93–98;278–280,282–284 | VF, mask, broadcast, I |
| Fixed conversions | 8 | 0 | 8 | 0 | 77–84;253–256,264–267 | VF, mask, fixed fractions |
| ABS, CLIP, outer products, NOP | 5 | 0 | 5 | 0 | 66,75,115–117;240,251,304–306 | fixed xyz where specified, no NOP operand |
| VI arithmetic | 0 | 7 | 5 | 0 | 158–161,170–172;257–259,261–262 | VI0–15, signed Imm5, split unsigned Imm15 |
| Branch and micro call | 0 | 10 | 2 | 0 | 127–128,162–167,175–176;249–250 | signed Imm11 pair units, link, indirect target and call address; boundary/control F2.16 |
| Memory | 0 | 10 | 6 | 0 | 168–169,173–174,177–179,190–192;260,263,268–269,312–313 | quadword units, VI base, masks, ILW one lane, pre/post updates, aperture scope F2.10 |
| Register moves | 0 | 4 | 4 | 0 | 180,182–184;281,285–286,295 | VF/VI and scalar component, MR32 rotation |
| FDIV and WAITQ | 0 | 4 | 4 | 0 | 129,188,193,195;252,310,314,323 | fsf/ftf, Q, timing/numerics F2.14–15 |
| Flags | 0 | 12 | 0 | 0 | 146–157 | implicit VI1, split Imm12, Imm24, sticky writes; conflicts F2.15 |
| RNG | 0 | 4 | 4 | 0 | 185–187,189;307–309,311 | VF/component/mask, R |
| EFU, MFP, WAITP | 0 | 15 | 0 | 0 | 130–145,181,194 | VU1 only, scalar and fixed vector component fields |
| External XGKICK/TOP/ITOP | 0 | 3 | 0 | 0 | 196–198 | explicit external inputs; XITOP both units; other two VU1 only |
| CFC2/CTC2/QMFC2/QMTC2 | 0 | 0 | 0 | 4 | 234–235,237–238 | full 5-bit GPR/CCR/VF index; I bit, explicit transfer context |
| **Total** | **95** | **69** | **120** | **4** | | **288 fixed patterns** |

The 95 upper-equivalent macro leaves plus 25 additional macro leaves are distinct selectors. LOI is lower literal data, not an extra opcode. LQC2/SQC2 and BC2 are EE encodings covered separately, not macro leaf counts.

## Acceptance boundaries

- Every selector leaf has a primary fixed-field row with page attribution, checked against the independent source-described inventory. All bit positions accounted for as primary fixed, explicit operand, upper control, or ordinary VI fifth-bit residual; no unclassified positions. The selector is a subset of the fixed fields, not a separate disjoint category.
- The documented ordinary VI range is 0–15 even where diagrams encode five bits. Values 16–31 remain unestablished alias/exception behavior; no new legality or trapping claim. Separate CCR transfers retain indices 16–31. Implicit VI1 is not a raw register field.
- All variable VF indices, destination masks and two-bit scalar components tested per leaf. Fixed patterns and single-bit mutations, all VI raw values, signed Imm5, split and contiguous Imm15, ILW/ILWR mask rules, transfer register fields/I bit and upper control/reserved combinations tested.
- Primary unit availability (pp.20,37–38,197) and E-delay forbidden categories (p.54) exposed separately. Other context-sensitive placement, debug/interrupt, M polarity, branch boundary, launch and E/FLUSH behavior explicitly remain F2.16. I literal bypasses lower decode. Runtime support is not inferred from encoding match.
- Missing primary page-image responses during macro review were handled by extracted binary diagrams with selected visual cross-checks; no claim of every macro page visually inspected. Manual prose discrepancies retained in the discrepancy ledger. No proprietary figures or captured retail code included.
- Physical outcomes for noncanonical fields, reserved combinations and timing-sensitive interactions remain hardware-probe work; no synthetic test establishes exceptions or exact silicon behavior.

This matrix is scoped encoding acceptance, not a claim of complete architectural legality or physical execution. Final combined CI [47685108626](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47685108626) passed Linux and Windows; scoped F2.13 accepted.
