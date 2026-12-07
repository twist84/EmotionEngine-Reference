# Phase I1 — Scoped primary specification acceptance

2026-12-07. Existing R1–R5/H1 evidence retained; I1.2 restores the missing rendered GS material without changing reference implementation, package or schema contracts.

## Source identity and rendering

- [GS User's Manual catalogue](https://manuals.plus/m/daf72c776f6e27721149f28dc46ad47443e560b22a04f3d8ff4bcf74f254bf12): catalogue download link opened a 176-page PDF. Rendered printed p.2 identifies Sony Computer Entertainment, version 6.0, April 2002. Rendered pp.73–78,94–95,101,111–112,122,132–134,144–146,154,156 inspected (20 technical pages plus identity page).
- [GS User's Manual Supplement catalogue](https://manuals.plus/m/352ff1e8ac7d4c0c5c389ac98c0ec06db48384b48d0b4cc02192502c630281d8): catalogue download link opened a 22-page PDF. Rendered cover and pp.2,10,22 inspected; version 6.0, April 2002.
- Printed page = zero-based PDF page index + 1 for the reviewed pages. Direct PDF requests initially failed; following catalogue download links succeeded. These are alternate mirror copies, not authenticated as byte-identical to the earlier pinned Git blobs. No independently measured binary digest or publisher custody; no manual files/images redistributed. Evidence is rendered primary document content, not physical measurement.

## Reconciliation

| Rendered pages | Reviewed scope and disposition |
| --- | --- |
| 73–78,101 | Transfer restrictions, coordinate wrap, source/destination buffer fields, width values 1–32, equal local-copy pixel depth, 4-bit download exclusion, download DMA/I/O alignment and transfer ordering; retain independent legality queries rather than change bounded payload candidate. |
| 101,111,132–134 | BITBLTBUF, HWREG, TRXDIR, TRXPOS, TRXREG diagrams: A+D identities 0x50–0x54, field widths/positions and documented masks agree with primary_gs_constraints.hpp; SDK field naming retained separately. HWREG depends on effective active host upload, not direction bits alone. |
| 94–95,112,122 | SIGNAL/LABEL masked ID updates, repeated SIGNAL stall and FINISH boundary; no inference of second ID publication or exact event schedule. |
| 144–146,154,156 | BUSDIR, CSR, IMR, SIGLBLID indices/field diagrams agree with scoped privileged masks; CSR FIFO encoding 3 remains unspecified, IMR required-one bits 13–14 retained, empty FIFO prerequisite for direction switch. |
| Supplement 10,22 | Page-sized texture buffering and privileged write bypass of host FIFO; consistent with independent storage/ordering projections, not exact physical visibility or timing. |

Compared existing source-model metadata in data/hardware/gs-registers.json (A+D identities, exposed packer fields and privileged addresses) with the scoped diagrams; no change to SDK-derived evidence classification. Compared include/ee_reference/primary_gs_constraints.hpp and docs/hardware/gs-transfer-audit.md; no implementation change justified within reviewed scope.

## Residuals and acceptance

Existing FINISH discrepancy reproduced directly: p.77 describes polling the event then clearing by zero; p.95 assigns zero on completion; p.145 describes an asserted read event and a write-one enable. Retain request and completion boundary separately, without assigning the final flag. TRXPOS p.133 uses buffer-width wrap language whereas p.75 specifies modulo 2048 coordinates; preserve coordinate projection separately from physical buffer addressing. The same-page depth-buffer warning on p.78 is a documented hazard, not a universal cache or depth-write model.

Accept I1 within the reviewed scope. No claim of full manual coverage, exact binary equivalence between mirrors, undocumented register legality, physical scheduling, scanout correctness or hardware measurement. Previously identified physical evidence and inaccessible/unverified primary material outside this scope remain nonblocking research. I2 optional executable comparisons and I9 integrated acceptance remain separate.
