#!/usr/bin/env python3
"""Measure three-game source reuse with a fixed, reproducible physical-LOC rule."""

from __future__ import annotations

import csv
import subprocess
from dataclasses import dataclass
from pathlib import Path
from typing import Sequence


ROOT = Path(__file__).resolve().parents[1]
ANALYSIS_DIR = ROOT / "analysis"
EXTENSIONS = {".h", ".hpp", ".cpp"}
HISTORICAL_COMMIT = "dfbb06121616d67b4d8a065ed49309312b244b86"

# These are the production sources of Astro Arena's playable SDL client and required
# dedicated multiplayer server. Keeping this list explicit prevents tests, benchmarks,
# and diagnostic programs that happen to share Game/src from inflating its LOC.
ASTRO_FILES = (
    "Game/src/ArenaMap.cpp",
    "Game/src/ArenaMap.h",
    "Game/src/ArenaRules.cpp",
    "Game/src/ArenaRules.h",
    "Game/src/AstroInput.cpp",
    "Game/src/AstroInput.h",
    "Game/src/BulletField.cpp",
    "Game/src/BulletField.h",
    "Game/src/Game.cpp",
    "Game/src/Game.h",
    "Game/src/GameAssets.cpp",
    "Game/src/GameAssets.h",
    "Game/src/GameRules.cpp",
    "Game/src/GameRules.h",
    "Game/src/NetworkClient.cpp",
    "Game/src/NetworkClient.h",
    "Game/src/NetworkRate.h",
    "Game/src/NetworkState.cpp",
    "Game/src/NetworkState.h",
    "Game/src/PeerClient.cpp",
    "Game/src/PeerClient.h",
    "Game/src/PeerEventBridge.cpp",
    "Game/src/PeerEventBridge.h",
    "Game/src/ReplayController.cpp",
    "Game/src/ReplayController.h",
    "Game/src/ServerPlatform.cpp",
    "Game/src/ServerPlatform.h",
    "Game/src/ShipController.cpp",
    "Game/src/ShipController.h",
    "Game/src/VisualRules.cpp",
    "Game/src/VisualRules.h",
    "Game/src/main.cpp",
    "Game/src/server_main.cpp",
)

ASTRO_EXCLUSIONS = (
    "all *Test.cpp files",
    "BenchmarkStats.*, ExchangeStateTracking.*, SyntheticScene.*",
    "NetworkPerformanceBenchmark.cpp",
    "SessionTestClient.cpp",
    "MultiClientIntegrationTest.cpp, NetworkClientIntegrationTest.cpp",
    "NetworkExchangeCorrectnessTest.cpp, NetworkRateAndPlatformTest.cpp",
    "P2pIntegrationTest.cpp, PeerClientIntegrationTest.cpp",
)

# Production client + required server at the historical platformer commit. This is
# supporting context only and is never included in the final three-game percentages.
HISTORICAL_PLATFORMER_FILES = (
    "Game/src/Game.cpp",
    "Game/src/Game.h",
    "Game/src/GameRules.cpp",
    "Game/src/GameRules.h",
    "Game/src/LocalPlayerController.cpp",
    "Game/src/LocalPlayerController.h",
    "Game/src/NetworkClient.cpp",
    "Game/src/NetworkClient.h",
    "Game/src/NetworkRate.h",
    "Game/src/NetworkState.cpp",
    "Game/src/NetworkState.h",
    "Game/src/PeerClient.cpp",
    "Game/src/PeerClient.h",
    "Game/src/PeerEventBridge.cpp",
    "Game/src/PeerEventBridge.h",
    "Game/src/ReplayController.cpp",
    "Game/src/ReplayController.h",
    "Game/src/ServerPlatform.cpp",
    "Game/src/ServerPlatform.h",
    "Game/src/main.cpp",
    "Game/src/server_main.cpp",
)


@dataclass(frozen=True)
class SourceSet:
    name: str
    files: tuple[str, ...]
    lines: tuple[str, ...]

    @property
    def loc(self) -> int:
        return len(self.lines)


@dataclass(frozen=True)
class PairwiseDiff:
    first: str
    second: str
    first_loc: int
    second_loc: int
    unchanged: int

    @property
    def first_only(self) -> int:
        return self.first_loc - self.unchanged

    @property
    def second_only(self) -> int:
        return self.second_loc - self.unchanged

    @property
    def similarity_percent(self) -> float:
        total = self.first_loc + self.second_loc
        return 0.0 if total == 0 else 200.0 * self.unchanged / total

    @property
    def difference_percent(self) -> float:
        return 100.0 - self.similarity_percent


def enumerate_source_files(directory: Path) -> tuple[str, ...]:
    return tuple(
        path.relative_to(ROOT).as_posix()
        for path in sorted(directory.rglob("*"))
        if path.is_file() and path.suffix in EXTENSIONS
    )


def normalized_code_lines(text: str) -> tuple[str, ...]:
    """Return non-empty, non-comment physical lines with comments removed.

    Ordinary C/C++ string and character literals are recognized, so comment markers
    inside them remain code. Leading/trailing whitespace is ignored; internal whitespace
    is preserved. A line with code before an inline comment counts once.
    """

    result: list[str] = []
    in_block_comment = False
    for raw_line in text.splitlines():
        output: list[str] = []
        index = 0
        quote: str | None = None
        escaped = False
        while index < len(raw_line):
            current = raw_line[index]
            following = raw_line[index + 1] if index + 1 < len(raw_line) else ""

            if in_block_comment:
                if current == "*" and following == "/":
                    in_block_comment = False
                    index += 2
                else:
                    index += 1
                continue

            if quote is not None:
                output.append(current)
                if escaped:
                    escaped = False
                elif current == "\\":
                    escaped = True
                elif current == quote:
                    quote = None
                index += 1
                continue

            if current in {'"', "'"}:
                quote = current
                output.append(current)
                index += 1
            elif current == "/" and following == "/":
                break
            elif current == "/" and following == "*":
                in_block_comment = True
                index += 2
            else:
                output.append(current)
                index += 1

        code = "".join(output).strip()
        if code:
            result.append(code)
    return tuple(result)


def read_worktree(path: str) -> str:
    return (ROOT / path).read_text(encoding="utf-8")


def read_git_object(commit: str, path: str) -> str:
    completed = subprocess.run(
        ["git", "show", f"{commit}:{path}"],
        cwd=ROOT,
        check=True,
        capture_output=True,
        text=True,
        encoding="utf-8",
    )
    return completed.stdout


def build_source_set(name: str, files: Sequence[str], reader=read_worktree) -> SourceSet:
    lines: list[str] = []
    for path in files:
        lines.extend(normalized_code_lines(reader(path)))
    return SourceSet(name, tuple(files), tuple(lines))


def compare(first: SourceSet, second: SourceSet) -> PairwiseDiff:
    # Exact longest-common-subsequence length for a minimal insertion/deletion diff.
    # This is symmetric, unlike heuristic matchers whose result can depend on direction.
    longer, shorter = first.lines, second.lines
    if len(shorter) > len(longer):
        longer, shorter = shorter, longer
    previous = [0] * (len(shorter) + 1)
    for longer_line in longer:
        diagonal = 0
        for index, shorter_line in enumerate(shorter, start=1):
            above = previous[index]
            if longer_line == shorter_line:
                previous[index] = diagonal + 1
            elif previous[index - 1] > previous[index]:
                previous[index] = previous[index - 1]
            diagonal = above
    return PairwiseDiff(first.name, second.name, first.loc, second.loc, previous[-1])


def percent(numerator: int, denominator: int) -> float:
    return 0.0 if denominator == 0 else numerator * 100.0 / denominator


def write_reuse_csv(engine: SourceSet, linked_engine_loc: dict[str, int], games: Sequence[SourceSet]) -> None:
    path = ANALYSIS_DIR / "code_reuse_results.csv"
    with path.open("w", newline="", encoding="utf-8") as output:
        writer = csv.writer(output, lineterminator="\n")
        writer.writerow(
            [
                "game",
                "full_engine_loc",
                "game_loc",
                "relevant_loc",
                "full_engine_reuse_percent",
                "linked_engine_loc",
                "linked_relevant_loc",
                "linked_engine_reuse_percent",
            ]
        )
        for game in games:
            linked = linked_engine_loc[game.name]
            writer.writerow(
                [
                    game.name,
                    engine.loc,
                    game.loc,
                    engine.loc + game.loc,
                    f"{percent(engine.loc, engine.loc + game.loc):.2f}",
                    linked,
                    linked + game.loc,
                    f"{percent(linked, linked + game.loc):.2f}",
                ]
            )


def write_markdown(
    engine: SourceSet,
    linked_engine: SourceSet,
    games: Sequence[SourceSet],
    pairs: Sequence[PairwiseDiff],
    historical: SourceSet,
) -> None:
    game_by_name = {game.name: game for game in games}
    linked_loc = {
        "Pulse Dash": linked_engine.loc,
        "Astro Arena": engine.loc,
        "Space Invaders": linked_engine.loc,
    }
    lines = [
        "# Three-Game Code Reuse Analysis",
        "",
        "## Fixed measurement definition",
        "",
        "Physical LOC means a non-empty, non-comment physical line in a `.h`, `.hpp`, or `.cpp` file. "
        "Block comments and `//` comments are removed by a deterministic lexer that preserves ordinary "
        "string/character literals. A line containing code before an inline comment counts once. Internal "
        "whitespace is not normalized.",
        "",
        "The primary metric was fixed before inspecting results: `full Engine LOC / (full Engine LOC + "
        "game-specific LOC) × 100`. The same full Engine scope is used for all three games.",
        "",
        "## Source scope",
        "",
        f"- Full Engine: all {len(engine.files)} C/C++ source files recursively under `Engine/src/`; tests, "
        "docs, CMake, workflows, assets, generated/build files, and third-party code are excluded. The "
        "measured files are byte-identical to authoritative `game-engine/Engine`.",
        f"- Pulse Dash: all {len(game_by_name['Pulse Dash'].files)} C/C++ files under `PulseDash/src/`.",
        f"- Space Invaders: all {len(game_by_name['Space Invaders'].files)} C/C++ files under `SpaceInvaders/src/`.",
        f"- Astro Arena: {len(game_by_name['Astro Arena'].files)} explicitly listed production files for the "
        "playable client and required dedicated server, including multiplayer and replay support.",
        "- Astro exclusions: " + "; ".join(ASTRO_EXCLUSIONS) + ".",
        "",
        "Astro production files counted:",
        "",
    ]
    lines.extend(f"- `{path}`" for path in game_by_name["Astro Arena"].files)
    lines.extend(
        [
            "",
            "## Primary full-Engine metric",
            "",
            "| Game | Engine LOC | Game LOC | Total Relevant LOC | Engine Reuse % |",
            "|---|---:|---:|---:|---:|",
        ]
    )
    for game in games:
        total = engine.loc + game.loc
        lines.append(
            f"| {game.name} | {engine.loc} | {game.loc} | {total} | "
            f"{percent(engine.loc, total):.2f}% |"
        )

    lines.extend(
        [
            "",
            "## Linked-Engine context",
            "",
            "The primary table intentionally counts the complete reusable Engine codebase. For context, "
            "Pulse Dash and Space Invaders link `Engine`, which publicly links `EngineCore`; Astro's client "
            "also links `EngineNetwork`, and its required server links `EngineNetwork` plus `EngineCore`. "
            "The linked comparison therefore excludes `Engine/src/Engine/Network/` only for the two "
            "single-player games.",
            "",
            "| Game | Linked Engine LOC | Game LOC | Linked Total LOC | Linked Engine Reuse % |",
            "|---|---:|---:|---:|---:|",
        ]
    )
    for game in games:
        linked = linked_loc[game.name]
        total = linked + game.loc
        lines.append(f"| {game.name} | {linked} | {game.loc} | {total} | {percent(linked, total):.2f}% |")

    lines.extend(
        [
            "",
            "## Game-specific textual difference",
            "",
            "For each game, its sorted source files are concatenated as comment-free, non-empty normalized "
            "lines. An exact longest-common-subsequence calculation produces a symmetric minimal "
            "insertion/deletion diff. `A-only` is deleted or replaced source from A; `B-only` is inserted "
            "or replacement source in B, so a modified line appears once in each column. Similarity is "
            "`2 × unchanged / (LOC A + LOC B)` and difference is its complement. This is reproducible raw "
            "textual overlap, not semantic reuse; common C++ syntax can match even when behavior differs.",
            "",
            "| Pair (A → B) | LOC A | LOC B | Unchanged | A-only (deleted/replaced) | B-only (inserted/replaced) | Difference % |",
            "|---|---:|---:|---:|---:|---:|---:|",
        ]
    )
    for pair in pairs:
        lines.append(
            f"| {pair.first} → {pair.second} | {pair.first_loc} | {pair.second_loc} | {pair.unchanged} | "
            f"{pair.first_only} | {pair.second_only} | {pair.difference_percent:.2f}% |"
        )

    lines.extend(
        [
            "",
            "## Historical context",
            "",
            f"The unfinished platformer prototype at `{HISTORICAL_COMMIT}` contains **{historical.loc} "
            "game-specific LOC** across its production client and required server files. It is supporting "
            "history only and is not one of the final three games.",
            "",
            "## Interpretation",
            "",
            "- Astro Arena has the most game-specific source because its playable implementation includes "
            "multiplayer discovery/state transport, peer events, replay, arena rules, bullets, and the "
            "dedicated server.",
            "- Space Invaders has the highest primary Engine reuse percentage because its intentionally "
            "compact fixed-screen rules require the least game-specific source.",
            "- All three reuse the application loop, renderer, input, logical timeline, EventManager, and "
            "GameObject unchanged. Pulse Dash additionally uses PhysicsSystem; Astro uses physics, registry, "
            "replay, collision, and networking modules; both final single-player games use PoolAllocator.",
            "- Pulse Dash and Space Invaders use the final-milestone `PoolAllocator` without changing Engine; "
            "Astro Arena demonstrates the later `InputManager` chord query and `ActionSecondary` event.",
            "- Game-specific level, formation, and forgiving hazard rules remain outside Engine. That lowers "
            "the numerical reuse percentage but preserves the intended Engine/Game boundary.",
            "",
            "## Reproduction",
            "",
            "Run `python3 analysis/code_reuse_analysis.py` from any working directory. It uses only the "
            "Python standard library plus the repository's existing `git` executable, rewrites this report "
            "and `analysis/code_reuse_results.csv`, and does not modify game or Engine sources.",
            "",
        ]
    )
    (ANALYSIS_DIR / "code_reuse_results.md").write_text("\n".join(lines), encoding="utf-8")


def main() -> None:
    engine_files = enumerate_source_files(ROOT / "Engine" / "src")
    pulse_files = enumerate_source_files(ROOT / "PulseDash" / "src")
    space_files = enumerate_source_files(ROOT / "SpaceInvaders" / "src")

    engine = build_source_set("Full Engine", engine_files)
    linked_engine_files = tuple(path for path in engine_files if "/Network/" not in path)
    linked_engine = build_source_set("Engine + EngineCore", linked_engine_files)
    pulse = build_source_set("Pulse Dash", pulse_files)
    astro = build_source_set("Astro Arena", ASTRO_FILES)
    space = build_source_set("Space Invaders", space_files)
    games = (pulse, astro, space)

    historical = build_source_set(
        "Historical platformer",
        HISTORICAL_PLATFORMER_FILES,
        reader=lambda path: read_git_object(HISTORICAL_COMMIT, path),
    )
    pairs = (
        compare(pulse, astro),
        compare(pulse, space),
        compare(astro, space),
    )
    linked_loc = {
        "Pulse Dash": linked_engine.loc,
        "Astro Arena": engine.loc,
        "Space Invaders": linked_engine.loc,
    }

    write_reuse_csv(engine, linked_loc, games)
    write_markdown(engine, linked_engine, games, pairs, historical)
    for game in games:
        total = engine.loc + game.loc
        print(f"{game.name}: Engine {engine.loc}, Game {game.loc}, Total {total}, Reuse {percent(engine.loc, total):.2f}%")
    print(f"Historical platformer: {historical.loc} game-specific LOC")


if __name__ == "__main__":
    main()
