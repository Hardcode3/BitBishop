# About the `tools/` directory

## Purpose

`tools/` contains **developer-facing verification and debugging helpers**.

These utilities **sit beside the engine** rather than inside the main move-choice
pipeline. They are useful **for validating correctness** and measuring internal
behaviour.

## Place in the architecture

```mermaid
flowchart TD
    Other1("`...`")
    Tests("`Tests`")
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
    Tools("`
        **Dev tools**
        Perft and other developer tools
        -
        include/bitbishop/tools/*.hpp
    `")

    MoveGen --> Other1

    Moves --> MoveGen

    Tools --> Moves
    Tools --> MoveGen

    Tests --> Tools
```

## Responsibilities

- **Validate the correctness of the rules stack**
- provide **debugging and benchmarking helpers for developers**
- surface information that is **useful during implementation and testing**

## Inputs

- `moves::Position`, wrapping the `Board`: perft applies and reverts moves on it, and leaves it unchanged
- The move-generation and move-application stack used by perft internally

## Outputs

- Diagnostic counts, reports, and validation signals
- Tooling support for manual debugging and regression checks
