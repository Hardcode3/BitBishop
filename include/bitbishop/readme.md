# About the `include/bitbishop/` tree

## Purpose

[`include/bitbishop`](../../include/bitbishop/) exposes the public building
blocks of the chess engine.

> [!TIP]
> [`src/bitbishop`](../../src/bitbishop/) and [`tests/bitbishop`](../../tests/bitbishop/) mirror the same architecture and contain, respectively, implementation files and tests.

## Top-level headers

> Top-level headers are intentionally documented in detail because they are stable.

### Core board model

- [`board.hpp`](board.hpp)
- [`bitboard.hpp`](bitboard.hpp)
- [`move.hpp`](move.hpp)
- [`square.hpp`](square.hpp)
- [`piece.hpp`](piece.hpp)
- [`color.hpp`](color.hpp)

### Shared engine data

- [`constants.hpp`](constants.hpp)
- [`bitmasks.hpp`](bitmasks.hpp)
- [`config.hpp`](config.hpp)
- [`random.hpp`](random.hpp)
- [`zobrist.hpp`](zobrist.hpp)

## Directory guide

include/bitbishop/\
├── [attacks](attacks/readme.md) - Occupancy-aware attack queries\
├── [engine](engine/readme.md) - Evaluation and search\
├── [interface](interface/readme.md) - UCI protocol and search orchestration\
├── [lookups](lookups/readme.md) - Compile-time geometry and precomputed tables\
├── [movegen](movegen/readme.md) - Legal move generation and king safety\
├── [moves](moves/readme.md) - Reversible move execution and move history\
└── [tools](tools/readme.md) - Perft and other developer tools

## Namespaces

Every library symbol lives in the `bitbishop` namespace, and **the namespace of a symbol follows the folder
of its header**: knowing one tells you the other.

| Header folder                     | Namespace              | Examples                                                         |
| --------------------------------- | ---------------------- | ---------------------------------------------------------------- |
| `include/bitbishop/*.hpp`         | `bitbishop`            | `Board`, `Bitboard`, `Square`, `opposite()`, `BOARD_SIZE`        |
| `include/bitbishop/lookups/`      | `bitbishop::lookups`   | `lookups::KNIGHT_ATTACKS`, `lookups::BETWEEN`                    |
| `include/bitbishop/attacks/`      | `bitbishop::attacks`   | `attacks::rook_attacks()`, `attacks::compute_checkers()`         |
| `include/bitbishop/movegen/`      | `bitbishop::movegen`   | `movegen::generate_legal_moves()`, `movegen::PinResult`          |
| `include/bitbishop/moves/`        | `bitbishop::moves`     | `moves::Position`, `moves::MoveBuilder`                          |
| `include/bitbishop/engine/`       | `bitbishop::engine`    | `engine::negamax()`, `engine::evaluate()`                        |
| `include/bitbishop/interface/`    | `bitbishop::uci`       | `uci::UciEngine`, `uci::SearchSession`                           |
| `include/bitbishop/tools/`        | `bitbishop::tools`     | `tools::perft()`                                                 |
| `tests/bitbishop/`                | `bitbishop::testing`   | test helpers such as `testing::wait_for()`                       |

Conventions:

- **Namespaces are lowercase**, like `std`. Types are `PascalCase`, functions and variables `snake_case`, and
  constants `UPPER_CASE`.
- **`interface/` is the only exception to the folder rule**: its namespace is `uci`, the protocol it implements,
  because `interface` is a macro in some Windows SDK headers.
- **A few top-level headers group families of values or helpers in a nested namespace** named after them:
  `bitbishop::squares` (`squares::E4`), `bitbishop::pieces` (`pieces::WHITE_KING`), `bitbishop::bitmasks`
  (`bitmasks::FILE_A`) and `bitbishop::zobrist` (`zobrist::compute_hash()`). Self-explanatory constants such as
  `BOARD_SIZE` or `RANK_1_IND`, and helpers of a core type such as `opposite(Color)`, stay in `bitbishop`.
- **Inside a layer, refer to other layers through their namespace** (`attacks::generate_attacks(...)` in
  `movegen/`): the call site shows which layer it depends on.
- **`using namespace` only in source files and tests**, never in headers. Tests typically start with
  `using namespace squares;` and import the namespace of the layer they test.
- **Helpers private to a source file go in an anonymous namespace** (see `zobrist.cpp` or `search_limits.cpp`).

## Layering

> [!NOTE] The arrows below represent the usual flow of information between layers, not necessarily every direct include dependency.

```mermaid
flowchart TD

    TopLevelHeaders("`
        **Top Level Headers**
        -
        include/bitbishop/*.hpp
    `")
    LookupTables("`
        **Lookup Tables**
        Compile-time geometry and precomputed tables
        -
        include/bitbishop/lookups/*.hpp
    `")
    Attacks("`
        **Attacks**
        Occupancy-aware attack queries
        -
        include/bitbishop/attacks/*.hpp
    `")
    MoveGen("`
        **Move Generation**
        Legal move generation and king safety
        -
        include/bitbishop/movegen/*.hpp
    `")
    Moves("`
        **Move Execution**
        Reversible move execution and move history
        -
        include/bitbishop/moves/*.hpp
    `")
    Engine("`
        **Search Engine**
        Evaluation and search
        -
        include/bitbishop/engine/*.hpp
    `")
    Interface("`
        **Interface**
        UCI protocol and search orchestration
        -
        include/bitbishop/interface/*.hpp
    `")
    Tools("`
        **Dev tools**
        Perft and other developer tools
        -
        include/bitbishop/tools/*.hpp
    `")
    OutsideWorld("`
        Outside world
        CLI, GUI, Tests...
    `")

    LookupTables --> TopLevelHeaders

    Attacks --> LookupTables

    MoveGen --> Attacks
    MoveGen --> LookupTables

    Moves --> MoveGen

    Engine --> Moves
    Engine --> MoveGen

    Interface --> Engine

    Tools --> Moves
    Tools --> MoveGen

    OutsideWorld --> Interface
```

## Dependency rule of thumb

- If code is position-independent geometry, it belongs in `lookups/`.
- If it needs occupancy but not legal-move filtering, it belongs in `attacks/`.
- If it decides which moves are legal, it belongs in `movegen/`.
- If it applies or reverts a chosen move, it belongs in `moves/`.
- If it evaluates or selects moves, it belongs in `engine/`.
- If it talks to a GUI, CLI, or protocol, it belongs in `interface/`.
- If it exists mainly to validate or debug the engine, it belongs in `tools/`.
