# R1 scalar ISA — scoped acceptance (2026-12-07)

Implementation baseline [5539484](https://github.com/twist84/EmotionEngine-Reference/commit/5539484941de802a87d07295ee82b86ff187a504). [Full library CI 47803138109](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47803138109) passed on Linux and Windows. The original Phase F, discovery and R3 acceptances remain unchanged.

| Stage | Delivered scope | Status |
| --- | --- | --- |
| R1.1 | Ordinary scalar arithmetic, logical, shift and HI/LO patterns | Accepted |
| R1.2 | Branches, jumps, traps, integer memory patterns and address projection | Accepted |
| R1.3 | MMI patterns, separate shift and PMFHL constraints | Accepted |
| R1.4 | COP0/COP1/COP2 scalar transfers, branches, TLB, CACHE and coprocessor memory | Accepted |
| R1.5 | Native word/provenance, inventory and explicit context API; separate opt-in JSON modes | Accepted |
| R1.6 | Integrated CI, exact-source local focused validation and private parity | Accepted |

## Verified inventory

| Metric | Result |
| --- | ---: |
| Scalar leaves and primary patterns | 267/267 |
| Individual patterns | 263 |
| Aggregate common-field patterns | 4 |
| EE-ISA / EE-VU provenance | 257 / 10 |
| ADDI appendix reconciliation | 1 |
| Missing primary | 0 |
| Selector conflicts / peer conflicts | 0 / 0 |
| Unclassified leaves / canonical mismatches | 0 / 0 |

Source artifact 16052496926 from the successful Linux job contains a tracked-source ZIP whose embedded comment exactly matches the implementation commit. GCC 14.2/Ninja Release strict local build of ee-disasm, ee_encoding_observation_tests and ee-elf passed. Five focused CTest checks passed: reference_encoding_observations, ee_encoding_audit_interchange, disasm_cli_ee, disasm_cli_vu and disasm_cli_reject_overflow. Full local CTest was not rerun; full CI Test steps and installed/embedded consumer steps passed both platforms. Actual inventory JSON SHA-256 52399d9abb482d5a70c7d2a5be55d4e511aa23bef8c8f9682d085d627b03af5e; local ee-disasm SHA-256 aa16626c6e4aa941d1a178b5921b41602c3dbfa3cd0ec7f42f52ab493cd14b1a.

## Private regression

Exact R3 baseline b225700f1da3673ea17cf3ed60ea50802698315c recovered from artifact 16046584436 and embedded ZIP comment verified. Both baseline and current ee-elf built locally with identical binary SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52, also matching the previously recorded R3 binary. All four original SDBZ ELF input hashes and the archived USA inventory pin matched the [accepted discovery pins](discovery-acceptance.md) and [private regression history](../analysis/sdbz-discovery-regression.md).

- Full seven-mode USA runner: all report fields equal except reference_revision, tool_sha256 and wall_ms_including_process_io; all twelve private residual sets exactly equal.
- USA, Europe, beta and Japan: sixteen native object-dispatch, vtable-evidence, vtable-families and pointer-assignment reports exactly equal.
- Four archive-independent review exports equal except reference_revision and tool_sha256.
- Comparison script reached its final ALL PARITY PASSED output before the enclosing shell timed out; separate hash command succeeded. No proprietary payloads or private reports committed.

## Evidence boundary

All current scalar decoder leaves have independent primary pattern evidence. CACHE, PMFHL and MFC0/MTC0 rows describe common fixed bits, not legality of every subfield. ADDI's contradictory diagram is reconciled against the appendix, not silently erased. Selected operand and caller-context observations remain separate from recognition and observed implementation support. Unknown or outside-pattern words do not establish reserved-instruction exception delivery. Physical timing, numerical behavior, cache and coprocessor event semantics and full hardware legality remain outside this acceptance. Existing disassembly and discovery interfaces and version-1 formats unchanged.

Next residual architectural milestone: R4 hardware interface evidence, followed by R2 and R5 as appropriate. No production repository change.
