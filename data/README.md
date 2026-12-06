# Machine-readable observations

These JSON files record architecture facts observed in pinned implementation sources, not executable source code. They are provisional comparison inventories, not a normative ISA specification. Null means unknown in the source, not proven reserved.

- R5900: 19 tables, 928 slots.
- VU: 11 tables, 512 slots.
- MMIO: 193 named address observations.
- VIF: 20 named command codes plus UNPACK family.

Slots are not unique instructions: dispatch selectors, aliases and unknowns are included. Shared VU tables do not imply identical VU0/VU1 availability. Access widths, reset values, operand constraints and semantics need independent verification.

Extraction omissions: none from the selected tables. Do not generate production code from these observations alone.
