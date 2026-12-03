# Labels

Each pull request takes exactly one `type:`, one `severity:` and one `release:` label, and one or more `area:`
labels. The `platform:` labels are only added when they apply. Issues take the same labels.

When the labels of a family can be sorted, their colors are a gradient of one color, from light to dark. The
others have colors that suggest their meaning.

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

Engine areas in blue, from the lowest layer to the protocol. Project areas in teal, from the developer's machine
to GitHub. `area: repo-wide`, in lavender, belongs to neither: use it instead of listing every area when a change
spans most of them, such as a core type used everywhere or a project-wide convention.

| Label              | Description                                                                               | Color     |
|--------------------|-------------------------------------------------------------------------------------------|-----------|
| `area: board`      | Board, Bitboard, Square, Piece, Move, FEN, Zobrist keys                                   | `#c5def5` |
| `area: movegen`    | Lookups, attacks, move generation and execution, perft                                    | `#a9cdf2` |
| `area: search`     | Negamax, quiescence search, repetitions, search limits                                    | `#8dbcee` |
| `area: evaluation` | Material and piece-square tables                                                          | `#72abe9` |
| `area: uci`        | UCI protocol, engine commands, search threads, time controls                              | `#579ae4` |
| `area: tooling`    | clang-tidy, clang-format, compiler warnings, LLVM version, dev container                  | `#c3efe5` |
| `area: build`      | CMake, presets, CTest tiers, vcpkg dependencies, packaging                                | `#a3e4d4` |
| `area: coverage`   | LLVM coverage: instrumentation, coverage targets, reports, badges                         | `#83d9c3` |
| `area: ci`         | GitHub Actions workflows and actions, GitHub Pages publishing                             | `#63cfb2` |
| `area: repo-wide`  | Spans most areas at once: core types used everywhere, project-wide renames or conventions | `#d4c5f9` |

## Platform

The colors of each system: the black of the terminal and of Tux, the aluminium of the Mac, the blue of the
Microsoft logo.

| Label               | Description                                         | Color     |
|---------------------|-----------------------------------------------------|-----------|
| `platform: linux`   | Specific to Linux: Clang, GCC, libstdc++            | `#24292f` |
| `platform: macos`   | Specific to macOS: Apple Clang, Homebrew LLVM       | `#d1d5da` |
| `platform: windows` | Specific to Windows: MSVC, Visual Studio generators | `#00a4ef` |

## Severity

The risk of the change, in a gradient of pink from low to critical, as in the **Severity** of the pull request
template.

| Label                | Description                                                       | Color     |
|----------------------|-------------------------------------------------------------------|-----------|
| `severity: low`      | Minor change, unlikely to affect users: docs, tests, CI tweaks    | `#fce4ec` |
| `severity: medium`   | Changes behavior in a localized and tested way                    | `#f8bbd0` |
| `severity: high`     | Major impact on core functionality, needs a careful review        | `#f06292` |
| `severity: critical` | Affects many areas or breaks users, needs the most careful review | `#c2185b` |

## Release

The version change the pull request calls for, in a gradient of brown from none to major, as in the **Release**
of the pull request template.

| Label            | Description                                                                  | Color     |
|------------------|------------------------------------------------------------------------------|-----------|
| `release: none`  | Does not affect the public API or functionality                              | `#f3ede6` |
| `release: patch` | Backward-compatible bug fix                                                  | `#e2cdb4` |
| `release: minor` | Backward-compatible feature                                                  | `#c49a6c` |
| `release: major` | Breaking change: users must adapt (library API, UCI behavior, CMake options) | `#8f5b2b` |

## CI Trigger

| Label                  | Description                                                               | Color     |
|------------------------|---------------------------------------------------------------------------|-----------|
| `run-pre-merge-checks` | Set this flag to run the final checks before merging a PR to main branch. | `#1bd059` |

`run-pre-merge-checks` runs the full CI matrix (see [CI](./ci.md)): the workflows read it by its name.

## Creating a Label

With [GitHub CLI](https://cli.github.com), give the name, the color without `#`, and the description:

```bash
gh label create "area: board" --color c5def5 --description "Board, Bitboard, Square, Piece, Move, FEN, Zobrist keys"
```

Add `--force` to update a label that already exists.
