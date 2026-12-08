# Repository instructions

These instructions apply throughout EmotionEngine-Reference. They are enduring project rules, not a list of pending tasks. Read [CONTINUATION.md](CONTINUATION.md) for the current handover and [docs/roadmap.md](docs/roadmap.md) for priorities.

## Scope

- Build an independent, reusable reference for the PS2 Emotion Engine: R5900/COP0/COP1/COP2, VU0/VU1, related hardware, executable and debug formats, static analysis and independently testable behaviour.
- Prefer standalone C++23 reference components, machine-readable metadata and optional consumer interoperability. Do not turn this into an emulator, a recompiler, or a mandatory production dependency.
- Do not modify the related production repositories ([parent](https://github.com/twist84/MIPS-To-LLVM-IR-To-C), [R5900](https://github.com/twist84/R5900-LLVM-IR), [R3000A](https://github.com/twist84/R3000A-LLVM-IR)) as part of this work.
- Do not select a repository licence or submit external issues/PRs without explicit owner approval. Local reproducible reports are allowed.

## Engineering and validation

- Use C++23, Allman braces, snake_case, `c_` class prefixes, `s_` structure prefixes and `m_` member prefixes.
- Maintain warnings-as-errors on Linux and Windows, deterministic table generation, and existing public interfaces unless a compatibility change is justified and documented.
- Add directed positive, negative and malformed-input tests where applicable. Test actual CLI interchange as well as library functions; keep installed and embedded package consumers working.
- Reuse serializers and native library interfaces; avoid parsing human-readable output or introducing unnecessary JSON dependencies. Preserve existing human-readable modes.
- Treat package, C++ interface, interchange and source schema versions as separate contracts. Preserve version-1 compatibility or explicitly document/version a breaking change.
- Keep raw words, offsets, coordinate spaces, units, provenance, unknowns and conflicting observations explicit. Represent 64/128-bit values losslessly for JSON/JavaScript consumers; preserve arbitrary ELF name bytes losslessly.
- Do not equate selector matches, architectural legality and implementation support. Keep model storage ordering separate from architectural lane semantics.
- Use bounded static analysis and validate unique executable file-backed mappings against all overlapping PT_LOAD memory ranges. Do not automatically infer function ownership, GP selection, complete reachability or safe memory-access fusion from provisional candidates.
- For VU images, preserve unknown slots, unit, upload order, wrapping and launch identity; MSCNT needs runtime TPC evidence. Do not treat a non-cryptographic fingerprint alone as exact code identity.
- Keep ordinary ELF relocations distinct from Sony raw relocation observations; do not invent DVP placement or repair stale MDEBUG offsets heuristically.

## Evidence and rights

Follow [evidence policy](docs/evidence.md), [source catalogue](docs/sources.md) and [discrepancy ledger](docs/discrepancies.md).

- Distinguish primary specifications, actual hardware observations, historical recorded results, source-inspected emulator behaviour, disassembler/decompiler modelling assumptions, independent models, synthetic tests and provisional discovery candidates.
- Cross-implementation agreement is corroboration, not hardware proof. Do not revive withdrawn findings (in particular the BC2FL/BC2TL delay-slot ordering claim withdrawn from EE-019).
- Prefer direct primary-manual review for architectural claims; record title/revision, printed page and section. Preserve separate implementation and hardware observations. See the [manual audit](docs/isa/primary-manual-audit.md).
- Record exact source revisions and locations for new observations; do not silently advance pinned baselines.
- Independently implement supported facts and format interpretations; do not copy third-party implementation code. Do not redistribute proprietary manuals, SDK materials, BIOS, retail executable contents, captured proprietary microcode or other unlicensed material.
- Upstream discrepancy reports must identify the pinned revision, file/line locations, minimal synthetic reproduction where possible, expected/observed behaviour, evidence strength, limitations and only justified corrections.

## Repository workflow

- Work directly on `main` unless the owner instructs otherwise. Verify current HEAD, tree and relevant existing changes before writing.
- Batch related work into atomic commits, avoid overwriting concurrent changes, and never force-update the branch. When using the GitHub connector, build a tree against the observed base, create a commit with that parent and update the branch with the expected prior SHA. On a mismatch, inspect the new HEAD before retrying.
- Continue autonomously through useful independent tasks while CI runs; inspect final results and repair genuine failures. Use meaningful periodic checkpoints rather than a fixed commit count; report progress and stop for review at coherent milestones, or earlier for a real blocker, missing permission or indispensable user resource. Do not require local user tests unless the work truly needs a retail executable, physical hardware, a live IDA/Ghidra installation or another unavailable resource.
- Linux is the active ordinary library CI gate. Windows matrix validation was temporarily deferred, restored, and deferred again by owner direction on 2026-12-08. Retain platform-specific steps, cache configuration and warnings-as-errors policy; change the active platform matrix only on owner instruction. Historical Windows passes remain valid only for their tested revisions. Optional Linux-only peer, sanitizer, fuzz and compiler/CLI acceptance steps retain their documented platform scope.
- Recheck available execution capabilities. If local Git/build access is unavailable, use the GitHub connector and CI as appropriate; never claim local tests ran when only CI did.
- Keep documentation, source catalogue, discrepancy ledger and roadmap current. Update CONTINUATION.md after meaningful batches and before handover, recording verified code baseline, CI evidence, completed work, outstanding work and blockers. Do not embed a self-referential commit SHA; identify the implementation commit being handed over and verify live HEAD when resuming.
- Keep the current continuation and roadmap concise: replace superseded status and next-action text instead of appending the same batch narrative to multiple files. Detailed source findings and test history belong in the appropriate domain audit and validation ledger. Preserve earlier checkpoints through immutable Git links in [documentation history](docs/history/README.md). Mark historical CI states as such; do not leave them as current instructions.

## Where to look

| Topic | Canonical reference |
| --- | --- |
| Project scope and navigation | [README.md](README.md) |
| Current handover | [CONTINUATION.md](CONTINUATION.md) |
| Priorities and acceptance | [docs/roadmap.md](docs/roadmap.md) |
| Provenance and source pins | [docs/sources.md](docs/sources.md) |
| Evidence classification | [docs/evidence.md](docs/evidence.md) |
| Known discrepancies and corrections | [docs/discrepancies.md](docs/discrepancies.md) |
| Native API, build, CLI, package and adapters | [docs/library.md](docs/library.md) |
| Versioned schemas | [docs/interchange.md](docs/interchange.md) |
| Data inventories and generators/validators | [data/README.md](data/README.md) and checked-in tables |
| Historical validation | [docs/validation/index.md](docs/validation/index.md) |
| Discovery and comparison details | [docs/analysis/](docs/analysis/) |
