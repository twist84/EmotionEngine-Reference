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
