# Move ordering

How to make BitBishop search its best moves first, adapted to its structure: legal move generation into a
`MoveList`, a fail-hard `negamax()` with `quiesce()`, iterative deepening in `SearchWorker`, and shared search state in
`SearchContext`. This is the first item of [todo.md](todo.md), "Order moves before searching them".

## 1. Why ordering matters

Alpha-beta stops searching a node as soon as one move gives `alpha >= beta`. The earlier that move comes, the fewer
of its siblings get searched. With perfect ordering, alpha-beta visits roughly the square root of the nodes of the full
tree, so it can search about twice as deep in the same time.

BitBishop searches moves in the order [legal_moves.cpp](src/bitbishop/movegen/legal_moves.cpp) generates them: king
moves, castling, knights, bishops, rooks, queens, then pawns. King moves are usually the worst moves on the board, and
they come first. `quiesce()` has the same problem: it tries `KxP` before `PxQ`. Quiescence is where this hurts most.
Each bad capture tried first opens its own chain of captures before a good capture raises `alpha`.

A throwaway prototype sorted captures by MVV-LVA (section 4) and put them first in both searches:

| Position                                                                   | Depth | Nodes before | Captures ordered |
|----------------------------------------------------------------------------|-------|--------------|------------------|
| Kiwipete `r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -` | 1     | 5,771,290    | 5,563            |
| Kiwipete                                                                   | 2     | 58,884,536   | 5,757            |
| Italian game `r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R b KQkq -` | 4     | 416,080      | 44,823           |
| Rook endgame `8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -`                       | 5     | 25,355       | 17,253           |
| Start position                                                             | 5     | 62,806       | 53,371           |

- **Same results:** the root score and best move were identical in every case.
- **Quiescence is the culprit:** ordering only `quiesce()` already took Kiwipete at depth 1 from 5.77M to 18.6K nodes.
- **Start position:** there are few captures yet, so killer moves and history (steps 3 and 4) are what help there.

## 2. Design

Keep the generator as it is: it builds the full legal `MoveList` at once. Add one layer between generation and the
search loop:

```
generate_legal_moves → MovePicker (scores every move, returns them best first) → search loop
```

| File                                                                     | Holds                                                                                          |
|--------------------------------------------------------------------------|------------------------------------------------------------------------------------------------|
| [include/bitbishop/engine/ordering.hpp](include/bitbishop/engine/ordering.hpp) | `OrderScore`, the MVV-LVA constants, `MAX_PLY`, `OrderingTables`, `mvv_lva()`, `score_move()`, `MovePicker` (declarations) |
| [src/bitbishop/engine/ordering.cpp](src/bitbishop/engine/ordering.cpp)   | Their definitions                                                                              |
| [include/bitbishop/engine/search.hpp](include/bitbishop/engine/search.hpp) | `SearchContext` holds an `OrderingTables` and the previous iteration's best move               |
| [src/bitbishop/engine/search.cpp](src/bitbishop/engine/search.cpp)       | Both search loops use a `MovePicker`; beta cutoffs update the tables                           |
| [src/bitbishop/uci/search_worker.cpp](src/bitbishop/uci/search_worker.cpp) | Hands the previous best move to each iteration                                                 |

- **Dependencies:** `search.hpp` includes `ordering.hpp`, never the reverse, so there is no include cycle. CMake globs
  both folders: no CMake change is needed.
- **Header or source:** only declarations, constants and classes go in `ordering.hpp`. A function defined in a header
  without `inline` is defined again in every `.cpp` that includes it, and the link fails with "multiple definition".
  `search.hpp` is included by several sources, so this happens as soon as `ordering.hpp` defines `mvv_lva()` there.
- **No legality checks:** a killer move or the previous best move comes from another node, and may be illegal here.
  The lists hold only legal moves, and a move only gets a bonus if it is in the list, so no check is needed. Comparing
  two `Move`s is a 16-bit comparison.

## 3. `OrderScore`: the score of each kind of move

Every move gets one `int` score, and the picker searches higher scores first. The scores are grouped in tiers whose
ranges never overlap, so a move of a higher tier always comes before a move of a lower one, whatever the details
inside each tier.

```cpp
/**
 * @brief Move ordering scores: a move of a higher tier is always searched before a move of a lower one.
 *
 * Grouped in a struct, like MaterialValue, rather than an unscoped enum: the names do not leak into the engine
 * namespace, while staying plain integers that score_move() adds to.
 */
struct OrderScore {
  static CX_VALUE int PRIORITY = 1'000'000;         ///< Best move of the previous iteration, later the TT move
  static CX_VALUE int CAPTURE = 100'000;            ///< Base of captures and queen promotions, plus mvv_lva()
  static CX_VALUE int QUEEN_PROMOTION_BONUS = 50;   ///< Added to CAPTURE for a queen promotion
  static CX_VALUE int KILLER_1 = 90'000;            ///< Most recent killer move of the ply
  static CX_VALUE int KILLER_2 = 80'000;            ///< Older killer move of the ply
  static CX_VALUE int HISTORY_MAX = 50'000;         ///< History scores of quiet moves stay in [QUIET, HISTORY_MAX)
  static CX_VALUE int QUIET = 0;                    ///< Quiet move that never caused a cutoff
  static CX_VALUE int UNDERPROMOTION = -1;          ///< Promotion to a knight, bishop or rook, capture or not
};
```

The resulting tiers, from first searched to last:

| Tier            | Score                   | Moves                                                                 |
|-----------------|-------------------------|-----------------------------------------------------------------------|
| Priority        | 1,000,000               | Previous iteration's best move at the root; later the TT move         |
| Captures        | 99,995 to 100,090       | Captures and queen promotions: `CAPTURE + mvv_lva()` (+ the bonus)    |
| Killer 1        | 90,000                  | The most recent quiet move that caused a cutoff at this ply           |
| Killer 2        | 80,000                  | The previous one                                                      |
| History         | 0 to 49,999             | Other quiet moves: `QUIET + ` their history score                     |
| Underpromotions | -1                      | Promotions to anything but a queen                                    |

### Each value

- **`PRIORITY = 1,000,000`:** the best move found by the previous, shallower iteration. It is the move most likely
  to be best again, so it beats everything. Only its rank matters: any value above the capture tier works.
- **`CAPTURE = 100,000`:** the base of the tactical tier. `mvv_lva()` (section 4) adds between -5 (king takes pawn)
  and +40 (pawn takes queen), so the tier spans 99,995 to 100,040, plus the promotion bonus. It must stay above
  `KILLER_1` even with the lowest `mvv_lva()`. The tier sits above the killers because a capture changes material
  right away and causes most cutoffs. A capture that loses material (`QxP` with the pawn defended) still comes before
  the killers. Static exchange evaluation fixes that later (section 8).
- **`QUEEN_PROMOTION_BONUS = 50`:** decides where a queen promotion sits among the captures. A quiet promotion
  scores `CAPTURE + 50`, and a capturing promotion adds its `mvv_lva()` too (up to `CAPTURE + 90`, pawn takes a queen
  and promotes). With 50, above the highest `mvv_lva()` (40), queen promotions come before every capture: a promotion
  gains a queen for a pawn, about 800 centipawns at once, more than any capture except taking a queen.
  - A value of 1 puts a quiet promotion after the captures of a piece and before the captures of a pawn.
  - Both choices are valid. What matters is that the value is a deliberate choice, and the `static_assert`s below
    record it.
- **`KILLER_1 = 90,000` and `KILLER_2 = 80,000`:** below the captures and above every quiet move. Slot 0 holds the
  most recent killer, which is more likely to apply again, so it scores higher.
- **`HISTORY_MAX = 50,000`:** the bound that keeps history scores below the killers. The gap to `KILLER_2` is not
  wasted space. One update adds `depth²` (at most `MAX_PLY² = 4,096`) before the table is halved (section 5), so even
  an entry caught between the update and the halving stays below 54,096, far from 80,000.
- **`QUIET = 0`:** a quiet move that never caused a cutoff. Such moves are tied: the picker then keeps a deterministic
  order, so node counts stay reproducible from run to run.
- **`UNDERPROMOTION = -1`:** below every quiet move, because history scores are never negative. A knight promotion
  is sometimes the only good move (a promotion with check, or a fork), so it is still searched, just last. This test
  comes before the capture test, so capturing underpromotions are last as well.

The tier gaps between these values are arbitrary. Only their order matters, so check it at compile time in
`ordering.hpp`. Under coverage builds `CX_FN` and `CX_INLINE` are not `constexpr` (see
[config.hpp](include/bitbishop/config.hpp)), so the constants used here are `CX_VALUE`, and piece indexes are
read with `static_cast` instead of `to_index()`. The last assertion uses `MAX_PLY` (section 5): place the block after
its definition.

```cpp
/// Difference between the scores of two victims; above the largest attacker index, so the attacker only breaks ties
inline CX_VALUE int MVV_LVA_SCORE_STEP = 10;
/// Lowest mvv_lva(): the king takes a pawn
inline CX_VALUE int MVV_LVA_MIN = (MVV_LVA_SCORE_STEP * static_cast<int>(Piece::PAWN)) - static_cast<int>(Piece::KING);
/// Highest mvv_lva(): a pawn takes a queen
inline CX_VALUE int MVV_LVA_MAX = (MVV_LVA_SCORE_STEP * static_cast<int>(Piece::QUEEN)) - static_cast<int>(Piece::PAWN);

static_assert(MVV_LVA_SCORE_STEP > static_cast<int>(Piece::KING), "Victims never overlap");
static_assert(OrderScore::PRIORITY > OrderScore::CAPTURE + MVV_LVA_MAX + OrderScore::QUEEN_PROMOTION_BONUS);
static_assert(OrderScore::QUEEN_PROMOTION_BONUS > MVV_LVA_MAX, "Queen promotions before every capture");
static_assert(OrderScore::CAPTURE + MVV_LVA_MIN > OrderScore::KILLER_1, "Every capture before the killers");
static_assert(OrderScore::KILLER_1 > OrderScore::KILLER_2);
static_assert(OrderScore::KILLER_2 > OrderScore::HISTORY_MAX + static_cast<int>(MAX_PLY * MAX_PLY));
static_assert(OrderScore::QUIET > OrderScore::UNDERPROMOTION);
```

**Struct, not enum.** An unscoped `enum OrderScore : int` puts `PRIORITY`, `CAPTURE` and `UNDERPROMOTION` directly in
`bitbishop::engine`, where a bare `CAPTURE` compiles anywhere in the engine. That is the reason
[evaluation.hpp](include/bitbishop/engine/evaluation.hpp) groups `MaterialValue` in a struct. An `enum class` avoids
the leak but needs a `static_cast<int>` at every use, and `score_move()` does arithmetic on these values. The struct has
neither problem, and `OrderScore::PRIORITY` reads the same as with an enum.

## 4. MVV-LVA and `score_move()`

**MVV-LVA** stands for "Most Valuable Victim, Least Valuable Attacker". Try `PxQ` before `QxQ`, and `QxQ` before
`QxP`. Taking a big piece with a small one is the capture most likely to be good and to cause a cutoff.

```cpp
int mvv_lva(const Board& board, Move move) noexcept {
  const Piece victim = board.get_piece(move.to());
  const Piece::Type victim_type = victim ? victim.type() : Piece::PAWN;  // En passant lands on an empty square
  const Piece::Type attacker_type = board.get_piece(move.from()).type();
  // Steps of 10 per victim; the attacker (0 to 5) only breaks ties
  return (MVV_LVA_SCORE_STEP * static_cast<int>(to_index(victim_type))) - static_cast<int>(to_index(attacker_type));
}
```

It is indexed from 0 (pawn) to 5 (king), so pawn captures score -5 to 0, knight captures 5 to 10, up to queen captures
35 to 40. Negative values are fine: `CAPTURE` is added to them. It uses the piece order of `Piece::Type` rather than
`MaterialValue`. As an attacker, `KING = 20'000` would push every king capture below the quiet moves, even though a
legal king capture always wins its piece: the generator never lets the king take a defended piece.

`score_move()` gives a move its tier, testing the tiers in order:

```cpp
int score_move(Move move, const Board& board, const OrderingTables& tables, int ply, Move priority_move) noexcept {
  if (move == priority_move) {  // Move::null() when there is none: never a legal move
    return OrderScore::PRIORITY;
  }
  if (move.is_promotion() && move.promotion_type() != Piece::QUEEN) {
    return OrderScore::UNDERPROMOTION;
  }
  if (move.is_capture() || move.is_promotion()) {
    return OrderScore::CAPTURE + (move.is_capture() ? mvv_lva(board, move) : 0) +
           (move.is_promotion() ? OrderScore::QUEEN_PROMOTION_BONUS : 0);
  }
  const auto& killers = tables.killers[static_cast<std::size_t>(ply)];
  if (move == killers[0]) {
    return OrderScore::KILLER_1;
  }
  if (move == killers[1]) {
    return OrderScore::KILLER_2;
  }
  return OrderScore::QUIET + tables.history_score(board.get_side_to_move(), move);
}
```

Every path must return a value: a non-`void` function that ends without `return` is undefined behaviour. Before
steps 3 and 4 exist, end it with `return OrderScore::QUIET;`.

## 5. `OrderingTables`: what the search learns

The priority move and MVV-LVA only need the board. Quiet moves have no such hint, so the search learns which quiet
moves work, from the beta cutoffs it finds. `OrderingTables` holds that knowledge:

```cpp
/// Deepest ply the ordering tables cover: the depth cap of SearchWorker must stay below it
inline CX_VALUE std::size_t MAX_PLY = 64;

/**
 * @brief What move ordering learns during a search: killer moves and history scores of quiet moves.
 *
 * Held by SearchContext: created empty for each "go", and kept across the iterations of iterative deepening, so that
 * depth d starts with what depth d-1 learned.
 */
struct OrderingTables {
  static CX_VALUE std::size_t KILLER_SLOTS = 2;  ///< Killer moves kept per ply

  /// killers[ply][slot]: quiet moves that caused a beta cutoff at this ply, the most recent in slot 0
  std::array<std::array<Move, KILLER_SLOTS>, MAX_PLY> killers{};

  /// history[side][from][to]: sum of depth² over the beta cutoffs this quiet move caused, below HISTORY_MAX
  std::array<std::array<std::array<int, BOARD_SIZE>, BOARD_SIZE>, COLOR_COUNT> history{};

  /** @brief Records @p move, a quiet move that caused a beta cutoff at @p ply, as its first killer. */
  void store_killer(int ply, Move move) noexcept;

  /** @brief Rewards @p move, a quiet move of @p side that caused a beta cutoff with @p depth plies left. */
  void update_history(Color side, Move move, std::size_t depth) noexcept;

  /** @brief History score of @p move for @p side, in [0, HISTORY_MAX). */
  [[nodiscard]] int history_score(Color side, Move move) const noexcept;
};
```

### The `{}` initializers are required

`Move`'s default constructor is trivial on purpose (see [move.hpp](include/bitbishop/move.hpp)), so a
`std::array<Move, N>` without an initializer holds garbage. The `{}` value-initializes every element:
killers start as `Move::null()`, which matches no legal move, and history starts at 0. For the same reason, write
`OrderingTables ordering_tbl{};` in `SearchContext`, like `stats{}`. The member initializers already zero it, but the
`{}` makes the intent visible.

### Killer moves

A quiet move that refutes one position often refutes its siblings too: the positions at the same ply, reached by a
different opponent move. A fork or a mate threat usually works whatever the opponent just played. So the table is
indexed by **ply**, the distance from the root, which `negamax()` already receives: siblings share a ply, but not
always a remaining depth.

```cpp
void OrderingTables::store_killer(int ply, Move move) noexcept {
  assert(ply >= 0 && static_cast<std::size_t>(ply) < MAX_PLY);
  auto& slots = killers[static_cast<std::size_t>(ply)];
  if (slots[0] == move) {
    return;  // Already the first killer: storing it again would also copy it into slot 1, and lose the other killer
  }
  slots[1] = slots[0];
  slots[0] = move;
}
```

- **Two slots:** one slot would be overwritten whenever two refutations alternate. Two is the usual choice, and more
  slots rarely help.
- **Quiet moves only:** captures are already ordered first by MVV-LVA, so a killer slot spent on a capture would
  be wasted.
- **Size:** 64 plies × 2 moves × 2 bytes, 256 bytes.

### History

Killers remember two moves per ply. History gives every quiet move a score: how often that move caused a cutoff
anywhere in the tree. The table is indexed by side and by the move's squares: `e2e4` means a different move for each
side.

```cpp
void OrderingTables::update_history(Color side, Move move, std::size_t depth) noexcept {
  auto& table = history[to_index(side)];
  int& entry = table[move.from().flat_index()][move.to().flat_index()];
  entry += static_cast<int>(depth * depth);
  if (entry >= OrderScore::HISTORY_MAX) {
    for (auto& row : table) {
      for (int& value : row) {
        value /= 2;
      }
    }
  }
}

int OrderingTables::history_score(Color side, Move move) const noexcept {
  return history[to_index(side)][move.from().flat_index()][move.to().flat_index()];
}
```

- **Why `depth²`:** a cutoff with many plies left prunes a much larger subtree than one near the leaves, so it is
  worth more. `depth²` is the classic weight: it rewards deep cutoffs strongly without letting a single one dominate.
- **Why halve the whole table:** capping each entry at `HISTORY_MAX` would make all strong moves tie at the cap.
  Halving the side's whole table keeps every relative order and slowly forgets old cutoffs, which may come from parts
  of the tree that no longer matter. Halving keeps every entry below `HISTORY_MAX`: before the update an entry is below
  50,000, and it gains at most `MAX_PLY²` = 4,096.
- **Size:** 2 sides × 64 × 64 × 4 bytes, 32 KiB. `SearchContext` lives on the worker thread's stack, and 32 KiB fits
  even in Windows' default 1 MiB thread stack.

### Lifetime

`SearchWorker::run()` creates one `SearchContext` per `go` command. The tables therefore:

- start empty for each new search: what the previous move's search learned does not leak into a different position;
- persist across the iterations of iterative deepening, which is where they pay off: depth d starts with the killers
  and history found at depth d-1.

`MAX_PLY` must cover every ply `negamax()` reaches. The worker caps the depth at `MAX_DEPTH = 50` in
[search_worker.cpp](src/bitbishop/uci/search_worker.cpp), and `negamax()` only orders moves at plies below the depth.
Tie the two together there, so that raising one cannot silently break the other:

```cpp
static_assert(static_cast<std::size_t>(MAX_DEPTH) < engine::MAX_PLY, "Killer moves are stored for every ply searched");
```

## 6. `MovePicker`: handing out moves best first

The picker scores every move once, then returns them best first using a lazy selection sort: each `next()` swaps the
best remaining move into place. Once ordering is good, most nodes cut off after one or two moves, so sorting all ~35
moves up front would mostly be wasted work.

```cpp
class MovePicker {
 public:
  /// Quiescence: captures only, scored by mvv_lva()
  MovePicker(MoveList& moves, const Board& board);
  /// Main search: every tier of score_move()
  MovePicker(MoveList& moves, const Board& board, const OrderingTables& tables, int ply, Move priority_move);

  /// Next best move not returned yet, std::nullopt once every move was returned
  [[nodiscard]] std::optional<Move> next() noexcept;

 private:
  MoveList& m_moves;
  std::array<int, MoveList::MAX_MOVE_COUNT> m_scores;  // Uninitialized like MoveList: only [0, size) is written
  std::size_t m_next = 0;
};

std::optional<Move> MovePicker::next() noexcept {
  if (m_next == m_moves.size()) {
    return std::nullopt;
  }
  std::size_t best = m_next;
  for (std::size_t i = m_next + 1; i < m_moves.size(); ++i) {
    if (m_scores[i] > m_scores[best]) {
      best = i;
    }
  }
  std::swap(m_moves[best], m_moves[m_next]);
  std::swap(m_scores[best], m_scores[m_next]);
  return m_moves[m_next++];
}
```

- **Score in the constructor:** `board` in the search is a reference to the live board, and `apply_move()` changes
  it. Scoring every move before the first one is played avoids reading a changed board.
- **clang-tidy:** it will probably want a NOLINT on the uninitialized `m_scores`, for the same reason as the
  `MoveList()` constructor.

## 7. Implementation steps

Each step is small, testable, and measurable on its own. A sensible split into pull requests: steps 0 and 1, then
step 2, then steps 3 and 4.

### Step 0: lock in today's scores

A full-window alpha-beta search returns the same root score whatever the move order: ordering changes node counts,
never the score. [test_search_scores.cpp](tests/bitbishop/engine/search/test_search_scores.cpp) checks this with
scores recorded before any ordering, and it catches bugs that drop or duplicate a move.

- **Kiwipete:** add it once step 1 makes it fast (score 75 at depths 1 and 2). Without ordering it takes minutes in
  debug.
- **Retire the test later:** it holds only while changes are pure ordering. Pruning (null-move pruning, late move
  reductions) legitimately changes scores.

### Step 1: MVV-LVA in both searches (the big win)

Write `OrderScore`, `mvv_lva()`, `score_move()` up to the capture tier (ending with `return OrderScore::QUIET;`) and
`MovePicker`. In `quiesce()` and `negamax()`, only the loop header changes:

```cpp
MovePicker picker(legal_moves, board, context.ordering_tbl, ply, Move::null());  // quiesce(): picker(legal_moves, board)
while (const std::optional<Move> picked = picker.next()) {
  const Move move = *picked;
  // ... loop body unchanged
}
```

### Step 2: search the previous best move first, at the root

`SearchWorker::run()` already does iterative deepening, but each iteration starts from scratch. The best move at depth
d-1 is the best guess for depth d. Searching it first gives the root a strong `alpha` right away, so the other root
moves are refuted cheaply.

```cpp
// SearchContext
Move previous_best_move = Move::null();  ///< Searched first at the root: best move of the previous iteration

// search_worker.cpp, in perform_search_at_depth, just before calling negamax()
context.previous_best_move = current_best_report.best.move;

// negamax(), where the picker is built
const Move priority_move = ply == 0 ? context.previous_best_move : Move::null();
```

Two changes in the worker go with this:

- **Fixed-depth searches don't iterate.** `go depth 8` and `bench depth 8` call `negamax(8)` once, so they get no
  previous best move and start with empty tables. Iterating from 1 to N, as most engines do, is usually cheaper with
  good ordering: the shallow iterations cost little and make the deep one faster. `bench depth N` then measures the
  whole run, so take new reference numbers.
- **Interrupted iterations become usable.** Once the previous best move is searched first, any root move that replaces
  it in a cut-short iteration has beaten it at the new depth. `negamax()` already ignores a root move whose subtree was
  interrupted, so the worker can keep the partial result instead of discarding it.

### Steps 3 and 4: killers and history at beta cutoffs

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

- **Only real cutoffs count:** the early returns on `stop_requested()` are not cutoffs, and they return before this
  code.
- **`score_move()`:** complete it with the killer and history tiers (section 4).

## 8. Measuring as you go

- **Node counts after each step:** unlike times, node counts are deterministic. Run `bench depth N` on the positions
  of section 1 after each step. Type the commands into the running engine: if its input closes, it stops before
  searching.
- **First-move cutoff rate:** this is optional, but it's the most direct measure of ordering quality. Add
  `beta_cutoffs` and `first_move_cutoffs` to `SearchStats` and print them in the bench line. Well-ordered engines
  typically get over 90% of their cutoffs on the first move tried.
- **Unit tests** in `tests/bitbishop/engine/search/`, which run in the quick tier by default:
  - the picker returns every move exactly once (`std::ranges::is_permutation` against the generated list);
  - `PxQ` comes before `QxP`, and en passant counts as a pawn capture;
  - the priority move comes first;
  - a stored killer comes before the other quiet moves, slot 0 before slot 1;
  - `store_killer()` with the move already in slot 0 keeps slot 1;
  - `update_history()` halves the table once an entry reaches `HISTORY_MAX`, keeping every entry below it.

## 9. After this

1. **Transposition table:** its move goes into the priority slot at every node, not just the root. That is usually
   the next biggest ordering gain, and the reason the slot is a parameter rather than a root-only rule.
2. **SEE (static exchange evaluation):** splits captures into winning and losing ones. Losing captures can then go
   after the killers, and quiescence can skip them entirely.
3. **PVS and late move reductions:** both only pay off once ordering is good.
