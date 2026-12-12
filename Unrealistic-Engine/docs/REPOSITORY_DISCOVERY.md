# ljrseals-dev Repository Discovery and Integration Audit

Date: 2026-12-12

## Discovery scope and evidence

The public GitHub profile is available at https://github.com/ljrseals-dev.
The profile page indexed by GitHub currently reports **146 repositories** (profile page metadata may be cached differently by search indexes). The web search index exposed the following relevant repositories and descriptions. This is a preliminary discovery audit, not a complete source-code/license audit of all repositories.

## Candidate inventory

| Repository | Publicly surfaced purpose | Initial classification | Proposed action |
|---|---|---|---|
| hush-daw | Offline-first C++ audio workstation; WAV/session core, clip editing, offline rendering, real-time mixer | Adapter / selective port | Inspect audio core and offline renderer; do not embed DAW application |
| hush-processor | C++20 deterministic real-time audio processing framework | Selective source port | Audit DSP primitives, callback safety, tests, license |
| hush-modules | Native C++ audio processing plugins/modules | Selective source port | Port individual effects behind engine DSP interfaces |
| hush-core | C++17 audio workstation core and modular native GUI | Research / selective port | Compare architecture; avoid duplicate GUI or DAW runtime |
| Crystal-Codec-Newton | C++20 audio driver and streaming codec | Research / adapter | Separate codec/streaming from OS-specific driver code; no driver in game runtime |
| Little-sQrt | BS.1770-4 / EBU R128 loudness, normalization and true-peak tool | Build-time tool / QA | Integrate as optional asset validation tool after source/license audit |
| symmetrical-pancake | HUSH v2.2.0 scan, validation, reconciliation artifacts | QA reference | Inspect audit schemas and validation reports; not runtime code |
| boy-scouts-agent-audit | Agent audit and validation system | QA reference | Review independent audit patterns for build/release verification |
| singerflow | Singer phrasing practice tools | Not suitable for runtime | Consider only if future voice/music authoring tools require it |

## Additional repository discovery

The profile has more repositories than those surfaced by the current search index. The profile's repository tab must be enumerated page-by-page before claiming this inventory is exhaustive. Search results also show 26 repositories in a separate cached profile snippet; this conflicts with the directly opened profile page reporting 146. Treat 146 as the observed profile-page count, but verify through GitHub's repository listing/API before using the count in release documentation.

## Integration rules

1. Inspect source tree, commit state, tests, dependencies, and license before importing code.
2. Do not integrate a repository based only on its README.
3. Do not import operating-system audio drivers into the portable game runtime.
4. Do not introduce GPL/AGPL code into the main repository without explicit license compatibility review.
5. Preserve copyright and attribution notices.
6. Prefer narrow adapters and selected source ports.
7. Record the exact upstream commit SHA for every imported source component.
8. Re-run all upstream tests that can be built independently.
9. Add engine-level tests for every adapted subsystem.

## Initial decision

The first implementation slice adds an engine-owned typed variable registry and adaptive music director. These are original integration-layer components and do not claim that HUSH repositories have already been imported.
