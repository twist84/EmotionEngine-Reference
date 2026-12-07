# Phase I7 — Robustness

## I7.1 — Whole-reference ASan/UBSan

Separate optional Linux workflow `.github/workflows/sanitizers.yml` instruments all built C++23 standalone tools and CTest targets, then both installed/relocated and embedded consumers. CMake Debug with explicit -O1 -g1, -fsanitize=address,undefined, -fno-sanitize-recover=all, -fno-omit-frame-pointer, -fno-pie and -no-pie. Leak checking and halt-on-error enabled; no sanitizer suppressions. Non-PIE flags are sanitizer-run-only to avoid Linux randomized shadow mapping collisions; ordinary Release and package interface flags unchanged. Two parallel compile/test tasks, 300-second per-test bound and 60-minute job bound. Preserve source revision, toolchain, compile commands, manifest, build/test and consumer logs including failure diagnostics. Trigger only workflow changes or manual dispatch, not every ordinary push. This covers the reference's complete registered CTest and external consumer suite, not external peer binaries or all conceivable inputs. Initial execution pending. Next address actual defects before expanding bounded fuzzing.

Initial [sanitizer CI 47932920574](https://github.com/twist84/EmotionEngine-Reference/actions/runs/47932920574) running at checkpoint; structural validation 47932920623 passed. No sanitizer result yet.
