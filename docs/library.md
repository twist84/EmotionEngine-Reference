# Standalone C++23 interface, version 1

The JSON observations remain canonical. The generated header is a deterministic
projection, not an architectural specification. Consumers need only a C++23
compiler; no LLVM, IDA, emulator or runtime JSON parser is required.

## Identity and provenance

An identity is `domain:table:selector` (decimal selector), independent of table
ordering or display mnemonic. Domains are r5900, cop2_macro, vu_upper and vu_lower.
Source schema version 1 is required. The generator joins COP2 operands by
family, selector and mnemonic and validates identity and selector overlap,
including across the two EE domains. The source JSON paths returned by
instruction_source() lead to pinned source revisions. The zero-mask hints
come from data/isa/r5900-support-constraints.json.

The recognition status is not an architectural legality verdict. In particular,
recognized means only a matching source-inspected selector and no violation of
an exposed zero-mask hint. Alternative support rules and additional field
constraints are not yet exposed; absence of a zero mask does not mean all
operands are supported. All hardware legality and execution semantics remain
unverified by this API. review_required preserves source review hints, not a
certification (COP2 records are all provisional).

Operand ranges are (least significant bit, width); a second range contributes
higher bits of a split field. VI fields are narrowed to four bits. Dynamic
component fields are separate from fixed broadcast labels. Immediate values
are in encoded units with source-described shift bias; effective_width is a
hint, not applied to raw values. Implicit registers have no bit field. Effect
hints are comma-separated observations, not complete dependency sets.

VU pairs use lower-then-upper memory order and preserve the raw words. Upper
bit 31 selects literal data. Control bits are returned raw; the API makes no
claim about execution availability or timing.

## Building and regenerating

```sh
python tools/generate_reference.py
python tools/generate_reference.py --check
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Include `<ee_reference/reference.hpp>`, or use CMake target
`ee_reference::ee_reference` via add_subdirectory. This initial interface is
header-only, with constexpr lookup and extraction. Tests check synthetic selector
and bit arithmetic invariants, not hardware execution.

Future work: complete support-rule metadata, writeback/lane/accumulator tables,
register names, formatting, microbranch wrap helpers and hardware register
lookup. No production recompiler integration is implied.
