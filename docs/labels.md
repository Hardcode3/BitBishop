# Labels

Each pull request takes exactly one `type:` label and one or more `area:` labels. The `platform:` labels and
`breaking` are only added when they apply. Issues take the same labels.

## Type

| Label               | Description                                                              | Color     |
|---------------------|--------------------------------------------------------------------------|-----------|
| `type: bug`         | Fixes incorrect behavior: wrong results, crashes, build or CI failures   | `#d73a4a` |
| `type: feature`     | Adds a new capability: engine feature, UCI command, CMake target, CI job | `#0e8a16` |
| `type: performance` | Makes the engine, build or CI faster, without changing results           | `#d93f0b` |
| `type: refactor`    | Restructures or cleans up code without changing behavior                 | `#fbca04` |
| `type: tests`       | Adds or updates tests or coverage, without changing the code under test  | `#5319e7` |
| `type: docs`        | Documentation only: docs/, readmes, code comments                        | `#0075ca` |
| `type: chore`       | Maintenance: dependency and tool updates, CI and build configuration     | `#6e7781` |

## Area

| Label              | Description                                                              | Color     |
|--------------------|--------------------------------------------------------------------------|-----------|
| `area: board`      | Board, Bitboard, Square, Piece, Move, FEN, Zobrist keys                  | `#c5def5` |
| `area: movegen`    | Lookups, attacks, move generation and execution, perft                   | `#a9cdf2` |
| `area: search`     | Negamax, quiescence search, repetitions, search limits                   | `#8dbcee` |
| `area: evaluation` | Material and piece-square tables                                         | `#72abe9` |
| `area: uci`        | UCI protocol, engine commands, search threads, time controls             | `#579ae4` |
| `area: build`      | CMake, presets, CTest tiers, vcpkg dependencies, packaging               | `#c3efe5` |
| `area: coverage`   | LLVM coverage: instrumentation, coverage targets, reports, badges        | `#a3e4d4` |
| `area: ci`         | GitHub Actions workflows and actions, GitHub Pages publishing            | `#83d9c3` |
| `area: tooling`    | clang-tidy, clang-format, compiler warnings, LLVM version, dev container | `#63cfb2` |

## Platform

| Label               | Description                                         | Color     |
|---------------------|-----------------------------------------------------|-----------|
| `platform: linux`   | Specific to Linux: Clang, GCC, libstdc++            | `#e3d7f8` |
| `platform: macos`   | Specific to macOS: Apple Clang, Homebrew LLVM       | `#d0bff3` |
| `platform: windows` | Specific to Windows: MSVC, Visual Studio generators | `#bda7ee` |

## Other

| Label                  | Description                                                               | Color     |
|------------------------|---------------------------------------------------------------------------|-----------|
| `breaking`             | Users must adapt: library API, UCI behavior, CMake options, requirements  | `#b60205` |
| `run-pre-merge-checks` | Set this flag to run the final checks before merging a PR to main branch. | `#1bd059` |

`run-pre-merge-checks` runs the full CI matrix (see [CI](./ci.md)): the workflows read it by its name.

## Creating a Label

With [GitHub CLI](https://cli.github.com), give the name, the color without `#`, and the description:

```bash
gh label create "area: board" --color c5def5 --description "Board, Bitboard, Square, Piece, Move, FEN, Zobrist keys"
```

Add `--force` to update a label that already exists.
