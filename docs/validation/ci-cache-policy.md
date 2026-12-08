# CI action versions and caching

Owner-authorised 2026-12-07. All 17 workflows upgraded at [84525f8](https://github.com/twist84/EmotionEngine-Reference/commit/84525f84c935b3e785cfee6cc0c827f1ad10bdaf). Verified latest stable releases and each action.yml Node runtime at implementation: checkout v7.0.1, setup-python v7.1.0, setup-go v7.1.0, upload-artifact v7.0.2, download-artifact v8.0.2, cache v6.1.0. All use Node 24. Keep Python 3.12 and existing peer revisions; Ubuntu 22.04 in legacy QEMU and DobieStation jobs is deliberate compatibility scope, not an action-runtime pin. Linux is the active ordinary library gate. Owner temporarily deferred, reinstated and deferred Windows again on 2026-12-08. Windows build/cache/test steps remain intact; fresh Windows validation is required after reinstatement. Historical passes are not fresh Windows evidence.

## Reusable build data

[Compiler caches 3cc4a9b](https://github.com/twist84/EmotionEngine-Reference/commit/3cc4a9b82ac7ac07658e5f3fd9a7a5edfbe17035), [native/Windows/QEMU caches 5ffde76](https://github.com/twist84/EmotionEngine-Reference/commit/5ffde760ab8af38a8ca4c305128b508415000d9d).

| Scope | Cached data | Invalidation |
| --- | --- | --- |
| Modern and historical GCC | Shared installed pinned binutils; independent modern GCC C/C++ installation and historical frontend binaries/headers | Exact host identity, build workflow/helper identity; pinned source verification each run |
| LLVM contributor/upstream | Separate staged llc/MC or Clang/MC binaries and available Clang resource files | Exact host, separate pinned workflow/helper identity |
| QEMU | Pinned Linux-user executable | Exact host/workflow/helper identity; source/gitlinks and CPU control checked again |
| Linux library, sanitizer, CMake peer builds | ccache objects, separate scopes, 512 MiB per scope, content-based compiler check | OS/architecture/image/tool versions; cross-revision restore prefix; ccache checks actual compiler inputs and flags |
| Windows library | Exact configured and compiled reference build directory, before CTest | Visual Studio installation version, image, architecture, workspace, CMake version and build input hashes; no partial restore |
| VCL | Go module/build cache, native CMake object cache where applicable | Go version and module input; native content checks |

Exact toolchain caches use a SHA-256 file inventory, file modes and symlink identities, keyed to the exact cache key. No prefix fallback for executable installations. The host fingerprint includes installed package versions and paths because these builds may embed them. Build caches are sealed and saved after successful compilation and before fixture execution, so a later fixture failure does not force rebuilding the compiler. A restored inventory mismatch fails closed; evict the bad key or revise cache policy rather than execute an unverifiable tool. This is an integrity check against the saved manifest, not independent attestation or hardware evidence. Runner image/package changes conservatively cause a new cache. GitHub cache retention/quota/eviction still apply; cache hits are not guaranteed.

Fresh source pin checks, native fixture inspectors, all fixture executions, comparison reports and ordinary CTest/interchange/historical validation remain required. Windows installed/relocated and embedded consumers build/test anew. Linux sanitizer uses its own ccache scope, and existing sanitizer flags/fuzz execution bounds are preserved. No captured fixture reports, CTest results, retail inputs or private files are cached. Go simulator keeps -count=1. Linux ccache reports hits/misses in logs; exact installations record key and manifest digest.

## Initial validation

- Structural [47946292903](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47946292903) passed; new original integrity test verified rejection of changed bytes, incorrect key, missing and additional files, and modified executable permissions.
- [VCL 47946292680](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47946292680) passed with Go cache hit (~13 MB restored), native ccache 3/3 cacheable calls, cold 3 misses, cache saved.
- [Iris 47946292764](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47946292764) passed with 11/11 cacheable calls, one intra-run hit, ten misses, cache saved.
- Action-only revision 16/17 passed, cache-enabled revision 12/13 passed; only historical GCC fixture alignment rejected. Both integrated platforms and sanitizer 134/134, both consumers; all other peers passed. Modern GCC, both LLVM, QEMU, Windows and historical GCC exact cache saves confirmed in logs.
- Historical repair [48017990174](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48017990174) restored exact binutils (70 entries, manifest f0a3787d528a02c42bb8afc48bfdc4bb164aa4cdc217d63119b90763530cde03) and historical GCC (14 entries, manifest 03e6ccbb400156428ffbd82184e3ebf2c222048427142919e4dae602efdc3072). No rebuild; 28/28 fresh fixtures. Runner log span 135.8s cold (failed fixture) versus 39.8s warm (all pass), not a controlled identical-input benchmark.
- Warm Linux 48017990271: 101/101 cacheable compile calls hit, 0 misses; 134/134 tests, 816/816 historical rows and consumers pass. Build-step-to-test-step log interval 129.6s cold vs 7.5s warm (94.2% reduction). This includes build dispatch overhead, not full job duration. Warm exact Windows/modern GCC/LLVM/QEMU reuse not yet directly observed. Final Windows 48017990271 at de31088 passed all 134 tests, 816 historical observations and both consumers; exact cache miss expected because fixture input changed, new cache saved. The cache API listing endpoint is unavailable through the current connector; verified saves/hits from job logs. Optional warm runs are maintenance, not an I9 blocker.

Do not conflate cached compiler reuse with a newly built binary or cached test evidence. This policy changes CI only; no public library, CLI, package or production repository changes.

- Linux-only matrix confirmation [48022572461](https://github.com/twist84/EmotionEngine-Reference/actions/runs/48022572461) at 7945032: 134/134 CTest, 816/816 historical rows, both consumers, 101/101 cacheable calls hit and no misses. Fresh validation executed; no Windows job scheduled.
