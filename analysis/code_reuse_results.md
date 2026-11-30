# Three-Game Code Reuse Analysis

## Fixed measurement definition

Physical LOC means a non-empty, non-comment physical line in a `.h`, `.hpp`, or `.cpp` file. Block comments and `//` comments are removed by a deterministic lexer that preserves ordinary string/character literals. A line containing code before an inline comment counts once. Internal whitespace is not normalized.

The primary metric was fixed before inspecting results: `full Engine LOC / (full Engine LOC + game-specific LOC) × 100`. The same full Engine scope is used for all three games.

## Source scope

- Full Engine: all 35 C/C++ source files recursively under `Engine/src/`; tests, docs, CMake, workflows, assets, generated/build files, and third-party code are excluded. The measured files are byte-identical to authoritative `game-engine/Engine`.
- Pulse Dash: all 11 C/C++ files under `PulseDash/src/`.
- Space Invaders: all 11 C/C++ files under `SpaceInvaders/src/`.
- Astro Arena: 33 explicitly listed production files for the playable client and required dedicated server, including multiplayer and replay support.
- Astro exclusions: all *Test.cpp files; BenchmarkStats.*, ExchangeStateTracking.*, SyntheticScene.*; NetworkPerformanceBenchmark.cpp; SessionTestClient.cpp; MultiClientIntegrationTest.cpp, NetworkClientIntegrationTest.cpp; NetworkExchangeCorrectnessTest.cpp, NetworkRateAndPlatformTest.cpp; P2pIntegrationTest.cpp, PeerClientIntegrationTest.cpp.

Astro production files counted:

- `Game/src/ArenaMap.cpp`
- `Game/src/ArenaMap.h`
- `Game/src/ArenaRules.cpp`
- `Game/src/ArenaRules.h`
- `Game/src/AstroInput.cpp`
- `Game/src/AstroInput.h`
- `Game/src/BulletField.cpp`
- `Game/src/BulletField.h`
- `Game/src/Game.cpp`
- `Game/src/Game.h`
- `Game/src/GameAssets.cpp`
- `Game/src/GameAssets.h`
- `Game/src/GameRules.cpp`
- `Game/src/GameRules.h`
- `Game/src/NetworkClient.cpp`
- `Game/src/NetworkClient.h`
- `Game/src/NetworkRate.h`
- `Game/src/NetworkState.cpp`
- `Game/src/NetworkState.h`
- `Game/src/PeerClient.cpp`
- `Game/src/PeerClient.h`
- `Game/src/PeerEventBridge.cpp`
- `Game/src/PeerEventBridge.h`
- `Game/src/ReplayController.cpp`
- `Game/src/ReplayController.h`
- `Game/src/ServerPlatform.cpp`
- `Game/src/ServerPlatform.h`
- `Game/src/ShipController.cpp`
- `Game/src/ShipController.h`
- `Game/src/VisualRules.cpp`
- `Game/src/VisualRules.h`
- `Game/src/main.cpp`
- `Game/src/server_main.cpp`

## Primary full-Engine metric

| Game | Engine LOC | Game LOC | Total Relevant LOC | Engine Reuse % |
|---|---:|---:|---:|---:|
| Pulse Dash | 2672 | 939 | 3611 | 74.00% |
| Astro Arena | 2672 | 2637 | 5309 | 50.33% |
| Space Invaders | 2672 | 749 | 3421 | 78.11% |

## Linked-Engine context

The primary table intentionally counts the complete reusable Engine codebase. For context, Pulse Dash and Space Invaders link `Engine`, which publicly links `EngineCore`; Astro's client also links `EngineNetwork`, and its required server links `EngineNetwork` plus `EngineCore`. The linked comparison therefore excludes `Engine/src/Engine/Network/` only for the two single-player games.

| Game | Linked Engine LOC | Game LOC | Linked Total LOC | Linked Engine Reuse % |
|---|---:|---:|---:|---:|
| Pulse Dash | 1597 | 939 | 2536 | 62.97% |
| Astro Arena | 2672 | 2637 | 5309 | 50.33% |
| Space Invaders | 1597 | 749 | 2346 | 68.07% |

## Game-specific textual difference

For each game, its sorted source files are concatenated as comment-free, non-empty normalized lines. An exact longest-common-subsequence calculation produces a symmetric minimal insertion/deletion diff. `A-only` is deleted or replaced source from A; `B-only` is inserted or replacement source in B, so a modified line appears once in each column. Similarity is `2 × unchanged / (LOC A + LOC B)` and difference is its complement. This is reproducible raw textual overlap, not semantic reuse; common C++ syntax can match even when behavior differs.

| Pair (A → B) | LOC A | LOC B | Unchanged | A-only (deleted/replaced) | B-only (inserted/replaced) | Difference % |
|---|---:|---:|---:|---:|---:|---:|
| Pulse Dash → Astro Arena | 939 | 2637 | 300 | 639 | 2337 | 83.22% |
| Pulse Dash → Space Invaders | 939 | 749 | 255 | 684 | 494 | 69.79% |
| Astro Arena → Space Invaders | 2637 | 749 | 273 | 2364 | 476 | 83.87% |

## Historical context

The unfinished platformer prototype at `dfbb06121616d67b4d8a065ed49309312b244b86` contains **1946 game-specific LOC** across its production client and required server files. It is supporting history only and is not one of the final three games.

## Interpretation

- Astro Arena has the most game-specific source because its playable implementation includes multiplayer discovery/state transport, peer events, replay, arena rules, bullets, and the dedicated server.
- Space Invaders has the highest primary Engine reuse percentage because its intentionally compact fixed-screen rules require the least game-specific source.
- All three reuse the application loop, renderer, input, logical timeline, EventManager, and GameObject unchanged. Pulse Dash additionally uses PhysicsSystem; Astro uses physics, registry, replay, collision, and networking modules; both final single-player games use PoolAllocator.
- Pulse Dash and Space Invaders use the final-milestone `PoolAllocator` without changing Engine; Astro Arena demonstrates the later `InputManager` chord query and `ActionSecondary` event.
- Game-specific level, formation, and forgiving hazard rules remain outside Engine. That lowers the numerical reuse percentage but preserves the intended Engine/Game boundary.

## Reproduction

Run `python3 analysis/code_reuse_analysis.py` from any working directory. It uses only the Python standard library plus the repository's existing `git` executable, rewrites this report and `analysis/code_reuse_results.csv`, and does not modify game or Engine sources.
