# G6.1 — ps2kit CodeWarrior overlay profile

Pinned [ps2kit f88f20d3](https://github.com/vs-sr-dev/ps2kit/tree/f88f20d367b325ee118aabb16996ae24f28e671c), inspected 2026-12-07. [mwo3.py](https://github.com/vs-sr-dev/ps2kit/blob/f88f20d367b325ee118aabb16996ae24f28e671c/mwo3.py), blob c10847c544b42818693d0a942f7538e99dbb856a, lines 1–75 (header and placement), 78–137 (entry candidates and host references), 140 onward (synthetic ELF view). Source-inspected profile; peer reports Extermination validation, not an independently reproduced retail result. No retail bytes or peer implementation copied.

## Raw profile

| Offset | Bytes | Peer interpretation |
| --- | ---: | --- |
| 0x00 | 4 | MWo3 magic |
| 0x04 | 4 | Overlay number (reported one-based) |
| 0x08 | 4 | Load address |
| 0x0c | 4 | Text byte size |
| 0x10 | 4 | Data byte size |
| 0x14 | 4 | BSS byte size |
| 0x18 | 4 | BSS start |
| 0x1c | 4 | Repeated BSS start |
| 0x20 | 32 | Original filename byte field |
| 0x40 | Variable | Text followed by data |

All numeric words are little-endian. The peer's text-coordinate interpretation is load+0x40, data follows text. Its prose BSS alignment formula is ambiguous about the header's contribution; its synthetic ELF view uses the stored BSS start and includes the header in its loaded image. Preserve the raw addresses independently of either inferred formula. Empty/multiple same-address host PT_LOAD entries are candidates for overlay reservations, not identity or simultaneous ownership evidence.

## Independent native reader

`ee_reference/mwo3.hpp` exposes `read_mwo3` for the bounded exact-length profile: 64-byte minimum, magic, widened size arithmetic and exact text/data extent. Raw filename field is retained with bounded prefix bytes (no lossy text decoding), including full-width nonterminated names. The placement query retains 64-bit half-open intervals and independent observations for repeated BSS agreement, 128-byte alignment, BSS after image, address-space fit and text alignment. Contradictory coordinates are returned explicitly; no ELF fabrication, loading, inferred entry point or relocation. Zero-length payload is structurally accepted, not proof of a valid historical overlay.

Directed native fixture: valid text/data/name, every truncated length 0–75, invalid magic, overflowed payload lengths, 32-byte nonterminated name, 32-bit address overflow, conflicting/overlapping BSS, misaligned text and empty payload. CI pending. Header-only addition; no existing ee-elf path changed.

## Next investigation

Peer entry seeds combine direct JAL, stack setup after return/delay and padding, and raw words/host references. Compare with existing bounded discovery; direct JAL uses PC+4 upper region, not the overlay start as a universal base. Do not treat an address shared across overlay variants as a confirmed function or ownership relation. Review MDEBUG PDR symbol value interpretation separately. Add optional native CLI/interchange and actual synthetic format validation before accepting G6.1; no retail inputs needed until shared ELF inspection or private parity conditions change.

G6.1 validation: [library CI 47823898782](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47823898782) Windows passed, Linux passed; structural CI 47823896297 passed. Exact archive 16062500169 commit 1c7d61717113636534d03d5b288c1a44e56f6e4a verified, GCC 14.2/Ninja Release focused 2/2 including G4.1. Rebuilt ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52 matches accepted baseline. No new private retail run. G6.1 native scope only; CLI and broader overlay analysis pending.

### G6.1 standalone CLI integration

Added `ee-mwo3 <overlay-file>` and reusable `mwo3_json.hpp`. Version-1 single-record JSON includes exact raw name bytes, separate file and candidate loaded half-open intervals, and independent placement diagnostics. 256 MiB input cap; malformed file exits nonzero without JSON. Contradictory placement is valid as raw evidence, not a loadable image. No existing `ee-elf` source or header dependencies changed. Actual CLI fixture checks deterministic output, full schema, high coordinates past 32-bit boundary, arbitrary bytes, malformed and missing input. CI pending; no retail format validation claimed.
