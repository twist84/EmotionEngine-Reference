# Bounded GS transfer reference (F3)

Evidence is source-model and synthetic, not new physical GS measurement. Pinned PCSX2 ed0665a5cbd3166bd9b1b5a4a50d5f7722b7f880, GSLocalMemory address/read/write observations and GSState.cpp 2282–2317, 2907–3275. See [device notes](devices.md) for links and prior provenance. No peer code or tables imported.

| Topic | Bounded reference | Remaining evidence |
|---|---|---|
| Addressing | 13 pixel-format geometries, independent page permutations, raw block/width coordinates and normalized 4 MiB wrap | Physical zero/odd-width behaviour, unwrapped intermediates, PSGPU24 and noncanonical formats |
| Payload | Little-endian exact 4/8/16/24/32-bit fields, high nibble/byte, unrelated bit preservation | CLUT/TEXA and colour conversion not raw payload operations |
| Local copy | Nominal DIRX/DIRY order, equal payload width, actual bit overlap and repeated destination detection | Physical buffering, page-dependent overlap, conversion between unequal widths |
| Overlap | Default reject; explicit nominal-order and source-snapshot candidates | No chosen hardware policy; peer heuristic is not a silicon result |
| Host transfer | Logical contiguous payload, increasing X/Y, explicit fragmented upload and snapshot download, terminal nibble handling | FIFO/HWREG, qword padding, BUSDIR, physical partial publication and read padding |
| Control | Explicit begin, completion and cancel; move-only staged stream | Real TRXDIR deactivation, mid-transfer register rewrites and abort/flush behaviour |
| Scheduling | Caller owns storage, packet acceptance and synchronization | GIF PATH ordering and DMAC completion not implemented here |

Execution requires exactly 4 MiB of caller-owned VRAM and nonzero integral page stride on active sides. Raw address projections can describe more cases than executable transfers. Bounded plan defaults to 65536 pixels; no timing claim. Repeated destination bits reject instead of guessing final priority. Local-copy policies are distinct models. Host upload commits only after complete logical payload; physical partial writes and cancellation are not inferred.

## Proposed hardware probes

- Record exact VRAM payloads for horizontal/vertical overlap in all four DIR combinations, within and across page boundaries, including distinct-base aliases and disjoint nibbles. Compare nominal sequential and full source-snapshot results without choosing the expected answer.
- Exercise 24-bit transfers split at byte/word/qword boundaries, 4-bit odd final pixel, widths across row/page boundaries, and host readback padding. Preserve original high bytes and unused nibbles in measurements.
- Test same-width high/low indexed copies, colour/depth alias and unequal-width copies with known raw words; separate raw conversion from colour interpretation.
- Observe TRXDIR=3, interrupted upload, register rewrite, partial read, and HWREG writes with inactive directions. Capture transfer state and raw memory after each boundary.
- Probe raw zero/odd strides, normalized coordinate/VRAM wraps and repeated physical destinations. Do not infer hardware legality from refusal.
- Record GIF/DMAC PATH and BUSDIR observation boundaries independently of payload correctness.

Keep raw descriptor values, console revision, data bytes and measured observation boundaries. No new hardware results are asserted by these fixtures. Global arbitration belongs to subsequent F3 work.

Scoped GS acceptance: [combined CI 47692888593](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47692888593) at 9aa489c passed Linux and Windows. Remaining probes above are residual evidence requirements, not failed reference tests.
