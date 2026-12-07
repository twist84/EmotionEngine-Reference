# Phase H7 — Validation infrastructure

## H7.1 — Bounded deterministic parser mutation corpus

Independent synthetic cases only; no game assets, peer implementation or captured bytes. Existing parsers and public contracts unchanged.

- GIF: all four FLG values, all sixteen raw NREG values, NLOOP 0–8, both EOP values (1152 configurations). Every prefix from zero to exact extent: 291968 framing checks. Independent payload-size calculation by format, correct NREG=0 and odd REGLIST rounding, exact next offset and EOP, distinct end/truncated-tag/truncated-payload errors.
- ELF32/MIPS: independent 100-byte executable with one PT_LOAD, 101 prefix lengths with exact complete-input expectation; all 800 single-bit mutations. Accepted parses must return file-backed spans with correct extent and offset and reject out-of-range table indices. Mutations that remain valid are not treated as failures. No full ELF grammar, section-rich, extended numbering, or multi-bit mutation coverage claim.

CTest `reference_bounded_mutation` uses existing strict target setup. Exact tracked-source baseline archive 16087216572 comment fa69d4a0aad67879d441f6c5de27889123bfba03 verified. Local GCC 14.2/Ninja Release focused 1/1 passed; separately built the same test with -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer and strict warnings, execution exited zero with no sanitizer reports. Git blob hashes of new test and CMake match local files. New integrated CI pending. No change to shared inspection or reason for new private ELF parity run in this test-only batch.

Next: expand bounded malformed-format corpus (VIF, DMA, VUTR, section-rich ELF/debug formats); then multi-oracle and evidence coverage. Sanitizer run is scoped to this test and does not establish whole-library memory safety.
