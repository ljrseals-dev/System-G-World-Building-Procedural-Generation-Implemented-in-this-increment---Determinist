# Engine Workspace

A modular C++20 3D game-engine foundation with a headless, deterministic development path. The repository is deliberately documented so offline LLMs and coding agents can continue engineering work without network access or prior conversation history. The current build includes twelve compiled engine modules and a deterministic Null rendering backend; it is not yet a complete desktop or GPU-rendering engine.

- **Project version:** 0.1.0
- **Language:** C++20
- **Build system:** CMake 3.20+ (CMake Presets require 3.21+)
- **Primary workflow:** GCC/Clang, CTest, optional AddressSanitizer and UndefinedBehaviorSanitizer
- **Runtime posture:** headless-capable; no telemetry subsystem or runtime LLM dependency

## Current implementation status

| Module | Current implementation | Boundary |
|---|---|---|
| `engine-core` | Math, linear/pool/ring allocators, worker job system, fixed-step clock | Core foundation |
| `engine-ecs` | Generational entities, sparse-set component storage, transform hierarchy/propagation | ECS foundation |
| `engine-rhi` | Resource descriptions, host-visible buffers/textures, command recording, swapchain state, device API, deterministic Null backend | Null backend only; no native GPU backend |
| `engine-renderer` | Camera matrices, dependency-ordered render graph, frame recording and RHI submission | Headless submission; no visible rendering |
| `engine-physics` | AABB overlap/ray tests, median-split BVH broad-phase queries, basic force/velocity integration | No full collision solver |
| `engine-assets` | Validated mesh data and versioned, checksummed little-endian binary mesh serialization | No glTF/OBJ/other interchange importer |
| `engine-editor` | Panel state, generational entity selection, profiler sample aggregation | State/model layer; no graphical editor UI |
| `engine-sprites` | RGBA and Indexed4 textures, palette cycling, sprite atlases/animation, CPU compositing, lossy character-art baking | CPU reference compositor; no GPU sprite backend |
| `engine-cinema` | "Modern Cinema" nine-stage CPU pipeline: texel-snapped multiplane parallax with sky-row atmosphere, G-buffer from alpha edges, normal-mapped deferred lighting, raymarched HG volumetric fog, anamorphic bloom, golden-angle DOF, 8x8 block-mapped System-G warp, film grain; procedural plates | CPU reference only; no GPU shader backend, single-threaded |
| `engine-animation` | Migrated spring, Verlet chain, two-bone IK, boids, cartoon, foot placement and procedural-noise algorithms; includes an ECS SpringMotion adapter | Legacy `pa` math/API compatibility; not every algorithm is yet wrapped as an ECS component |
| `engine-postprocess` | ACES tone mapping, bloom, color grading, coefficients and preserved HLSL reference; validated CPU image path and render-graph adapter | CPU reference only; HLSL is not executed by Null RHI |
| `engine-mcp` | Model Context Protocol server core (JSON-RPC over newline-delimited messages), schema-validated tools with Read/Write/Execute access control, and a `cinema_*` toolset that lets any MCP client, including local/offline models, build and render Modern Cinema scenes with undo | stdio transport only; no HTTP, no authentication, no resources or prompts; cloud and offline-model behaviour not tested against real models |

These modules are compiled targets, not merely roadmap labels. The repository also includes independent CTest executables, a 120-frame headless scene integration test with CSV diagnostics, a headless smoke sample, `engine_unrealistic_showcase`, and nine focused Unrealistic Engine examples under `samples/unrealistic/`. The sprite test verifies pixel output and lossy Indexed4 character-art conversion.

## Build and test

### Recommended: CMake Presets

CMake 3.21 or newer is required for the checked-in presets. With Ninja installed:

```sh
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```

The other supported presets are:

| Preset | Purpose |
|---|---|
| `debug` | Debug build, tests and headless sample enabled |
| `debug-sanitized` | Debug build with AddressSanitizer and UndefinedBehaviorSanitizer |
| `release` | Optimized Release build, tests and headless sample enabled |

Run the same configure/build/test sequence with `debug-sanitized` and `release` as the preset name.

### Direct CMake configuration

For CMake 3.20 or newer, configure without presets:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Enable sanitizers through the project options when using a compatible compiler:

```sh
cmake -S . -B build-sanitized -DCMAKE_BUILD_TYPE=Debug \
  -DENGINE_ENABLE_ASAN=ON -DENGINE_ENABLE_UBSAN=ON
cmake --build build-sanitized --parallel
ctest --test-dir build-sanitized --output-on-failure
```

Useful options:

- `ENGINE_BUILD_TESTS` (default: `ON`)
- `ENGINE_BUILD_SAMPLES` (default: `ON`)
- `ENGINE_ENABLE_ASAN` (default: `OFF`)
- `ENGINE_ENABLE_UBSAN` (default: `OFF`)
- `ENGINE_ENABLE_TSAN` (default: `OFF`)

Run the integrated Unrealistic Engine sample with `./build/samples/engine_unrealistic_showcase` after building. Focused demonstrations are built as `unrealistic_01_procedural_character` through `unrealistic_09_headless_integrated_scene` in the build's `samples/` directory. See [Migration Audit](docs/MIGRATION_AUDIT.md) for the source-to-destination matrix and compatibility decisions.

See [Build Configuration](docs/BUILD_CONFIGURATION.md) for the preset workflow and [Implementation Status](docs/IMPLEMENTATION_STATUS.md) for verification evidence and limitations.


# System G — World Building & Procedural Generation

## Implemented in this increment

- Deterministic terrain sampling from a 64-bit seed.
- Multi-octave smooth value noise with configurable frequency, persistence,
  lacunarity, amplitude, and octave count.
- Terrain chunks with configurable regular height grids.
- Finite-difference terrain normals.
- Temperature and moisture fields with a seven-value biome classification.
- Correct floor-based chunk addressing for negative world coordinates.
- Bounded square-region generation around a world-space position.
- Smoothed weather targets and a continuous world clock.

## Determinism and boundaries

Terrain output is deterministic for the same configuration and coordinates on
the same floating-point implementation. Cross-platform bit-identical output is
not promised because floating-point evaluation can differ between compilers and
architectures. Chunk generation is synchronous. Region radius is capped at 32;
terrain resolution is capped at 1025 to bound accidental allocations.

## Not implemented / not claimed

No GPU terrain mesh upload, renderer integration, asynchronous streaming,
LOD stitching, hydraulic/thermal erosion, vegetation scatter, water simulation,
destruction persistence, NPC/settlement population, world-event scheduler, or
save-file format is included in this increment. The weather and clock are
simulation data systems; they do not yet drive renderer lighting, audio, or
physics. Biome classification is a lightweight heuristic, not a climate model.

## Build and test

`engine-world` is a C++20 static library linked to `engine-core`.
`engine_test_world` exercises deterministic sampling, chunk addressing,
terrain bounds, region generation, weather progression, and day rollover.




## CI

The GitHub Actions engine workflow exercises Debug, Debug + ASan/UBSan, and Release configurations. Each configuration configures, builds, and runs CTest. A separate README validation workflow checks the documentation and offline-agent contract.

The main-branch verification recorded in [Implementation Status](docs/IMPLEMENTATION_STATUS.md) passed all three engine configurations and README validation. CI results are tied to the recorded commit and should not be interpreted as proof of features outside the implemented scope.

## Offline LLM and Coding-Agent Hardening

The LLM is a development agent operating against an explicit repository contract; it is not a required runtime subsystem of the engine. The project keeps the information needed for safe continuation in version-controlled files rather than relying on hidden conversation context or network services.

- [`llms.txt`](llms.txt) is the machine-readable entry index and reading order.
- [`AGENTS.md`](AGENTS.md) defines agent hard rules, module workflow, and verification requirements.
- [`docs/HEURISTICS.md`](docs/HEURISTICS.md) records offline engineering heuristics and failure modes.
- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) is the source of truth for module boundaries, phase gates, and locked conventions.
- Public headers and tests define the implementation contracts.

The hardening contract requires complete compilable changes, no stubs or TODO placeholders, data-oriented design on hot paths, strict compiler warnings, no unapproved heavy dependencies, offline operation, and tests at each phase gate. Agents must inspect the relevant headers and tests before changing a module, preserve the right-handed Y-up and [0, 1] depth conventions, and update documentation when implementation status changes.

This describes the existing development workflow. It does not claim that a hosted or local LLM runtime, model connector, or automatic code-writing service is shipped in the engine.

## Current limitations and next engineering gates

This repository is a **headless engine foundation**, not a completed desktop-rendering game engine. In particular:

- Only `Backend::Null` is available. Vulkan, Direct3D 12, Metal, and WebGPU backends are not implemented.
- There is no OS window creation, native presentation surface, GPU execution, visible triangle, shader pipeline, PBR lighting, cascaded shadows, or GPU culling.
- The renderer records/submits through the Null RHI path; it does not display graphics.
- The asset module serializes the engine's own binary mesh representation; interchange importers/exporters are not implemented.
- The editor is a state/model layer, not a dockable graphical application. Scene serialization and live code hot reload are not implemented.
- Physics provides broad-phase spatial queries and basic integration, not a full collision solver or production rigid-body simulation.

The next substantial engineering gates are a real platform/windowing layer, at least one native graphics backend with an end-to-end rendered frame, asset interchange import with hostile-input coverage, and deeper physics/editor implementations. Each gate must retain the offline-agent hardening rules and be marked complete only after implementation and repeatable tests demonstrate it.

## Project documentation

- [Architecture and implementation contract](docs/ARCHITECTURE.md)
- [Dual-repository migration audit](docs/MIGRATION_AUDIT.md)
- [Validation report](docs/VALIDATION_REPORT.md)
- [Build configuration](docs/BUILD_CONFIGURATION.md)
- [Implementation and verification status](docs/IMPLEMENTATION_STATUS.md)
- [Sprite system contracts and bake pipeline](docs/SPRITE_SYSTEM.md)
- [Headless scene integration test](docs/SCENE_INTEGRATION_TEST.md)
- [Offline agent heuristics](docs/HEURISTICS.md)

## License

This project is licensed under the [MIT License](LICENSE).


## Expanded variable and adaptive-music foundations

The current development branch adds two real C++20 modules:

- `engine-variables`: typed configuration values, numeric validation, revisions, immutable read snapshots, and change notifications.
- `engine-audio`: a backend-independent adaptive music director that maps gameplay context into six synchronized arrangement-layer targets and exposes tempo/bar timing.

These modules are not a complete audio playback engine. The adaptive director does not yet decode or mix PCM, open an audio device, or execute sample-accurate stem transitions. See [Expanded Architecture Roadmap](docs/EXPANDED_ARCHITECTURE_ROADMAP.md) and [Repository Discovery Audit](docs/REPOSITORY_DISCOVERY.md).


## System G — World Building and Procedural Generation

The `engine-world` module adds a deterministic, seed-driven terrain kernel with
multi-octave value noise, terrain normals, temperature/moisture fields, biome
classification, chunk generation, negative-coordinate-safe chunk mapping,
weather interpolation, and a scalable world clock.

```cpp
engine::world::TerrainConfig config;
config.seed = 20261212;
engine::world::WorldManager world(config);
auto terrain = world.sample(120.0F, -340.0F);
auto nearby = world.generate_region({120.0F, 0.0F, -340.0F}, 2);
```

This is the first executable System G foundation. It does not yet claim GPU
terrain rendering, asynchronous streaming, erosion, vegetation placement,
water simulation, destruction, NPC population, or durable world save files.
Those remain subsequent System G increments and require integration with
rendering, physics, assets, and gameplay systems.
