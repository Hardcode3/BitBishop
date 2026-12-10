# Move ordering

How to make BitBishop search its best moves first, adapted to its structure: legal move generation into a
`MoveList`, a fail-hard `negamax()` with `quiesce()`, iterative deepening in `SearchWorker`, and shared search state in
`SearchContext`. This is the first item of [todo.md](todo.md), "Order moves before searching them".

## Status

On the `basic_move_ordering` branch:

| Part                                                             | State                                        |
|------------------------------------------------------------------|----------------------------------------------|
| `OrderingScores`, MVV-LVA constants and their `static_assert`s   | Done                                         |
| `OrderingTables`: killers, history and their methods             | Done                                         |
| `mvv_lva()` and `score_move()`                                   | Done                                         |
| `OrderedMoves`                                                   | Declared: fix it and define it (sections 7.1 and 7.2) |
| `SearchContext`                                                  | Holds the tables: add `{}` and the previous best move (7.3) |
| Search loops and beta cutoffs                                    | To do (7.4)                                  |
| `SearchWorker`                                                   | `static_assert` done; previous best move to do (7.5) |
| Score test ([test_search_scores.cpp](tests/bitbishop/engine/search/test_search_scores.cpp)) | Done |
| Unit tests of the ordering                                       | To do (7.6)                                  |

Every remaining step of section 7 was checked on a scratch copy of the branch: it builds without warnings, passes
clang-tidy, keeps every score of the score test, and passes the unit tests of section 7.6.

## 1. Why ordering matters

Alpha-beta stops searching a node as soon as one move gives `alpha >= beta`. The earlier that move comes, the fewer
of its siblings get searched. With perfect ordering, alpha-beta visits roughly the square root of the nodes of the full
tree, so it can search about twice as deep in the same time.

BitBishop searches moves in the order [legal_moves.cpp](src/bitbishop/movegen/legal_moves.cpp) generates them: king
moves, castling, knights, bishops, rooks, queens, then pawns. King moves are usually the worst moves on the board, and
they come first. `quiesce()` has the same problem: it tries `KxP` before `PxQ`. Quiescence is where this hurts most.
Each bad capture tried first opens its own chain of captures before a good capture raises `alpha`.

Nodes searched by a fixed-depth `negamax()` call, before ordering, with captures ordered by MVV-LVA only, and with the
complete ordering of this document (MVV-LVA, killers, history):

| Position                                                                     | Depth | Before     | MVV-LVA only | Complete |
|------------------------------------------------------------------------------|-------|------------|--------------|----------|
| Kiwipete `r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -`   | 1     | 5,771,290  | 5,563        | 5,587    |
| Kiwipete                                                                     | 2     | 58,884,536 | 5,757        | 5,781    |
| Italian game `r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R b KQkq -`  | 4     | 416,080    | 44,823       | 28,507   |
| Rook endgame `8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -`                         | 5     | 25,355     | 17,253       | 14,019   |
| Start position                                                               | 5     | 62,806     | 53,371       | 29,819   |

- **Same results:** the root score and best move are identical in every case.
- **Quiescence is the culprit:** ordering only `quiesce()` already takes Kiwipete at depth 1 from 5.77M to 18.6K
  nodes.
- **Quiet moves:** where captures are rare, such as the start position, killers and history make the difference.
- **Not measured here:** these calls search one depth directly, so the previous iteration's best move (section 7.5)
  plays no part. In a real `go`, iterative deepening adds it on top.

## 2. Design

Keep the generator as it is: it builds the full legal `MoveList` at once. Add one layer between generation and the
search loop:

```
generate_legal_moves → OrderedMoves (scores every move, iterates best first) → range-for of the search
```

| File                                                                           | Holds                                                                                    |
|--------------------------------------------------------------------------------|------------------------------------------------------------------------------------------|
| [include/bitbishop/engine/ordering.hpp](include/bitbishop/engine/ordering.hpp) | `OrderingScores`, the MVV-LVA constants, `MAX_PLY`, `OrderingTables`, `mvv_lva()`, `score_move()`, `OrderedMoves` |
| [src/bitbishop/engine/ordering.cpp](src/bitbishop/engine/ordering.cpp)         | The definitions of `OrderingTables` and `OrderedMoves`                                   |
| [include/bitbishop/engine/search.hpp](include/bitbishop/engine/search.hpp)     | `SearchContext` holds an `OrderingTables` and the previous iteration's best move         |
| [src/bitbishop/engine/search.cpp](src/bitbishop/engine/search.cpp)             | Both search loops iterate an `OrderedMoves`; beta cutoffs update the tables              |
| [src/bitbishop/uci/search_worker.cpp](src/bitbishop/uci/search_worker.cpp)     | Hands the previous best move to each iteration                                           |

- **Dependencies:** `search.hpp` includes `ordering.hpp`, never the reverse, so there is no include cycle. CMake globs
  both folders: no CMake change is needed.
- **Header or source:** a function defined in a header must be `inline` (as `mvv_lva()` and `score_move()` are), or
  every `.cpp` that includes the header defines it again and the link fails with "multiple definition". Longer
  functions belong in `ordering.cpp`.
- **No legality checks:** a killer move or the previous best move comes from another node, and may be illegal here.
  The lists hold only legal moves, and a move only gets a bonus if it is in the list, so no check is needed. Comparing
  two `Move`s is a 16-bit comparison.
- **Own design:** this is the classic "score every move, then pick the best remaining one" technique. It is written
  from scratch for BitBishop's legal move lists and borrows no code from other engines. In particular, it shares
  nothing with Stockfish's GPLv3 `MovePicker`, which BitBishop's MIT license could not include.

## 3. `OrderingScores`: the score of each kind of move

Every move gets one `int` score, and `OrderedMoves` hands out higher scores first. The scores are grouped in tiers
whose ranges never overlap, so a move of a higher tier always comes before a move of a lower one, whatever the details
inside each tier.

```cpp
struct OrderingScores {
  static CX_VALUE int PRIORITY = 1'000'000;        ///< Best move of the previous iteration, later the TT move
  static CX_VALUE int CAPTURE = 100'000;           ///< Base of captures and queen promotions, plus mvv_lva()
  static CX_VALUE int QUEEN_PROMOTION_BONUS = 50;  ///< Added to CAPTURE for a queen promotion
  static CX_VALUE int KILLER_1 = 90'000;           ///< Most recent killer move of the ply
  static CX_VALUE int KILLER_2 = 80'000;           ///< Older killer move of the ply
  static CX_VALUE int HISTORY_MAX = 50'000;        ///< History scores of quiet moves stay in [QUIET, HISTORY_MAX)
  static CX_VALUE int QUIET = 0;                   ///< Quiet move that never caused a cutoff
  static CX_VALUE int UNDERPROMOTION = -1;         ///< Promotion to a knight, bishop or rook, capture or not
};
```

The resulting tiers, from first searched to last:

| Tier            | Score             | Moves                                                                   |
|-----------------|-------------------|-------------------------------------------------------------------------|
| Priority        | 1,000,000         | Previous iteration's best move at the root; later the TT move           |
| Captures        | 99,995 to 100,090 | Captures and queen promotions: `CAPTURE + mvv_lva()` (+ the bonus)      |
| Killer 1        | 90,000            | The most recent quiet move that caused a cutoff at this ply             |
| Killer 2        | 80,000            | The previous one                                                        |
| History         | 0 to 49,999       | Other quiet moves: `QUIET +` their history score                        |
| Underpromotions | -1                | Promotions to anything but a queen                                      |

### Each value

- **`PRIORITY = 1,000,000`:** the best move found by the previous, shallower iteration. It is the move most likely
  to be best again, so it beats everything. Only its rank matters: any value above the capture tier works.
- **`CAPTURE = 100,000`:** the base of the tactical tier. `mvv_lva()` (section 4) adds between -5 (king takes pawn)
  and +40 (pawn takes queen), so the tier spans 99,995 to 100,040, plus the promotion bonus. It must stay above
  `KILLER_1` even with the lowest `mvv_lva()`. The tier sits above the killers because a capture changes material
  right away and causes most cutoffs. A capture that loses material (`QxP` with the pawn defended) still comes before
  the killers. Static exchange evaluation fixes that later (section 9).
- **`QUEEN_PROMOTION_BONUS = 50`:** decides where a queen promotion sits among the captures. A quiet promotion
  scores `CAPTURE + 50`, and a capturing promotion adds its `mvv_lva()` too (up to `CAPTURE + 90`, pawn takes a queen
  and promotes). With 50, above the highest `mvv_lva()` (40), queen promotions come before every capture: a promotion
  gains a queen for a pawn, about 800 centipawns at once, more than any capture except taking a queen.
- **`KILLER_1 = 90,000` and `KILLER_2 = 80,000`:** below the captures and above every quiet move. Slot 0 holds the
  most recent killer, which is more likely to apply again, so it scores higher.
- **`HISTORY_MAX = 50,000`:** the bound that keeps history scores below the killers. The gap to `KILLER_2` is not
  wasted space. One update adds `depth²` (at most `MAX_PLY² = 4,096`) before the table is halved (section 5), so even
  an entry caught between the update and the halving stays below 54,096, far from 80,000.
- **`QUIET = 0`:** a quiet move that never caused a cutoff. Such moves are tied, and `OrderedMoves` then keeps a
  deterministic order, so node counts stay reproducible from run to run.
- **`UNDERPROMOTION = -1`:** below every quiet move, because history scores are never negative. A knight promotion
  is sometimes the only good move (a promotion with check, or a fork), so it is still searched, just last. This test
  comes before the capture test, so capturing underpromotions are last as well.

The tier gaps between these values are arbitrary: only their order matters. The `static_assert`s of
[ordering.hpp](include/bitbishop/engine/ordering.hpp) check it at compile time, so a later change cannot make two
tiers overlap. Under coverage builds `CX_FN` and `CX_INLINE` are not `constexpr` (see
[config.hpp](include/bitbishop/config.hpp)), which is why those constants are `CX_VALUE` and piece indexes are read with
`static_cast` instead of `to_index()`.

**Struct, not enum.** An unscoped `enum` would put `PRIORITY`, `CAPTURE` and `UNDERPROMOTION` directly in
`bitbishop::engine`, where a bare `CAPTURE` would compile anywhere in the engine. That is the reason
[evaluation.hpp](include/bitbishop/engine/evaluation.hpp) groups `MaterialValue` in a struct. An `enum class` avoids
the leak but needs a `static_cast<int>` at every use, and `score_move()` does arithmetic on these values.

## 4. MVV-LVA and `score_move()`

**MVV-LVA** stands for "Most Valuable Victim, Least Valuable Attacker". Try `PxQ` before `QxQ`, and `QxQ` before
`QxP`. Taking a big piece with a small one is the capture most likely to be good and to cause a cutoff.

`mvv_lva()` is indexed from 0 (pawn) to 5 (king): pawn captures score -5 to 0, knight captures 5 to 10, up to queen
captures 35 to 40. Negative values are fine, since `CAPTURE` is added to them. En passant lands on an empty square, so
its victim is read as a pawn. It uses the piece order of `Piece::Type` rather than `MaterialValue`. As an attacker,
`KING = 20'000` would push every king capture below the quiet moves, even though a legal king capture always wins its
piece: the generator never lets the king take a defended piece.

`score_move()` gives a move its tier, testing the tiers in order:

1. **The priority move.** When there is none, the caller passes `Move::null()`, which is never a legal move.
2. **Underpromotions**, before the capture test, so capturing underpromotions are last as well.
3. **Captures and queen promotions.**
4. **The two killers of the ply.**
5. **History**, for every other quiet move.

## 5. `OrderingTables`: what the search learns

The priority move and MVV-LVA only need the board. Quiet moves have no such hint, so the search learns which quiet
moves work, from the beta cutoffs it finds. `OrderingTables` holds that knowledge:

- `killers[ply][slot]`: quiet moves that caused a beta cutoff at this ply, the most recent in slot 0.
- `history[side][from][to]`: sum of `depth²` over the beta cutoffs this quiet move caused, below `HISTORY_MAX`.

### The `{}` initializers are required

`Move`'s default constructor is trivial on purpose (see [move.hpp](include/bitbishop/move.hpp)), so a
`std::array<Move, N>` without an initializer holds garbage. The `{}` on `killers` and `history` value-initializes
every element: killers start as `Move::null()`, which matches no legal move, and history starts at 0.

### Killer moves

A quiet move that refutes one position often refutes its siblings too: the positions at the same ply, reached by a
different opponent move. A fork or a mate threat usually works whatever the opponent just played. So the table is
indexed by **ply**, the distance from the root, which `negamax()` already receives: siblings share a ply, but not
always a remaining depth.

- **Two slots:** one slot would be overwritten whenever two refutations alternate. Two is the usual choice, and more
  slots rarely help.
- **Storing slot 0 again changes nothing:** otherwise the move would also be copied into slot 1, and the other killer
  would be lost.
- **Quiet moves only:** captures are already ordered first by MVV-LVA, so a killer slot spent on a capture would
  be wasted.
- **Size:** 64 plies × 2 moves × 2 bytes, 256 bytes.

### History

Killers remember two moves per ply. History gives every quiet move a score: how often that move caused a cutoff
anywhere in the tree. The table is indexed by side and by the move's squares: `e2e4` means a different move for each
side.

- **Why `depth²`:** a cutoff with many plies left prunes a much larger subtree than one near the leaves, so it is
  worth more. `depth²` is the classic weight: it rewards deep cutoffs strongly without letting a single one dominate.
- **Why halve the whole table:** capping each entry at `HISTORY_MAX` would make all strong moves tie at the cap.
  Halving the side's whole table keeps every relative order and slowly forgets old cutoffs, which may come from parts
  of the tree that no longer matter. Before the update an entry is below 50,000 and it gains at most 4,096, so after
  the halving every entry is below `HISTORY_MAX` again.
- **Size:** 2 sides × 64 × 64 × 4 bytes, 32 KiB. `SearchContext` lives on the worker thread's stack, and 32 KiB fits
  even in Windows' default 1 MiB thread stack.

### Lifetime

`SearchWorker::run()` creates one `SearchContext` per `go` command. The tables therefore:

- start empty for each new search: what the previous move's search learned does not leak into a different position;
- persist across the iterations of iterative deepening, which is where they pay off: depth d starts with the killers
  and history found at depth d-1.

`MAX_PLY` must cover every ply `negamax()` reaches. The worker caps the depth at `MAX_DEPTH = 50`, and `negamax()`
only orders moves at plies below the depth. The `static_assert` in
[search_worker.cpp](src/bitbishop/uci/search_worker.cpp) ties the two together.

## 6. `OrderedMoves`: iterating the moves best first

`OrderedMoves` is a range over a `MoveList` whose iterator hands out the best remaining move. The search loops keep
their range-for:

```cpp
for (const Move move : OrderedMoves(legal_moves, board, context.ordering_tbl, ply, priority_move)) {
  // loop body unchanged
}
```

How it works:

- **The constructor scores every move once,** into `m_scores`, in the same order as the list. It runs before the
  first move is played. That matters: `board` in the search is a reference to the live board, and `apply_move()`
  changes it.
- **Iterating selects lazily.** `begin()` and each `++` call `bring_best_to(index)`, which finds the highest score in
  `[index, size)` and swaps that move and its score into `index`. It's a selection sort done one step at a time. Most
  nodes cut off after one or two moves once ordering is good, and the moves after the cutoff are never ordered.
- **The `MoveList` is reordered in place.** Nothing reads it after the loop, so that's harmless.
- **The end is a sentinel:** `end()` returns `std::default_sentinel_t`, and the iterator equals it once its index
  reaches the size of the list. There's no "end iterator" to keep in sync with the swaps.

Design points:

- **Input iterator.** `operator*` returns the `Move` by value (it's 2 bytes) and the range can only be walked forward.
  That's all a range-for needs. The unit tests check `std::input_iterator` and `std::sentinel_for` with
  `static_assert`, so the range also works with `std::ranges` algorithms.
- **Lifetime in a range-for.** `for (... : OrderedMoves(...))` binds the temporary `OrderedMoves` to a hidden
  reference that lives until the end of the loop. The `MoveList` it points to is a local of the search function and
  outlives the loop too.
- **Copy and move are deleted.** Iterators hold a pointer to their `OrderedMoves`: a copy would leave them pointing
  at the original. The range-for above never copies it, since C++17 builds the temporary in place.
- **A pointer to the list, not a reference.** clang-tidy (`cppcoreguidelines-avoid-const-or-ref-data-members`)
  rejects reference members, because they make the class impossible to assign. The constructor still takes a
  reference, so the pointer is never null.
- **Two constructors.** The quiescence search has no ply and no killers, and its moves are all captures: it orders
  them by `mvv_lva()` alone. The main search uses `score_move()` and every tier.

## 7. Remaining steps

### 7.1 Fix the declaration in `ordering.hpp`

clang-tidy and the compiler flag these points in the current declaration:

| Problem                                                         | Fix                                                               |
|-----------------------------------------------------------------|-------------------------------------------------------------------|
| `void operator+(int)` is a typo for the postfix `++`            | `void operator++(int /*unused*/) noexcept { ++*this; }`. Without it, the iterator is not a `std::input_iterator` |
| `MoveList& m_moves` is a reference member (clang-tidy error)    | `MoveList* m_moves`, dereferenced as `*m_moves` / `m_moves->`     |
| Unnamed parameters of `operator++(int)` and `operator==` (clang-tidy error) | Name them in a comment: `int /*unused*/`, `std::default_sentinel_t /*end*/` |
| No constructor for the quiescence search                        | Add `OrderedMoves(MoveList& moves, const Board& board) noexcept;` |
| Copies would break iterators                                    | Delete copy and move, as `SearchWorker` does                      |
| `MAX_PLY` is an `int`, compared with `std::size_t` plies         | `inline CX_VALUE std::size_t MAX_PLY = 64;`: it's an array size, and the `static_assert`s already cast it |

The complete class, with the documentation in the style of the rest of the engine:

```cpp
/**
 * @brief The moves of a MoveList, iterated best score first: `for (const Move move : OrderedMoves(...))`.
 *
 * The constructor scores every move once. Iterating then swaps the best remaining move into place (a lazy selection
 * sort): a node that cuts off after one or two moves never pays for ordering the others. The MoveList is reordered in
 * place, and must outlive the OrderedMoves.
 */
class OrderedMoves {
 public:
  /**
   * @brief Input iterator over the moves, best first. Incrementing selects the next best move.
   */
  class iterator {
   public:
    using value_type = Move;
    using difference_type = std::ptrdiff_t;

    iterator() = default;
    iterator(OrderedMoves* owner, std::size_t index) noexcept : m_owner(owner), m_index(index) {
      m_owner->bring_best_to(m_index);
    }

    [[nodiscard]] Move operator*() const noexcept { return (*m_owner->m_moves)[m_index]; }
    iterator& operator++() noexcept {
      m_owner->bring_best_to(++m_index);
      return *this;
    }
    void operator++(int /*unused*/) noexcept { ++*this; }
    [[nodiscard]] bool operator==(std::default_sentinel_t /*end*/) const noexcept {
      return m_index == m_owner->m_moves->size();
    }

   private:
    OrderedMoves* m_owner = nullptr;  ///< Range iterated; it holds the moves and their scores
    std::size_t m_index = 0;          ///< Position of the current move in the list
  };

  /**
   * @brief Orders captures by mvv_lva(), for the quiescence search.
   * @pre Every move of @p moves is a capture.
   */
  OrderedMoves(MoveList& moves, const Board& board) noexcept;

  /**
   * @brief Orders every legal move by score_move(), for the main search.
   */
  OrderedMoves(MoveList& moves, const Board& board, const OrderingTables& tables, int ply, Move priority_move) noexcept;

  // Iterators point to the range: it must stay where it was built
  OrderedMoves(const OrderedMoves&) = delete;
  OrderedMoves& operator=(const OrderedMoves&) = delete;
  OrderedMoves(OrderedMoves&&) = delete;
  OrderedMoves& operator=(OrderedMoves&&) = delete;
  ~OrderedMoves() = default;

  [[nodiscard]] iterator begin() noexcept { return {this, 0}; }
  [[nodiscard]] static std::default_sentinel_t end() noexcept { return {}; }

 private:
  MoveList* m_moves;                                   ///< Moves to order, never null: a pointer, not a reference
  std::array<int, MoveList::MAX_MOVE_COUNT> m_scores;  ///< Score of each move; uninitialized past m_moves->size()

  /**
   * @brief Swaps the best-scored move of [index, size) into index. Does nothing past the end of the list.
   */
  void bring_best_to(std::size_t index) noexcept;
};
```

`iterator` reaches the private `m_moves` and `bring_best_to()` of `OrderedMoves`: a nested class has the same access
as a member. Its inline functions can use `OrderedMoves` before the end of its definition, because member function
bodies are compiled once the enclosing class is complete.

### 7.2 Define it in `ordering.cpp`

```cpp
// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init): only the scores of the moves are written, like MoveList
OrderedMoves::OrderedMoves(MoveList& moves, const Board& board) noexcept : m_moves(&moves) {
  for (std::size_t i = 0; i < moves.size(); ++i) {
    assert(moves[i].is_capture());
    m_scores[i] = mvv_lva(board, moves[i]);
  }
}

// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init): only the scores of the moves are written, like MoveList
OrderedMoves::OrderedMoves(MoveList& moves, const Board& board, const OrderingTables& tables, int ply,
                           Move priority_move) noexcept
    : m_moves(&moves) {
  for (std::size_t i = 0; i < moves.size(); ++i) {
    m_scores[i] = score_move(moves[i], board, tables, ply, priority_move);
  }
}

void OrderedMoves::bring_best_to(std::size_t index) noexcept {
  MoveList& moves = *m_moves;
  if (index >= moves.size()) {
    return;
  }
  std::size_t best = index;
  for (std::size_t i = index + 1; i < moves.size(); ++i) {
    if (m_scores[i] > m_scores[best]) {
      best = i;
    }
  }
  std::swap(moves[best], moves[index]);
  std::swap(m_scores[best], m_scores[index]);
}
```

- **Strict `>`:** among equal scores, the first one found wins. The order stays deterministic, so node counts are
  reproducible.
- **Past the end:** the final `++` moves the index to `size()`, and `bring_best_to()` returns at once. The iterator
  then equals the sentinel and the loop ends.

clang-tidy also flags three points in the existing code of `ordering.cpp`:

- **Includes:** add `#include <bitbishop/board.hpp>`, `<bitbishop/move.hpp>` and `<utility>` (for `std::swap`), as
  `misc-include-cleaner` asks for the headers of every name used.
- **`halve_scores`:** declare the lambda `const`, and drop its empty `()`: `const auto halve_scores = [&table] { ... };`.

### 7.3 `SearchContext`

In [search.hpp](include/bitbishop/engine/search.hpp):

```cpp
  OrderingTables ordering_tbl{};            ///< Killer moves and history, learned across iterations
  Move previous_best_move = Move::null();   ///< Searched first at the root: best move of the previous iteration
```

The `{}` also removes today's build warning. `search_worker.cpp` builds the context with
`{.stop_flag = &stop_flag}`, and clang warns (`-Wmissing-designated-field-initializers`) about a member left out
of a designated initializer if it has no default member initializer. `previous_best_move` needs its `= Move::null()`
for the same reason, and because `Move()` leaves it uninitialized.

### 7.4 The search loops and the beta cutoff

In [search.cpp](src/bitbishop/engine/search.cpp), include `<bitbishop/engine/ordering.hpp>`, then change only the
headers of the two loops:

```cpp
// quiesce()
for (const Move move : OrderedMoves(legal_moves, board)) {

// negamax(), just after int bestScore = ALPHA_INIT;
const Move priority_move = ply == 0 ? context.previous_best_move : Move::null();
for (const Move move : OrderedMoves(legal_moves, board, context.ordering_tbl, ply, priority_move)) {
```

The loop variable becomes `const Move` instead of `const Move&`: the iterator returns moves by value.

At the beta cutoff in `negamax()`, the move has already been reverted, so `board` is back at the current node:

```cpp
if (alpha >= beta) {
  if (!move.is_capture() && !move.is_promotion()) {  // MVV-LVA already orders these
    context.ordering_tbl.store_killer(ply, move);
    context.ordering_tbl.update_history(board.get_side_to_move(), move, depth);
  }
  best.score = beta;
  return best;
}
```

Only real cutoffs count. The early returns on `stop_requested()` are not cutoffs, and they return before this code.

### 7.5 `SearchWorker`: the previous best move

`SearchWorker::run()` does iterative deepening, but each iteration starts from scratch. The best move at depth d-1 is
the best guess for depth d. Searching it first gives the root a strong `alpha` right away, so the other root moves are
refuted cheaply. In [search_worker.cpp](src/bitbishop/uci/search_worker.cpp), first line of
`perform_search_at_depth`:

```cpp
const auto perform_search_at_depth = [&](int depth) {
  context.previous_best_move = current_best_report.best.move;
```

Two further worker changes are worth a separate pull request:

- **Iterate fixed-depth searches too.** `go depth 8` and `bench depth 8` call `negamax(8)` once, so they get no
  previous best move and start with empty tables. Iterating from 1 to N, as most engines do, is usually cheaper with
  good ordering: the shallow iterations cost little and make the deep one faster. `bench depth N` then measures the
  whole run, so take new reference numbers.
- **Keep the result of an interrupted iteration.** Once the previous best move is searched first, any root move that
  replaces it in a cut-short iteration has beaten it at the new depth. `negamax()` already ignores a root move whose
  subtree was interrupted, so the worker can keep the partial result instead of discarding it.

### 7.6 Unit tests

[test_search_scores.cpp](tests/bitbishop/engine/search/test_search_scores.cpp) checks that ordering never changes a
score. Once Kiwipete is fast, add it there: its score is 75 at depths 1 and 2.

The tests below check the ordering itself. They pass against the steps above. Put them in
`tests/bitbishop/engine/ordering/test_ordered_moves.cpp`: the test CMake globs recursively, and runs them in the quick
tier.

```cpp
#include <gtest/gtest.h>

#include <algorithm>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/engine/ordering.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/square.hpp>
#include <cstddef>
#include <iterator>
#include <vector>

namespace bitbishop::testing {

using namespace engine;
using namespace squares;

static_assert(std::input_iterator<OrderedMoves::iterator>);
static_assert(std::sentinel_for<std::default_sentinel_t, OrderedMoves::iterator>);

namespace {

/// The moves in the order OrderedMoves hands them out
std::vector<Move> ordered(MoveList& moves, const Board& board, const OrderingTables& tables, int ply,
                          Move priority_move) {
  std::vector<Move> result;
  for (const Move move : OrderedMoves(moves, board, tables, ply, priority_move)) {
    result.push_back(move);
  }
  return result;
}

}  // namespace

TEST(OrderedMovesTest, ReturnsEveryMoveExactlyOnce) {
  const Board board("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
  MoveList moves;
  movegen::generate_legal_moves(moves, board);
  const std::vector<Move> generated(moves.begin(), moves.end());
  const OrderingTables tables{};

  const std::vector<Move> result = ordered(moves, board, tables, 0, Move::null());

  EXPECT_EQ(result.size(), generated.size());
  EXPECT_TRUE(std::ranges::is_permutation(result, generated));
}

TEST(OrderedMovesTest, PawnTakesQueenBeforeQueenTakesPawn) {
  const Board board("7k/p7/8/3q4/Q1P5/8/8/4K3 w - - 0 1");
  MoveList captures;
  movegen::generate_legal_capture_moves(captures, board);

  std::vector<Move> result;
  for (const Move move : OrderedMoves(captures, board)) {
    result.push_back(move);
  }

  ASSERT_EQ(result.size(), 2U);
  EXPECT_EQ(result[0], Move::make_capture(C4, D5));
  EXPECT_EQ(result[1], Move::make_capture(A4, A7));
}

TEST(OrderedMovesTest, PriorityMoveComesFirst) {
  const Board board;  // Start position: no capture
  MoveList moves;
  movegen::generate_legal_moves(moves, board);
  const OrderingTables tables{};
  const Move priority_move = Move::make_quiet(G1, F3);

  const std::vector<Move> result = ordered(moves, board, tables, 0, priority_move);

  ASSERT_FALSE(result.empty());
  EXPECT_EQ(result.front(), priority_move);
}

TEST(OrderedMovesTest, KillersThenHistoryBeforeOtherQuietMoves) {
  const Board board;
  MoveList moves;
  movegen::generate_legal_moves(moves, board);
  OrderingTables tables{};
  tables.store_killer(3, Move::make_quiet(B1, C3));
  tables.store_killer(3, Move::make_quiet(G1, F3));  // Most recent: slot 0
  tables.update_history(Color::WHITE, Move::make_double_pawn_push(E2, E4), 4);

  const std::vector<Move> result = ordered(moves, board, tables, 3, Move::null());

  ASSERT_GE(result.size(), 3U);
  EXPECT_EQ(result[0], Move::make_quiet(G1, F3));
  EXPECT_EQ(result[1], Move::make_quiet(B1, C3));
  EXPECT_EQ(result[2], Move::make_double_pawn_push(E2, E4));
}

TEST(OrderingTablesTest, StoringTheFirstKillerAgainKeepsTheSecond) {
  OrderingTables tables{};
  const Move first = Move::make_quiet(G1, F3);
  const Move second = Move::make_quiet(B1, C3);
  tables.store_killer(5, second);
  tables.store_killer(5, first);

  tables.store_killer(5, first);

  EXPECT_EQ(tables.killers[5][0], first);
  EXPECT_EQ(tables.killers[5][1], second);
}

TEST(OrderingTablesTest, HistoryIsHalvedBeforeReachingTheKillers) {
  OrderingTables tables{};
  const Move move = Move::make_quiet(G1, F3);
  const Move other = Move::make_quiet(B1, C3);
  tables.update_history(Color::WHITE, other, 10);  // 100

  constexpr std::size_t DEEP = 50;  // Adds 2'500 per cutoff
  for (int i = 0; i < 40; ++i) {
    tables.update_history(Color::WHITE, move, DEEP);
    EXPECT_LT(tables.get_history_score(Color::WHITE, move), OrderingScores::HISTORY_MAX);
  }

  EXPECT_LT(tables.get_history_score(Color::WHITE, other), 100);  // Halved with the rest of the table
  EXPECT_EQ(tables.get_history_score(Color::BLACK, move), 0);     // The other side's table is untouched
}

}  // namespace bitbishop::testing
```

A sensible split into pull requests: sections 7.1 to 7.4 and 7.6 in one (the search can't use half of it), then 7.5,
then the two optional worker changes.

## 8. Measuring as you go

- **Node counts:** unlike times, node counts are deterministic. Run `bench depth N` on the positions of section 1
  before and after each change. Type the commands into the running engine: if its input closes, it stops before
  searching.
- **First-move cutoff rate:** this is optional, but it's the most direct measure of ordering quality. Add
  `beta_cutoffs` and `first_move_cutoffs` to `SearchStats` and print them in the bench line. Well-ordered engines
  typically get over 90% of their cutoffs on the first move tried.
- **Checks before each pull request:** `ctest --preset quick-validation-clang-debug` for the tests, and clang-tidy,
  which CI runs with warnings as errors.

## 9. After this

1. **Transposition table:** its move goes into the priority slot at every node, not just the root. That is usually
   the next biggest ordering gain, and the reason the slot is a parameter rather than a root-only rule.
2. **SEE (static exchange evaluation):** splits captures into winning and losing ones. Losing captures can then go
   after the killers, and quiescence can skip them entirely.
3. **PVS and late move reductions:** both only pay off once ordering is good.
