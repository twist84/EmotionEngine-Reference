# G5.1 — GS repeated-capture evidence

Pinned [libgpu2 89c9c4d5](https://github.com/aap/libgpu2/tree/89c9c4d5dccf90d890ed26d635c4b70e2b60014a) and [paraLLEl-GS cc6184af](https://github.com/Arntzen-Software/parallel-gs/tree/cc6184af7e0c03da603045ca371ffa5dae9b0655). Inspected 2026-12-07. Reference only; libgpu2 identifies reconstructed proprietary Sony reference code. No implementation or capture bytes imported.

## Reported physical experiment

[libgpu2 doc/HARDWARE.md](https://github.com/aap/libgpu2/blob/89c9c4d5dccf90d890ed26d635c4b70e2b60014a/doc/HARDWARE.md) describes a 2026-09-02/03 campaign on DTL-T10000; reported CSR 0x5508682c (chip ID 0x55, revision 0x08). 85 input frames, 51 bit-identical full 4 MiB VRAM outputs; remaining 34 reported small RGB differences. These are reported historical results, not independently replayed in this repository. Do not publish game-derived input streams, VRAM dumps or frame images.

The report describes six repeated runs of one identical stream. 143 words vary among samples; 125 of those had a model value matching at least one sampled value, 18 did not. Separately 60 stable differing words, reported one-channel +1 model difference. 203 words involved (143+60), not 203 stable model errors. 60 / 1,048,576 = approximately 0.00572% stable differing words for that comparison. Do not turn those per-capture counts into overall hardware accuracy. Reported blend/AA destination-read hazard and rounding-versus-truncation explanations remain hypotheses; exact input, complete raw output set and independence were not verified. The report's one orphaned PATH1 GIFtag example motivates explicit stream boundary/path context, not arbitrary tag reordering.

[paraLLEl-GS README](https://github.com/Arntzen-Software/parallel-gs/blob/cc6184af7e0c03da603045ca371ffa5dae9b0655/README.md), blob 98bdb8e039983f2e1ec4d4390ecd8555e91dcc43, describes independent Vulkan compute implementation, lack of claimed hardware-bitwise interpolation, uncertain AA1 and GS dump/stream-based development. Keep renderer policy, scaling and display processing separate from raw storage comparison. Further page tracker, swizzle and ordered transfer review remains G5.2.

## Independent raw comparison helper

`ee_reference/gs_capture_comparison.hpp`: compare caller-supplied aligned-length raw storage bytes for one candidate and 2–64 equal-sized captures (up to 4 MiB). Coordinates/origin and provenance are caller obligations. Partition each little-endian four-byte word into stable match, stable difference, varying with exact observed match, varying without an observed match. The first-sample difference count is retained separately; it is order-dependent and not the stable difference count. Exact membership is not a min/max envelope. Storage words are not automatically RGBA pixels. No inferred colour metric or claim about physical nondeterminism.

Native tests cover 256 finite one-word comparison tuples, full 4 MiB synthetic extent including final word, exact membership versus numeric interval, sample order and malformed input. No new hardware result or renderer implementation. CI pending. Existing GS transfer/address APIs and ELF inspection unchanged.

G5.1 validation: exact archive 16060762731 inner Git SHA 8cd23b815679a9931febd3fdf78095634ca3e1d9 verified; GCC 14.2/Ninja Release built all three new native targets, focused CTest 3/3 passed in 0.04 s. [Library CI 47824523745](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47824523745) Linux in_progress, Windows in_progress; structural CI 47824523868 passed. No newly observed physical evidence.

Final G5.1 Windows and Linux library CI 47824523745 completed successfully. No outstanding failure in that batch.

## G5.2 initial paraLLEl-GS address and hazard review

Pinned [swizzle_utils.h](https://github.com/Arntzen-Software/parallel-gs/blob/cc6184af7e0c03da603045ca371ffa5dae9b0655/gs/shaders/swizzle_utils.h#L329-L401), blob 0f6852bc4f6bd8062bb634a3e6c010408028bb06: divides raw page stride by two for PSMT8/PSMT4; adds raw block base before depth XOR 0x18, corroborating existing source-observed observe_gs_surface_pixel convention. Shader returns format-specific storage indices (e.g. 32-bit word index), not uniformly byte offsets. Compare normalized bit coordinates, not unlike units; no full swizzle differential performed yet. [page_tracker.hpp](https://github.com/Arntzen-Software/parallel-gs/blob/cc6184af7e0c03da603045ca371ffa5dae9b0655/gs/page_tracker.hpp#L39-L96), blob c06fd1d0429528806d96064276cd5968f8179f0e, separates 256-byte block sets and within-word masks, page-wide host timeline, cached textures and CLUT identities. [page_tracker.cpp](https://github.com/Arntzen-Software/parallel-gs/blob/cc6184af7e0c03da603045ca371ffa5dae9b0655/gs/page_tracker.cpp#L226-L344), blob 41198590879878f321f98ece509158c2a9116d82, separates copy/texture/framebuffer hazards and inserts a renderer flush for some missing TEXFLUSH cases. Atomics handle copy WAW in that implementation. These are peer renderer policies, not GS physical ordering or authorization to reorder operations. Next compare current exact storage-interval helpers with a bounded conservative block/bit-mask projection; preserve alias wrap and CLUT/timing separation.

### G5.2 storage footprints

Independent `gs_storage_overlap.hpp` constructs sparse sorted physical word masks from caller-normalized payload locations or bounded rectangles using existing source-observed address projections. Deduplicates repeated bits, exposes exact word masks, per-block union masks and 512 physical page block bitsets. Optional enabled mask is explicitly physical-word bits, not inferred FBMSK. Comparison counts common pages, blocks, conservative same-block union-mask candidates, common words and exact overlapping words/bits. Equal lanes in different words may create a conservative candidate without actual overlap; PSMCT24 and PSMT8H share words but not bits. Supports normalized wrap, combined depth XOR and cross-format aliases; no cache, event, rendering or reordering policy. Maximum 65536 input locations; invalid extents rejected. Synthetic test: 169 ordered format combinations against independent bit-array oracle, mask, duplicate, straddling, coordinate/base wrap, depth alias and invalid bounds. CI pending. Existing transfer/address/ELF source unchanged.

G5.2 storage footprint exact source artifact 16067500418, inner Git SHA 82d069609bd665d93e03f6d4fa9762f14a3c5373 verified; GCC 14.2/Ninja Release focused GS CTest 3/3 in 0.15 s. Library CI 47835927763 pending final inspection.

### G5.2 isolated actual peer comparison

Added a dedicated Linux workflow compiling the unmodified pinned paraLLEl-GS swizzle header separately from the native driver. Exact peer revision cc6184af7e0c03da603045ca371ffa5dae9b0655, data_structures.h blob 62882abf7d6cadc3fbd0ad71a120f83676059c15, swizzle_utils.h blob 0f6852bc4f6bd8062bb634a3e6c010408028bb06. Granite gitlink 16e7395f6a4858c1783dbf6f521f90b9d5f82ac5, muglm.hpp blob 5a0c5aff819e6d95d5971489a8aba477e2851bc2; verifies actual checkout and gitlink. Peer driver supplies an unrelated VkDeviceAddress type alias to compile shared data declarations without Vulkan, and normalizes format-specific index units to physical bit coordinates (high formats include payload shift). Test schedule sweeps every coordinate of six pages/configurations for all 13 supported formats, all 16384 base fields at four coordinates, and every raw stride at boundary coordinates across three bases. Compares exact raw rows, not hashes, preserves first difference and counts for every format. Odd/zero strides and coordinates are source-observed cases, not hardware legality. No external code copied or linked to the reference; no Vulkan runtime or dependency of ordinary CTest. CI pending. Physical correctness and renderer scheduling not inferred from agreement.

### G5.2 scoped validation checkpoint

Exact tracked-source archive 16067675839 inner SHA 200c544e2f8c6b783d7e22393c20756d8f5537b3 verified; local GCC 14.2 strict driver build and comparator self-control passed all 1,223,680 rows (harness only, not peer evidence). Actual isolated peer workflow [47836471050](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47836471050), job 146688624964, completed successfully. The job verified pinned revisions/blob identities, built both independent executables, and compared each normalized coordinate and payload width exactly. Results:

| PSM values | Cases per format | Combined exact |
| --- | ---: | ---: |
| 00,01,1b,24,2c,30,31 | 80,896 | 566,272 |
| 02,0a,32,3a | 93,184 | 372,736 |
| 13 | 117,760 | 117,760 |
| 14 | 166,912 | 166,912 |
| Total | | 1,223,680 |

Zero discrepancies. 331,776 page-sweep cases (six configurations), 851,968 full base-field sweep cases, 39,936 stride-boundary cases. Includes repeated coordinate cases across schedules; not 1,223,680 independent hardware observations. No address-model change warranted. Library CI 47835927763 Linux passed, Windows passed (Linux 91/91 plus package consumers); 47836471072 Linux in_progress, Windows in_progress. Existing GS address/transfer and ee-elf inspection sources unchanged. Scoped storage/surface-address comparison complete; renderer publication, TEXFLUSH, transfer and physical rasterization claims remain separate. No new game or hardware tests performed.
