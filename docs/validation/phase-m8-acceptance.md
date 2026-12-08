# Phase M8 — Scoped private native regression acceptance

Accepted 2026-12-08 within native four-build parity and declared-frame observation scope. [Private regression audit](../analysis/sdbz-discovery-regression.md) records exact source/tool/archive identities and previous comparison provenance.

- Original four private owner-supplied inputs independently authenticated against previous pins; no modification of original files.
- Exact native source dependencies from final M6 9db6e0b verified; no native changes through M7.2 4ee8736f. Existing locally compiled strict GCC 14.2 C++23 ee-elf used; not a new full checkout or full build.
- Seven actual local discovery CLI modes per build, version-1 reports; all 28/28 output SHA-256 digests match prior 07fab9de private parity record, zero observed legacy delta. Native retained counts 24273, 24294, 24107, 24638 for USA, Europe, beta, Japan respectively, zero conflicts. Counts are candidates, not unique confirmed functions.
- Four new independent native --eh-frame-json executions: EABI64 and missing_section on every build. No declared FDE seed or change to inferred candidate inventory. Absence of named section is not proof of no embedded unwind data.
- M7.2 active Linux/peer/reference gates passed; final native M6 sanitizer baseline retained. Windows deferred.

No new private Zword execution (local Rust unavailable; no retail input uploaded), no new production tool execution or cross-build accuracy claim. Historical production crosswalk remains labelled historical. Private aggregate-only report kept separate from public repository; no raw ELF, game content or address list published. This is scoped regression acceptance, not full retail reverse-engineering acceptance. Remaining optional private peer observations require a local pinned Rust build or equivalent owner-controlled execution. Proceed to M9 boot provenance and final consolidation.
