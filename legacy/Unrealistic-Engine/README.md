# Unrealistic Engine

**Header-only C++17 procedural animation + Unreal-class colour pipeline.**

Unrealistic Engine extends the [procedural-anim](https://github.com/ljrseals-dev/procedural-anim) toolkit into a real-time capable renderer with:

- **HDR frame buffer** (linear float RGBA)
- **Physically based exposure** (EV100 + compensation)
- **ACES filmic tonemapper** (Narkowicz approximation + full input/output matrices)
- **Bloom** (5-level mip chain, threshold + intensity)
- **Colour grading** (saturation, contrast, gain, gamma, optional 3D LUT)
- **Scene file loader** (flat text, zero dependencies)
- **Coefficient registry** for all procedural “interpersonal” / smoothing weights
- **HLSL post-process compute shader** ready for GPU backends

Everything remains pure C++17 / standard library only on the CPU path. The original procedural systems (squash & stretch, Verlet tails, boids, two-bone IK + pelvis) are preserved and composed via an Unreal-style `World → Actor → Component` runtime.

![viewport](docs/viewport.gif)

## Quick start

```bash
cmake -S . -B build && cmake --build build
./build/ue_viewport          # regenerates docs/viewport.gif
./build/ue_scene_viewer scenes/viewport.scene out.gif
./build/ue_pipeline_demo     # ACES + bloom demo GIF
ctest --test-dir build --output-on-failure
```

Or without CMake:

```bash
g++ -std=c++17 -Wall -Wextra -O2 -Iinclude examples/viewport.cpp -o viewport
./viewport
```

## New in v0.3 — Character Simulation

Full game-loop character with:

- **State machine**: Idle → Run → Jump → Land
- **Velocity-driven squash & stretch** + spring recovery
- **Optional Verlet scarf/tail** secondary motion
- Scene-loader support (`component Character ...`)
- Demo: `ue_character_sim` → `docs/character_sim.gif`

```cpp
auto& ch = actor.AddComponent<CharacterComponent>();
ch.inputX = 1.0f;          // driven by gameplay / AI
ch.wantJump = true;        // one-shot
// scaleX / scaleY / state / frameIndex available for rendering & VFX
```

## Architecture

| Layer | Headers | Role |
|-------|---------|------|
| `pa/` | `math.hpp`, `spring.hpp`, `chain.hpp`, `ik.hpp`, `boids.hpp`, `cartoon.hpp`, `foot.hpp`, `noise.hpp` | Pure procedural animation primitives |
| `eng/` | `core.hpp`, `components.hpp`, `canvas.hpp`, `gif.hpp`, `engine.hpp`, `scene.hpp` | Unreal-style World/Actor/Component, software renderer, GIF encoder, scene loader |
| `ue/`  | `tonemap.hpp`, `bloom.hpp`, `color_grading.hpp`, `render_pipeline.hpp`, `coefficients.hpp` | HDR → Bloom → ACES → Grade → Gamma pipeline + tunable coefficients |

```cpp
#include "ue/ue.hpp"
using namespace ue;

World world;
Actor& a = world.Spawn("Ball", {0, 5, 0}, 0);
a.AddComponent<BallComponent>();
// … tick, draw with Canvas, then:
std::vector<float> hdr = /* linear RGBA */;
RenderPipeline pipe;
RenderSettingsEx s;
s.bloom.intensity = 0.08f;
s.grading.saturation = 1.1f;
pipe.Process(hdr, w, h, s);   // in-place ACES + bloom + grade
```

## Colour pipeline details

1. **Bloom** – extract pixels above threshold, 2× downsample chain, additive upsample.
2. **Exposure** – `exp2(EV100 + compensation)`.
3. **ACES** – sRGB → AP0 matrix → Narkowicz curve → AP0 → sRGB matrix.
4. **Grading** – luminance-preserving saturation, contrast around 0.5, gain, gamma, optional trilinear 3D LUT.
5. **Display gamma** – 2.2.

The HLSL compute shader in `shaders/post_process.hlsl` mirrors the CPU path for future GPU backends.

## Coefficient registry

All tunable procedural weights live in `ue::CoefficientRegistry` so they can be exposed to tools or exhaustively searched:

```cpp
auto& c = DefaultCoefficients();
c.tail_damping = 0.985f;
c.flock_sep_weight = 1.5f;
c.walker_ik_smoothing = 0.2f;
// …
```

## Scene files

See `scenes/viewport.scene`. Statements are `world`, `render`, `view`, `actor`, `component`. Unknown keys or types fail loudly.

## License

MIT (same as the upstream procedural-anim toolkit).

## Credits

- Procedural systems & engine layer: [ljrseals-dev/procedural-anim](https://github.com/ljrseals-dev/procedural-anim)
- ACES matrices: AMPAS aces-dev
- Narkowicz filmic approximation (2016)
