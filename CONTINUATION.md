# Current continuation

Read [AGENTS.md](AGENTS.md) first. Work directly on main; verify live HEAD before writing. See [documentation history](docs/history/README.md) for immutable earlier checkpoints.

## Accepted checkpoint — 2026-12-08

Original A–F, discovery stages 0–7, R1–R5, [G](docs/validation/phase-g-acceptance.md), [H8](docs/validation/phase-h-acceptance.md) and [Phase I (I1–I9)](docs/validation/phase-i-acceptance.md) are accepted within their documented scopes.

- Last tested revision [de31088](https://github.com/twist84/EmotionEngine-Reference/commit/de31088f10c227ff17699c04765b76e17c03a126), final [Linux/Windows 48017990271](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990271): 134/134 CTest, 816/816 historical integer rows and both package consumers per platform. Both platform gates passed at that revision. Owner deferred the Windows matrix on 2026-12-08; Linux remains active and Windows-specific steps are retained.
- Package 0.1.0; C++ interface, interchange and source schema 1. All 141 include and seven CLI source blobs unchanged from I6.12; last measured local legacy ee-elf SHA-256 cd92ea27f69c477d6b251ac4b25d5a203524701ee2e13b3ad11d4c98d9b14d52. No fresh binary measurement implied.
- I1 rendered GS evidence accepted within scope; I2 four public compiler pipelines passed; I5 249,472 mathematical/native cases; I6 five actual peers; I7 original 350,000 and additional 150,000 bounded fuzz executions, refreshed 134-test sanitizer gate; I8 historical evidence independently verified. See the acceptance report for artifact identities and limitations.
- [CI policy](docs/validation/ci-cache-policy.md): all 17 workflows modernised; warm Linux ccache 101/101, historical GCC/binutils restored with exact inventories. Warm Windows/modern GCC/LLVM/QEMU cache measurements are optional maintenance; final Windows cold build and consumer validation passed.

## Next action — Phase J (authorised)

Phase I remains accepted; [Phase J](docs/roadmap.md#phase-j--extended-consolidation) authorised. [J1 inventory](docs/analysis/phase-j-source-audit.md): ten exact pins, hpsx64/naken_asm unresolved. [J2.2 BozoEngine](docs/analysis/phase-j-discovery.md#j22--actual-bounded-discovery-comparison) eight fixtures verified; [J2.3 signature controls and J2.4 scoring](docs/analysis/phase-j-discovery.md) accepted within bounded scopes. [J3.2 schedule checker](docs/analysis/phase-j-vu-scheduling.md) passed final native revision e6063e1: Linux [48024078599](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48024078599) 136/136 CTest, 816/816 historical rows, both consumers; sanitizer [48024078641](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48024078641) 136/136 and both consumers. Peer workflow retrieval-only repair aa80ff2: [48024450490](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48024450490) passed, seven signature pairs and four name controls, downloaded artifact independently verified. Windows deferred by owner; no fresh Windows pass.

J3.3 optional pinned Oxide/OpenVCL compiler workflow and original bounded assembly comparisons added; J3.4 native modulo schedule checker and finite issue-window projection added. Initial modulo revision 8e2c3dd passed integrated and sanitizer gates. Both pinned compilers built; first comparison failed because Oxide requires attached output option before input. OpenVCL produced valid outputs for three fixtures. Corrected invocation queued; latest fixed-stride validation pending. J2 fixed-stride direct code-address lexical projection added with native tests; no inferred range or ownership. Next: inspect actual output and artifacts, repair failures; web-recomp overlay/feedback executable controls. Extend compiler fixtures to loop/implicit-resource cases only with explicit evidence. Preserve [I residuals](docs/analysis/phase-i-residual-ledger.md), no proprietary compiler or new hardware requirement, no production changes.

## Validation and private inputs

If local Git access is unavailable, use an exact tracked-source CI archive and verify its embedded Git revision and available artifact digest before building. Prefer GCC 14.2/Ninja Release. Recheck ee-elf parity after shared inspection changes; use private inputs only if required and verify pins. [Private regression procedure](docs/analysis/sdbz-discovery-regression.md) records seven-mode USA report, twelve residual sets, sixteen static reports and four consumer exports across four pinned executables. Never publish proprietary executables, captured code or private address inventories.

No production repository changes, mandatory third-party dependencies, licence selection or upstream submissions.
