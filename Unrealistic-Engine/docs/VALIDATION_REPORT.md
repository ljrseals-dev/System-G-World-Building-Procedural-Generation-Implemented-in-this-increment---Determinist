# Unified Engine Validation Report

**Date:** 2026-12-12  
**Compiler:** GCC 14.2.0  
**CMake:** 3.31.6  
**Language mode:** C++20, extensions disabled

## Verified

| Build configuration | Configure | Build | CTest | Showcase |
|---|---:|---:|---:|---:|
| Debug | PASS | PASS | 10/10 PASS | PASS |
| Release | PASS | PASS | 10/10 PASS | PASS |
| Debug + ASan + UBSan | PASS | PASS | 10/10 PASS | PASS |

The standalone submitted Unrealistic Engine archive was also configured and built independently; its original CTest suite passed 8/8. The foundation archive was configured and built independently before integration; its CTest suite passed 9/9.

## Integrated coverage

- Animation algorithms: spring, Verlet chain, two-bone IK, boids, squash/stretch, foot placement and procedural noise.
- ECS: `SpringMotion` component stored in the destination generational sparse-set Registry; local transform update and entity destruction tested.
- Post-processing: CPU ACES, bloom, color grading and LUT validation path; invalid input rejection is transactional.
- Render graph: post-process pass resource declarations and execution tested through the existing graph.
- Sprites: existing RGBA/Indexed4 renderer and animation retained; legacy immediate-mode Canvas facade compiles and is exercised.
- Runtime: all nine focused samples and the combined showcase executed successfully in Debug, Release and Debug ASan + UBSan; the headless scene exercises physics, ECS, render graph and Null RHI.

## Not run / not claimed

- ThreadSanitizer runtime.
- Clang, MSVC, Windows or macOS builds.
- GitHub Actions on the merged source tree.
- Native GPU backend, shader compilation/dispatch, visible rendering, windowing or presentation.
- Full rigid-body collision solver, graphical editor, scene interchange importer/exporter or GPU sprite backend.

## Interpretation

The merged project is a tested, modular, deterministic headless C++20 engine foundation. It is not a finished desktop/GPU game engine. The HLSL file is retained as a reference asset; all post-processing execution verified here is CPU-side. `engine-cinema` and `engine-postprocess` are separate reference pipelines with explicit scheduling, not an implicitly chained replacement.

## Reproduction

```sh
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug --parallel
ctest --test-dir build-debug --output-on-failure
./build-debug/samples/engine_unrealistic_showcase

cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure

cmake -S . -B build-sanitized -DCMAKE_BUILD_TYPE=Debug \
  -DENGINE_ENABLE_ASAN=ON -DENGINE_ENABLE_UBSAN=ON
cmake --build build-sanitized --parallel
ctest --test-dir build-sanitized --output-on-failure
./build-sanitized/samples/engine_unrealistic_showcase
```

## Expanded variables and adaptive music increment — 2026-12-12

Environment: GCC 14.2.0, CMake 3.31.6, Linux container.

| Configuration | Build | CTest | New adaptive music demo |
|---|---|---|---|
| Debug | Passed | 11/11 passed | Exit 0 |
| Release | Passed | 11/11 passed | Exit 0 |
| Debug + ASan + UBSan | Passed | 11/11 passed | Exit 0 |

The first combined sanitizer build/test shell command exceeded its execution window while running the existing MCP/cinema tests. A separate CTest invocation completed successfully with 11/11 tests. This was a command-window timeout, not a test failure.

The adaptive music demo prints target stem gains for six states. It does not emit or render audible PCM audio. No audio-device backend, decoder, real-time mixer, or sample-accurate transition scheduler is claimed.

Not run for this increment: Clang, MSVC, Windows/macOS builds, TSan, GPU backend validation, or GitHub CI.
