# Phase M9.1 — PS2 boot provenance scope and source review

2026-12-08. Source-inspected and primary-format review only; no new peer execution, retail image or native implementation in this batch.

## Evidence

Pinned Zword revision [13399e63690f8a15fdede1657a841b2aa420dcf6](https://github.com/sai2fast/zword/tree/13399e63690f8a15fdede1657a841b2aa420dcf6):

- [src/iso9660.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/iso9660.rs#L186-L359), blob f3a65cd0c741c8a8ae4968e9484816b7e7f2b498: layout detection, raw sector validation, dual-endian fields, directory records and bounded extents. Lines 388–478 select primary descriptor and root; 496–690 traverse bounded directories and mark noncontiguous/unsupported entries. Raw geometry, XA streams, pagination and extraction are not requirements for EE analysis.
- [src/iso9660/ps2_boot.rs](https://github.com/sai2fast/zword/blob/13399e63690f8a15fdede1657a841b2aa420dcf6/src/iso9660/ps2_boot.rs), blob 993e379e4755d2a63079eeedbebd37d742887fee: root configuration selection, one logical block limit, exact declaration line and offsets, case-insensitive cdrom0 path resolution, explicit version versus unversioned matching, ambiguity and unsupported outcomes. These are peer policy observations, not demonstrated BIOS rules.
- [ECMA-119, fifth edition, December 2024](https://ecma-international.org/wp-content/uploads/ECMA-119_5th_edition_december_2024.pdf), primary specification: visually reviewed printed pp. 9–11 (§7.7.2, §7.8.1–2), 16 (§8.2.4, §8.3.4), 17, 19 (§8.4–5), 25–27 (§9.4), 37–40 (§10.1, tables 8 and 10). Independently supports descriptor sequence from sector 16, sector-local directory records and padding, both-order numeric fields, extent LBA plus extended attributes distinct from file byte length, version numbers 1–32767 and flags for directory, associated and multi-extent records. §7.7.2 permits repeated recording of a primary descriptor; rejection of duplicates is a narrow policy, not a universal format validity rule. Prefer identical repeat acceptance and conflicting repeat ambiguity. ECMA-119 does not define SYSTEM.CNF/BOOT2 semantics.
- [PS2 Developer Wiki, SYSTEM.CNF](https://www.psdevwiki.com/ps2/index.php?title=System.cnf), secondary documented example of BOOT2 cdrom0 path syntax. Not primary BIOS evidence; do not infer firmware handling of duplicates, casing or version fallback.

## Native applicability

Complete tracked-tree listing at 92851ccb (715 entries, not truncated) identifies no existing ISO or SYSTEM.CNF reader. Existing [elf.hpp](../../include/ee_reference/elf.hpp) c_file::open consumes a span of executable bytes (lines 444–447), not a disc image. Retain that boundary: a metadata resolver may establish an exact caller-supplied image byte interval, which callers can separately pass to existing ELF inspection and identify by cryptographic digest. Disc path alone, a successful lookup, or ELF magic alone does not establish executable architecture, validity, exact content identity or actual firmware selection.

| Candidate | Decision |
| --- | --- |
| Cooked 2048-byte sectors, primary hierarchy, single volume | Implement minimal independent observation |
| Both-endian fields, descriptor terminator, root and directory record limits | Required |
| Root SYSTEM.CNF, exact declaration bytes/coordinates and BOOT2 path | Required |
| Unique component lookup, explicit version match, unversioned unique match only | Required; conservative ASCII case-insensitive policy, not BIOS emulation |
| Single contiguous ordinary file extent, attribute blocks accounted for | Required; retain record and data coordinates separately |
| Raw 2352-byte geometry, XA/audio, interleaving, multi-extent, alternate trees, multi-volume | Explicit unsupported or out of scope; no raw fallback |
| General extraction, pagination, mounting, firmware execution | Out of scope |
| Existing ELF/discovery/interchange contracts | Unchanged; optional additive library and separately named CLI only if useful |

## M9.2 implementation design

Prefer a standalone C++23 span-based observer consistent with the existing ELF API. No third-party code, Rust dependency, filesystem writes or full disc catalog. Inspect only the primary root and requested path directories; scan each relevant directory completely before selecting a unique record. Mark the observation as path-local, not whole-disc validity. Validate both-endian duplicates, record length, identifier padding, sector-local records, self/parent and bounded extent coordinates. Never follow dot segments or infer a missing version. Preserve raw identifier spelling and declaration offset/length; normalize ASCII separators and casing for comparison only. Use explicit absent configuration/declaration/target, malformed, ambiguous, unsupported and resource-limit outcomes; no chosen target on refusal. Treat associated, multi-extent, interleaved and unknown system-use metadata affecting selected mapping conservatively. Check descriptor and selected metadata/target overlap, range against both declared volume and input; distinguish record offset, extent LBA, data LBA and data byte interval. Do not claim mapping across unsupported sector layouts. Set explicit fixed limits for descriptors, path components, directory bytes, record counts and configuration bytes; a one-block CNF bound is an independent scoped resource policy.

Original synthetic controls: descriptor repetition/conflict and missing terminator; dual-endian mismatch; root and nested versioned target; unversioned unique/ambiguous; duplicate CNF and declaration; absent BOOT2/target; unsupported device and layouts; malformed paths and versions; record truncation, padding, cyclic/overlapping selected directories, attribute block offset and target range; exact coordinate slices and deterministic results. Test strict C++23 and sanitizer locally where available; integrated Linux, consumers and applicable CLI/peer controls before acceptance. No new private inputs required. No current evidence of complete filesystem validity, boot execution or BIOS selection equivalence.

## M9.2 — Initial independent native observer

Additive `include/ee_reference/ps2_boot.hpp` (local Git blob 0fed965c95ede44faaa98a87afc621986e94d8c7) and `tests/ps2_boot.cpp` (a5e7bed8795ec9846af53cbb5ce742d210a1a8ce). Original generated 32-sector image, nested directory, exact CRLF declaration and extended-attribute target mapping. Directed positive/refusal cases include unique unversioned match, explicit version miss, invalid version limits, malformed path and assignment, unsupported device, duplicate BOOT2 and unversioned target, identical/conflicting descriptors, dual-endian mismatch, multi-extent, overlap, truncated record/volume and unrecognized layout. Strict GCC 14.2 C++23 O2 and Clang 17 C++23 O1 ASan/UBSan focused fixture passed locally; no full local checkout/build (GitHub DNS unavailable). Integrated CTest registered, Linux and full sanitizer gates pending. Current API assumes caller-provided cooked layout rather than detecting all raw/mixed layouts; only selected extents checked for range/overlap, unrelated namespace and system-use data not interpreted. Zero-length selected extent refused; explicit versions compare exact spelling. Further directed controls and policy review remain in M9.3. No new CLI or schema.
