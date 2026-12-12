# Expanded Unrealistic Engine Architecture Roadmap

## Design rule

The repository is a modular engine foundation, not yet a complete game engine. The expanded structure is a staged target. A module is accepted only when it contains working code, public contracts, tests, and documented dependencies.

## Implemented in this development increment

- `engine-variables`: typed variable definitions, constraints, revisions, immutable read snapshots, change callbacks, profile defaults.
- `engine-audio`: adaptive music state model, music context, stem target generation, tempo/bar timing, smoothed transitions.
- `tests/test_variables_audio.cpp`: registry validation and adaptive music behavior.

## Next dependency-ordered modules

| Priority | Module | Scope | Depends on |
|---|---|---|---|
| 1 | engine-input | action maps, input contexts, rebinding, gamepad abstraction | platform/core |
| 2 | engine-game | application/game lifecycle, player controller, game state | ECS/input/scene |
| 3 | engine-scene | world ownership, scene transitions, entity serialization | ECS/assets |
| 4 | engine-physics | rigid bodies, collision shapes, solver, character controller | core/ECS |
| 5 | engine-navigation | nav representation, A*, path queries | world/physics |
| 6 | engine-ai | perception, state machines, behavior trees, encounter director | navigation/game |
| 7 | engine-assets | importer, registry, dependency graph, hot reload | core |
| 8 | engine-audio runtime | backend, mixer, voices, streaming, spatial audio, decoding | platform/audio |
| 9 | engine-renderer backend | GPU device, swapchain, resources, shader pipeline | RHI/platform |
| 10 | engine-ui | layout, widgets, input navigation, HUD | renderer/input |
| 11 | engine-save | versioned save, migration, atomic persistence | scene/game |
| 12 | engine-tools | inspectors, variable editor, scene and audio authoring | all applicable modules |

## Variable framework contract

The registry is a control/configuration API. It publishes immutable snapshots for low-contention readers. Mutations and callbacks happen on the control thread. Audio and render callbacks must consume prebuilt snapshots or prevalidated command buffers; they must not call the registry's locking mutation API.

Current value types: bool, int64, double, string, Vec2, Vec3, Vec4, Color, EnumValue, Duration.

Current constraints: numeric minimum/maximum, finite-value validation, exact type matching, read-only definitions.

Not yet implemented: JSON/TOML parser, nested object schemas, curve/gradient storage, expression graph, automation lanes, network replication, hot reload watcher, GUI editor, atomic profile persistence.

## Adaptive music contract

The music director is currently a deterministic arrangement controller that outputs target stem gains and musical state metadata. It does not decode audio, open a device, play stems, or mix PCM. It is intentionally backend-independent.

Current features: 14 music states, context-sensitive intensity/tension, six stem gain targets, tempo/bar timing, transition identifiers, smoothed gain changes.

Not yet implemented: sample-accurate audio scheduler, beat/bar quantized transition execution, stem asset loader, MIDI generation, synthesizer, audio device backend, real-time mixer, spatial audio, music authoring GUI, offline rendered score output.

## Release discipline

Do not mark the overall engine or game complete until the actual runtime, GPU rendering, collision solver, playable campaign, audio playback, UI, save/load, and campaign acceptance tests are implemented and verified.
