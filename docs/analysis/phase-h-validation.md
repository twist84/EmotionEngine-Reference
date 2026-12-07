# Phase H7 — Validation infrastructure

## H7.1 — Bounded deterministic parser mutation corpus

Independent synthetic cases only; no game assets, peer implementation or captured bytes. Existing parsers and public contracts unchanged.

- GIF: all four FLG values, all sixteen raw NREG values, NLOOP 0–8, both EOP values (1152 configurations). Every prefix from zero to exact extent: 291968 framing checks. Independent payload-size calculation by format, correct NREG=0 and odd REGLIST rounding, exact next offset and EOP, distinct end/truncated-tag/truncated-payload errors.
- ELF32/MIPS: independent 100-byte executable with one PT_LOAD, 101 prefix lengths with exact complete-input expectation; all 800 single-bit mutations. Accepted parses must return file-backed spans with correct extent and offset and reject out-of-range table indices. Mutations that remain valid are not treated as failures. No full ELF grammar, section-rich, extended numbering, or multi-bit mutation coverage claim.

CTest `reference_bounded_mutation` uses existing strict target setup. Exact tracked-source baseline archive 16087216572 comment fa69d4a0aad67879d441f6c5de27889123bfba03 verified. Local GCC 14.2/Ninja Release focused 1/1 passed; separately built the same test with -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer and strict warnings, execution exited zero with no sanitizer reports. Git blob hashes of new test and CMake match local files. [Linux CI 47882372618](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47882372618) passed. No change to shared inspection or reason for new private ELF parity run in this test-only batch.

Next: expand bounded malformed-format corpus; then multi-oracle and evidence coverage. Sanitizer run is scoped to this test and does not establish whole-library memory safety.

## H7.2 — Transport and debug boundaries

Independent synthetic cases: 64 VIF command configurations (NOP, STMASK, STROW, STCOL, MPG, DIRECT/DIRECTHL and V4-32 UNPACK, four NUM encodings and IRQ both ways); 25792 complete/prefix checks, CL=WL=1 and DIRECT immediate=2 only. 160 DMA tag configurations (all eight IDs, QWC 0–4, IRQ and TIE both ways); 15520 capture-prefix checks for aligned flat addresses and empty return stack. Compare exact payload range and terminal state, not IRQ delivery. VUTR all 256 register indices and all 65536 16-bit memory patch addresses following independently constructed initial snapshots; assert acceptance or exact range failure and selected sticky-error behaviour. PS2GDB all 256 byte values at first hex position plus all 1440 incomplete lengths. Total 108800 cases excluding auxiliary assertions. No parser changes, no physical legality or timing inference.

Verified exact baseline tracked-source archive 16087464540 (843316880b2c3c0b565162e476f7e95acc567ad5). GCC 14.2/Ninja Release strict focused CTest 1/1 passed (0.12 s); same source standalone -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer with strict warnings executed successfully. Test and CMake blob hashes match local files. [Linux CI 47884074784](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47884074784) passed. Scope excludes multi-packet arbitrary mutation, section-rich ELF/DWARF/mdebug (covered separately below) and whole-library sanitizer coverage. Next section/debug-format extension, then H7.3 multi-oracle and H7.4 evidence coverage. No private ELF replay required.

## H7.2 — Section and debug-format extension

26,046 deterministic cases: 1,976 single-bit mutations and 248 prefixes of a synthetic 247-byte ELF32/MIPS section-backed object; 512 DWARF 1 block-length cases (forms 3/4, counts 0–255); 23,310 MDEBUG table-coordinate cases across nine known-stride tables (counts 0–8 and UINT32_MAX; offsets 0–257 and UINT32_MAX). Verify exact section ranges, absence of file-backed NOBITS/NULL, named DWARF section identity and coordinates, raw block prefix/payload separation, and last/one-past-end procedure/local/external-symbol bounds. MDEBUG absolute table offsets may lie outside its declared header section; this is intentional and not heuristic repair. The test checks accepted structural bounds, not semantic validity of every mutated object or unknown-stride table contents.

Local GCC 14.2/Ninja Release CTest 1/1 passed (0.00 s); standalone strict ASan/UBSan passed. Reused local verified 8433168 archive 16087464540 plus exact 923bcfd test and CMake changes; no intervening library/header change. New test and CMake blob hashes checked against local files. Integrated CI pending. No production, parser or public interface changes. Next H7.3 multi-oracle comparisons and H7.4 evidence coverage.
