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
