# Labels

Labels describe pull requests and issues at a glance. They are grouped in prefixed families, each answering one
question, and each family has its own colors:

| Family      | Question                               | Per pull request  | Colors                                      |
|-------------|----------------------------------------|-------------------|---------------------------------------------|
| `type:`     | What kind of change is it?             | **Exactly one**   | One distinct color per type                 |
| `area:`     | Which part of the project changes?     | **One or more**   | Blues for the engine, teals for the project |
| `platform:` | Is it specific to an operating system? | Only when it is   | Purples                                     |
| `breaking`  | Must users adapt?                      | Only when they do | Dark red                                    |

Issues take the same labels: a feature issue gets the `type:` and `area:` labels of the pull request that will
close it. `run-pre-merge-checks` is not a description but a [CI trigger](#ci-trigger).

The commands create a label with [GitHub CLI](https://cli.github.com), or update it with `--force`.

## Type

The main purpose of the change. When a pull request does several things, pick the one that motivated it: a
feature with its tests is `type: feature`, not `type: tests`.

| Label               | Choose it when the pull request...                                               |
|---------------------|----------------------------------------------------------------------------------|
| `type: bug`         | fixes incorrect behavior: wrong moves or scores, crashes, build or CI failures   |
| `type: feature`     | adds a capability that did not exist: engine feature, UCI command, target, job   |
| `type: performance` | makes the engine, the build or the CI faster, with the same results              |
| `type: refactor`    | restructures or cleans up code (library, tests, CMake) without changing behavior |
| `type: tests`       | only adds or updates tests or coverage, without changing the code under test     |
| `type: docs`        | only changes documentation: `docs/`, readmes, code comments                      |
| `type: chore`       | updates what the project relies on: dependencies, tools, actions, runners        |

- **Bug or feature?** A UCI command that behaved wrongly is a bug, a UCI command that did not exist is a
  feature.
- **Refactor or chore?** A refactor changes the code of the project, a chore changes its dependencies, tools or
  CI configuration.
- **From the pull request template:** its **Type of Change** has the same categories. Refactoring and Code
  cleanup are both `type: refactor`, Build or CI/CD configuration is `type: chore`, and Breaking change is the
  `breaking` label, in addition to a type.

```bash
gh label create "type: bug"         --color d73a4a --description "Fixes incorrect behavior: wrong results, crashes, build or CI failures" --force
gh label create "type: feature"     --color 0e8a16 --description "Adds a new capability: engine feature, UCI command, CMake target, CI job" --force
gh label create "type: performance" --color d93f0b --description "Makes the engine, build or CI faster, without changing results" --force
gh label create "type: refactor"    --color fbca04 --description "Restructures or cleans up code without changing behavior" --force
gh label create "type: tests"       --color 5319e7 --description "Adds or updates tests or coverage, without changing the code under test" --force
gh label create "type: docs"        --color 0075ca --description "Documentation only: docs/, readmes, code comments" --force
gh label create "type: chore"       --color 6e7781 --description "Maintenance: dependency and tool updates, CI and build configuration" --force
```

## Area

The parts of the project the change touches: take every area a reviewer of that part would want to know about.
A pull request that only changes tests takes the area of the code under test.

The engine areas (blues) follow the engine from the board to the protocol:

| Label              | Choose it when the pull request changes...                                                  |
|--------------------|---------------------------------------------------------------------------------------------|
| `area: board`      | the board representation: `Board`, `Bitboard`, `Square`, `Piece`, `Move`, FEN, Zobrist keys |
| `area: movegen`    | move generation and execution: `lookups/`, `attacks/`, `movegen/`, `moves/`, perft          |
| `area: search`     | the search: negamax, quiescence search, repetitions, search limits                          |
| `area: evaluation` | the evaluation: material, piece-square tables                                               |
| `area: uci`        | the UCI protocol and engine commands: `uci/`, search threads, time controls, `bench`        |

The project areas (teals):

| Label            | Choose it when the pull request changes...                                                |
|------------------|-------------------------------------------------------------------------------------------|
| `area: build`    | CMake, presets, CTest tiers, vcpkg dependencies, packaging                                |
| `area: coverage` | the LLVM coverage: `COVERAGE_BUILD`, coverage targets and reports, badges                 |
| `area: ci`       | GitHub Actions workflows and actions, GitHub Pages publishing                             |
| `area: tooling`  | developer tools: clang-tidy, clang-format, compiler warnings, LLVM version, dev container |

```bash
gh label create "area: board"      --color c5def5 --description "Board, Bitboard, Square, Piece, Move, FEN, Zobrist keys" --force
gh label create "area: movegen"    --color a9cdf2 --description "Lookups, attacks, move generation and execution, perft" --force
gh label create "area: search"     --color 8dbcee --description "Negamax, quiescence search, repetitions, search limits" --force
gh label create "area: evaluation" --color 72abe9 --description "Material and piece-square tables" --force
gh label create "area: uci"        --color 579ae4 --description "UCI protocol, engine commands, search threads, time controls" --force

gh label create "area: build"      --color c3efe5 --description "CMake, presets, CTest tiers, vcpkg dependencies, packaging" --force
gh label create "area: coverage"   --color a3e4d4 --description "LLVM coverage: instrumentation, coverage targets, reports, badges" --force
gh label create "area: ci"         --color 83d9c3 --description "GitHub Actions workflows and actions, GitHub Pages publishing" --force
gh label create "area: tooling"    --color 63cfb2 --description "clang-tidy, clang-format, compiler warnings, LLVM version, dev container" --force
```

## Platform

Only for changes specific to one or more operating systems: a fix for one compiler, a job for one runner. A
change for every platform takes no platform label.

| Label               | Choose it when the pull request is specific to... |
|---------------------|---------------------------------------------------|
| `platform: linux`   | Linux: Clang, GCC, libstdc++                      |
| `platform: macos`   | macOS: Apple Clang, Homebrew LLVM                 |
| `platform: windows` | Windows: MSVC, Visual Studio generators           |

```bash
gh label create "platform: linux"   --color e3d7f8 --description "Specific to Linux: Clang, GCC, libstdc++" --force
gh label create "platform: macos"   --color d0bff3 --description "Specific to macOS: Apple Clang, Homebrew LLVM" --force
gh label create "platform: windows" --color bda7ee --description "Specific to Windows: MSVC, Visual Studio generators" --force
```

## Breaking

| Label      | Choose it when...                                                                        |
|------------|------------------------------------------------------------------------------------------|
| `breaking` | users must adapt: library API, UCI behavior, CMake options or presets, tool requirements |

It matches the **⚠️ Breaking change** type and the **💥 Major** release of the pull request template.

```bash
gh label create "breaking" --color b60205 --description "Users must adapt: library API, UCI behavior, CMake options, requirements" --force
```

## CI Trigger

| Label                  | Choose it when...                                                                  |
|------------------------|------------------------------------------------------------------------------------|
| `run-pre-merge-checks` | the pull request is close to merge: it runs the full CI matrix (see [CI](./ci.md)) |

The workflows read this label by its name: do not rename it without updating them.

```bash
gh label create "run-pre-merge-checks" --color 1bd059 --description "Set this flag to run the final checks before merging a PR to main branch." --force
```
