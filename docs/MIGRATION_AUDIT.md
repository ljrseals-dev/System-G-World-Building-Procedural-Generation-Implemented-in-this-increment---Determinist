# Dual-Repository Migration Audit

**Inputs:** `Unrealistic-Engine.zip` and `game-engine-docs-engine.zip`  
**Authority:** `game-engine-docs` architecture, build, module, and verification contracts  
**Integration language:** C++20  
**Audit status:** Source trees inspected; baseline builds and tests executed; initial module integration implemented.

## Repository inventory

- Foundation archive: 134 entries; 10 compiled engine modules before this integration (`core`, `ecs`, `rhi`, `renderer`, `physics`, `assets`, `editor`, `sprites`, `cinema`, `mcp`).
- Unrealistic Engine archive: 53 entries; header-oriented animation, post-processing, Canvas/Actor/Scene implementation, eight examples, scenes, HLSL, and three test executables.
- The complete submitted Unrealistic Engine tree is retained under `legacy/Unrealistic-Engine/` as a non-default-build migration archive. It is not linked as a second active engine.

## Source-to-destination migration matrix

| Source | Destination | Treatment | Compatibility / verification |
|---|---|---|---|
| `include/pa/math.hpp` | `engine-animation/legacy/include/pa/math.hpp` | Preserved unchanged | Separate `pa::Vec3`/`pa::Quat`; no implicit ABI/layout conversion to `engine::core` |
| `include/pa/spring.hpp` | `engine-animation` | Preserved unchanged | Header algorithms compiled through C++20 module target |
| `include/pa/chain.hpp` | `engine-animation` | Preserved unchanged | Verlet chain test added |
| `include/pa/ik.hpp` | `engine-animation` | Preserved unchanged | Two-bone IK test added |
| `include/pa/boids.hpp` | `engine-animation` | Preserved unchanged | Flock update test added |
| `include/pa/cartoon.hpp` | `engine-animation` | Preserved unchanged | Squash/stretch test added |
| `include/pa/foot.hpp` | `engine-animation` | Preserved unchanged | Foot-placement test added |
| `include/pa/noise.hpp` | `engine-animation` | Preserved unchanged | Deterministic noise finite-output test added |
| `include/ue/coefficients.hpp` | `engine-postprocess` | Preserved unchanged | Scene defaults remain overrideable |
| `include/ue/tonemap.hpp` | `engine-postprocess` | Preserved unchanged | CPU ACES reference retained |
| `include/ue/bloom.hpp` | `engine-postprocess` | Preserved unchanged | CPU bloom reference retained |
| `include/ue/color_grading.hpp` | `engine-postprocess` | Preserved unchanged | LUT payload validated by adapter before processing |
| `include/ue/render_pipeline.hpp` | `engine-postprocess` | Preserved unchanged | Original order retained: bloom, exposure, ACES, grading, gamma |
| `shaders/post_process.hlsl` | `engine-postprocess/post_process.hlsl` | Preserved unchanged | Reference shader only; no GPU execution claim |
| `include/eng/canvas.hpp` | `engine-sprites/legacy/include/eng/canvas.hpp` (exposed by `engine-sprites/include/engine/sprites/canvas_legacy.hpp`) | Preserved with namespace aliases | Immediate-mode CPU debug drawing; distinct from texture sprite batching |
| `include/eng/components.hpp`, `engine.hpp`, `scene.hpp`, `core.hpp`, `eng.hpp`, `gif.hpp` | `legacy/Unrealistic-Engine/` | Preserved, not activated | Legacy Actor/Component/World model overlaps the destination ECS and is not a second active runtime |
| `examples/*`, `scenes/*`, `tests/*`, original CMake and docs | `legacy/Unrealistic-Engine/` | Preserved | Original C++17 baseline built and tested independently; new unified showcase uses shared APIs |

## Duplicate and overlap decisions

1. **Math:** Both repositories have vector/quaternion math. `engine-core` remains authoritative for engine-wide transforms, camera and projection. `pa` math remains namespaced and source-compatible for migrated algorithms. Only explicit vector component conversion is used by the ECS spring adapter; quaternion memory layouts are not reinterpreted.
2. **ECS:** The destination's generational sparse-set Registry is authoritative. The old `eng::World` and `eng::Component` runtime is retained only in the migration archive to avoid a competing lifecycle.
3. **Canvas and sprites:** `engine-sprites` remains the authoritative texture/atlas/animation/compositing system. `eng::Canvas` is retained as an immediate-mode CPU primitive/debug canvas, exposed through compatibility aliases; it is not a second texture sprite renderer.
4. **Rendering:** `engine-renderer::RenderGraph` and `engine-rhi::Backend::Null` remain authoritative. The new post-process adapter registers declared `scene.hdr` read / `scene.ldr` write dependencies and executes the CPU reference callback.
5. **Cinema:** Existing `engine-cinema` remains a separate nine-stage CPU reference pipeline. It is not silently replaced by or merged with the Unrealistic Engine's ACES/bloom/grading pipeline; both can be scheduled explicitly and are independently testable.
6. **Physics:** Existing `engine-physics` AABB/BVH and rigid-body integration remain authoritative. The old cartoon ball/physics example is preserved; no full solver is inferred.
7. **Assets/editor:** Existing binary mesh serializer and editor state model remain authoritative. Legacy scene/actor abstractions are not silently substituted for them.

## Convention audit

- C++17 source is compiled as part of the C++20 workspace; no new external dependencies are introduced.
- The foundation's right-handed, Y-up, column-major, [0,1] depth convention remains locked.
- The migrated animation algorithms use Y-up defaults and right-handed cross products. They do not define a projection matrix or an alternate matrix convention.
- The legacy Canvas maps world Y upward to screen Y downward, which is a raster-coordinate transform, not a world-coordinate convention change.
- `pa::Quat` stores `w,x,y,z`; `engine::core::Quat` stores `x,y,z,w`. The integration does not reinterpret or memcpy between them.
- The legacy RenderPipeline is CPU-only and in-place. The engine adapter validates image dimensions, RGBA payload size, settings and LUT extent, processes a copy, and commits only on success.

## Build/test baseline before integration

- Foundation archive: GCC 14.2.0, CMake 3.31.6, Debug configure/build passed; 9/9 CTest tests passed.
- Unrealistic Engine archive: GCC 14.2.0, its supplied CMake configuration, Debug configure/build passed; 8/8 CTest tests passed.
- These are archive baselines. They are distinct from post-integration verification, which is recorded in `IMPLEMENTATION_STATUS.md`.

## Known integration limits

- Animation algorithms remain namespaced `pa` compatibility APIs; they are not rewritten into engine-core vector/quaternion types.
- The ECS adapter currently provides `SpringMotion` as a concrete lifecycle integration. Other algorithms are directly callable and may be wrapped in additional ECS components in later phases.
- Post-processing is CPU reference execution through the render graph. The HLSL file is not compiled or dispatched by the Null RHI.
- The legacy Actor/World runtime is archived rather than ported. Use `engine::ecs::Registry` for new engine code.
