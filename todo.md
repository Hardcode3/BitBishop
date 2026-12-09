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

- [ ] **Richer UCI support**: `setoption` (hash size...), `go movestogo/nodes/mate/searchmoves/ponder`, and
  `position fen` with a 4-field (EPD style) FEN. `Board` already accepts it (the counters default to 0 and 1), but
  `UciEngine::handle_position()` requires six fields and ignores it.
- [ ] **Report rejected input**: `handle_position()` silently ignores an incomplete FEN, and silently stops at the
  first illegal move of `moves ...`. What `Board(fen)` throws (a bad piece letter, a bad square) already reaches
  the GUI as `info string error: ...`: these two cases could do the same.

## Rules and robustness

- [ ] **(bug) Reject FENs whose positions have more moves than a `MoveList` holds.** `MoveList` stores at most 256
  moves, above the 218 legal moves of any position a game can reach. `Board(fen)` accepts any piece placement, though,
  and unreachable positions can have more: `QQQQQQQk/Q6Q/Q6Q/Q6Q/Q6Q/Q6Q/Q6Q/KQQQQQQQ w - - 0 1` (26 queens) has 277.
  `position fen` with it, then `go depth 1`, fails the `m_size < MAX_MOVE_COUNT` assertion of `MoveList::push_back()`
  in Debug, and in Release writes past the list: over its `m_size`, then over the stack. Checking the size in
  `push_back()` would cost a branch on every generated move and leave nothing good to do on overflow; reject such
  positions in `Board(fen)` instead, by throwing `std::invalid_argument` (`UciEngine` already catches it and ignores the
  command): exactly one king per side, at most 8 pawns per side and none on ranks 1 or 8, no more promoted pieces
  (queens, rooks, bishops, knights above 1/2/2/2) than missing pawns, and the side not to move not in check. The
  material check is the one that bounds the move count: the check rule also rejects the 26-queen position, but a quick
  search found positions passing it with 229 moves, too close to 256 to rely on. These checks do not prove that every
  accepted position stays under 256 moves, but with at most 9 queens a side the margin over 218 is large. Add the FEN above as a regression
  test, and keep the assertion in `push_back()`. Part of the next item.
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
