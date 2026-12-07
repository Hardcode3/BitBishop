# TODO

Improvements spotted during the November 2026 review, checked against the code and completed in December 2026.
Items are grouped by theme and ordered by expected value inside each section. Items marked **(bug)** make the engine
behave wrongly in some situation; the others are improvements.

## Search and engine strength

- [ ] **Order moves before searching them.** Moves are searched in generation order, so alpha-beta and the
  quiescence search cut very little: Kiwipete at depth 1 still visits about 5.4 million quiescence nodes (2.7 s in
  Release). Most Valuable Victim / Least Valuable Attacker ordering for captures is the first step, then killer moves
  and a history heuristic for quiet moves (`src/bitbishop/engine/search.cpp`).
- [ ] **(bug) Pass the game history to the search.** `SearchSession::start_go()` copies the board into a new
  `SearchWorker`, whose `moves::Position` starts with an empty history: repetitions with positions played before `go`
  are invisible to `Position::is_threefold_repetition()`, so the engine can walk into (or fail to claim) a threefold
  repetition. Pass the Zobrist history (or the whole `Position`) to the worker. Once the root has a history,
  `negamax()` must not return early on a repetition at ply 0: it would return no move.
- [ ] **(bug) Search check evasions in quiescence.** When the side to move is in check, `quiesce()` skips the
  stand-pat but only searches captures: if the only evasions are quiet moves, the node returns `alpha` as if it were
  lost or meaningless, and a checkmate is never detected there. Generate all legal moves (evasions) when in check.
- [ ] **Search queen promotions in quiescence.** `generate_legal_capture_moves()` drops pawn pushes, including the
  push that promotes: a quiet promotion at the horizon is never seen. Most engines search at least queen promotions
  in quiescence.
- [ ] **Add a transposition table**: Zobrist keys are already maintained incrementally, and `Move::raw()` /
  `Move::from_raw()` store the best move of an entry in 16 bits. A move read back from an entry must be checked
  against the legal moves before it is played: a hash collision can return any 16 bits, unused flags 6 and 7 included.
- [ ] **Prune the quiescence search**: static exchange evaluation (skip losing captures) and delta pruning.
- [ ] **Report search progress**: `UciReporter` ignores `on_iteration()`. GUIs expect
  `info depth ... score cp ... nodes ... nps ... pv ...` lines, and `score mate N` for mate scores
  (`MATE_THRESHOLD` is defined for that, but nothing uses it yet).
- [ ] **Tapered evaluation**: only a middlegame king table exists; interpolate middlegame/endgame tables with a game
  phase.
- [ ] **Bench suite**: `bench` searches the current position only. A fixed list of positions and depth would give a
  stable "nodes / nps" signature to compare versions (as the perft suite does for move generation). The perft speeds
  and search times of #146 were measured by hand: a perft speed run next to it would make such comparisons one
  command.
- [ ] **(bug) Interrupted bench reports 0 nodes**: the final report only carries the statistics of the last
  *completed* iteration (`SearchWorker::run()`); report the nodes actually searched.

## UCI

- [ ] **(bug) `go` with the clock of the opponent only**: `go wtime 1000` with Black to move (or `go winc 100`) counts
  as a time limit, so the search is not `infinite`, but `SearchLimits::think_time_ms()` finds no clock for the side
  to move: no `TimeGuard` is started, and the search runs to depth 50. Fall back to a default budget, or treat it as
  `infinite`.
- [ ] **Richer UCI support**: `setoption` (hash size...), `go movestogo/nodes/mate/searchmoves/ponder`, and
  `position fen` with a 4-field (EPD style) FEN. `Board` already accepts it (the counters default to 0 and 1), but
  `UciEngine::handle_position()` requires six fields and ignores it.
- [ ] **Report rejected input**: `handle_position()` silently ignores an incomplete FEN, and silently stops at the
  first illegal move of `moves ...`. What `Board(fen)` throws (a bad piece letter, a bad square) already reaches
  the GUI as `info string error: ...`: these two cases could do the same.
- [ ] **Flush `help` and the startup message**: `handle_help()` and `send_startup_msg()` do not flush, so through a
  pipe their text only shows up with the next flushed answer.

## Rules and robustness

- [ ] **Validate FEN strings.** `Board(const std::string&)` only checks the two counters, and replaces a wrong one with
  its default. Otherwise a malformed FEN either throws from deep inside (`Square`, `Piece` constructors, whose messages
  wrongly say "at compile time") or silently builds an inconsistent board (for instance more than 8 ranks or 8 files). A
  validator could check ranks/files, kings, side to move, castling letters and the en passant square, and report a clear
  message. Today the search refuses a position without one king per side (`bestmove 0000`), but
  `Board::has_insufficient_material()` asserts on it.
- [ ] **Insufficient material policy.** `Board::has_insufficient_material()` treats K+N vs K+N as a draw, which FIDE
  rules do not (mate is possible), and does not cover K+B+B (bishops on the same square color) vs K. Decide on a
  policy ("dead position" vs "cannot win" heuristic) and document it.
- [ ] **(bug) En passant square without a possible capture**: every double pawn push sets the en passant square
  (`state_after()` in `move_execution.cpp`), even when no enemy pawn can take on it. FIDE counts two positions as the
  same when the same moves are possible, so after `1. e4 Nf6 2. Nf3 Ng8 3. Ng1 Nf6 4. Nf3 Ng8 5. Ng1` the position
  after `1. e4` has occurred three times, yet `Position::is_threefold_repetition()` returns false: its Zobrist hash
  holds the en passant square e3 the next two do not. A transposition table would miss such transpositions too. Set
  the square only when an enemy pawn can take, as most engines do.
- [ ] **(bug) Thread safety of `UciEngine::get_board()`**: UCI tests read the board from the test thread while the
  engine thread writes it: a data race, even if harmless in practice (ThreadSanitizer would report it). Expose a
  synchronized snapshot, or assert on the output of the `d` command instead.

## Performance

- [ ] **En passant legality** copies the whole `Board` and recomputes every enemy attack for each candidate pawn
  (`generate_pawn_en_passant()`); only the rank of the two pawns (and the check situation) matters.
- [ ] **Cheaper search nodes**: `negamax()` generates all legal moves before checking insufficient material (a draw
  that needs no move), and the stop flag is read with the default sequentially consistent order at each node and
  after each move, where `std::memory_order_relaxed` is enough.
- [ ] **Placing a piece on an empty square**: `Board::set_piece()` always calls `remove_piece()` first, a mailbox
  read and a branch. `MoveExecution::apply()` and `revert()` only place pieces on squares they know to be empty:
  an unchecked placement (with an `assert` that the square is empty) would skip that work on every move.
- [ ] **Sliding attacks**: the ray-table approach loops over directions; magic bitboards (or PEXT) would be faster
  once move ordering is in place.

## Code structure and readability

- [ ] **Consistent parameter order** in move generation helpers: `compute_checkers(board, king_sq, attacker)`,
  `compute_check_mask(king_sq, checkers, board)` and `compute_pins(king_sq, board, us)` disagree. Putting the board
  first everywhere would read better.
- [ ] **One way to restrict generation to captures**: piece generators take an `allowed_targets` bitboard, but
  `generate_pawn_legal_moves()` takes a `bool captures_only`.
- [ ] **Factor the slider move generators**: `generate_bishop/rook/queen_legal_moves()` only differ by the attack
  function they call.
- [ ] **Factor the lookup table builders**: lookups/ repeats the same `std::array<Bitboard, BOARD_SIZE>` lambda for
  every table; a `make_square_table(fn)` helper would shrink it. `*_ATTACKER_RAYS = *_RAYS` also copy whole tables
  where an alias would do.
- [ ] **Naming consistency**: static factories are PascalCase (`Bitboard::Zeros()`, `Board::StartingPosition()`)
  while the rest of the API is snake_case. Value types read without prefix (`Move::from()`, `Piece::type()`,
  `Square::flat_index()`) and `BoardState` pairs `get_*` / `set_*`, but `Board` mixes both: `get_piece`, `get_state`
  and `get_fen` next to `pawns`, `king_square` and `en_passant_square` (while `BoardState` has
  `get_en_passant_square()`).
- [ ] **Break the board/zobrist include cycle**: `zobrist.hpp` forward-declares `Board` because
  `zobrist::Hash::compute(const Board&)` needs it while `Board` stores a Zobrist key. Computing the full hash in
  `board.cpp` (or making it a `Board` member) would remove the cycle.
- [ ] **Remove or fix `Move::from_uci()`**: it builds a move without a position, so it never sets the capture, en
  passant or double pawn push flags, and guesses castling from the squares. Only tests use it since the UCI engine
  goes through `uci::find_legal_move()`: tests could use the `make_*` factories, or it could take the `Board`.
- [ ] **`Bitboard::Iterator` traits**: add `value_type`, `difference_type` and `iterator_concept` so that bitboards
  work with `std::ranges` algorithms.

## Tests

- [ ] **Property-style tests**: FEN round trip (`Board(fen).get_fen() == fen`) on every perft position, incremental
  Zobrist key equal to `zobrist::Hash::compute()` after random legal move sequences, and alpha-beta returning the same
  score as a plain minimax on small positions.
- [ ] **Timing-based tests** (`MovetimeStopsSearchAutomatically`, the `TimeGuardTest` suite, the `NO_EFFECT_WAIT`
  sleeps of `test_uci_engine.cpp`...) could become flaky on loaded CI machines; an injectable clock (as
  `BenchReporter` already does) would make them deterministic.
- [ ] **Fewer test executables**: every `test_*.cpp` becomes its own executable (111 today), which slows linking and
  forces file name prefixes (`test_b_*`, `test_bb_*`) to avoid target name collisions. One executable per module with
  `gtest_discover_tests()` would keep per-test CTest entries and labels.

## Build and CI

- [ ] **Lint the Release configuration too**: the clang-tidy job only lints the `clang_debug` preset, where coverage
  is ON and `NDEBUG` is not defined. Code under `#ifdef NDEBUG` (the Release branch of `EXPECT_ASSERTION_FAILURE`) and
  the `constexpr` branches of the `CX_*` macros are never linted: a second matrix entry with a Release preset would
  cover them.
- [ ] **Format check in CI**: LLVM is pinned (`cmake/llvm_major_version.txt`), so a CI job could check that
  `clang-format` changes nothing. Also set `DerivePointerAlignment: false`: with `true`, clang-format keeps the
  `T &x` style of the files that use it (`uci_engine.hpp`...) instead of `T& x` everywhere.
- [ ] **Bumping LLVM**: `.clang-tidy` enables every check (`"*"`) and turns every diagnostic into an error, so each
  new LLVM version can break the build with its new checks and its new `clang-diagnostic-*` warnings. Follow the steps
  of `docs/dev_environment.md`: fix the code or add a NOLINT with its reason, and disable a new check only under the
  rule written at the top of `.clang-tidy`.
- [ ] **Sanitizer presets**: AddressSanitizer/UndefinedBehaviorSanitizer for the core, ThreadSanitizer for the UCI
  threads.
- [ ] **Configure summary**: print a summary of the environment at the end of the configuration (CMake version,
  generator, compiler, LLVM tools and their versions, vcpkg), instead of the scattered `clang-tidy found` messages.
