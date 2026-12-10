#pragma once

#include <array>
#include <bitbishop/board.hpp>
#include <bitbishop/move.hpp>
#include <cstddef>
#include <iterator>

#include "bitbishop/color.hpp"
#include "bitbishop/config.hpp"
#include "bitbishop/constants.hpp"
#include "bitbishop/piece.hpp"

namespace bitbishop::engine {

/**
 * @brief Move ordering scores: higher tier moves are always searched before lower tier ones.
 */
struct OrderingScores {
  static CX_VALUE int PRIORITY = 1'000'000;        ///< Best move of the previous iteration
  static CX_VALUE int CAPTURE = 100'000;           ///< Base of captures and queen promotions plus mvv-lva
  static CX_VALUE int QUEEN_PROMOTION_BONUS = 50;  // Added to capture for a queen promotion
  static CX_VALUE int KILLER_1 = 90'000;           ///< Most recent killer move of the ply
  static CX_VALUE int KILLER_2 = 80'000;           ///< Older killer move of the ply
  static CX_VALUE int HISTORY_MAX = 50'000;        ///< History scores of quiet moves stay within [QUIET, HISTORY_MAX]
  static CX_VALUE int QUIET = 0;                   ///< Quiet move that never caused a cutoff
  static CX_VALUE int UNDERPROMOTION = -1;         ///< Promotion to a knight, bishop, rook, capture or not
};

// Difference between the scores of two victims; above largest attacker index so that attackers only break tiers
inline CX_VALUE int MVV_LVA_SCORE_STEP = 10;

// Lowest mvv-lva score: king takes pawn
inline CX_VALUE int MVV_LVA_MIN = (MVV_LVA_SCORE_STEP * static_cast<int>(Piece::PAWN)) - static_cast<int>(Piece::KING);

// Hightst mvv-lva score: pawn takes queen
inline CX_VALUE int MVV_LVA_MAX = (MVV_LVA_SCORE_STEP * static_cast<int>(Piece::QUEEN)) - static_cast<int>(Piece::PAWN);

// Deepest ply (half-moves count) the ordering table covers: the depth cap of SearchWorker must stay below it
inline CX_VALUE std::size_t MAX_PLY = 64;

static_assert(MVV_LVA_SCORE_STEP > static_cast<int>(Piece::KING), "Victims never overlap");
static_assert(OrderingScores::PRIORITY > OrderingScores::CAPTURE + MVV_LVA_MAX + OrderingScores::QUEEN_PROMOTION_BONUS);
static_assert(OrderingScores::QUEEN_PROMOTION_BONUS > MVV_LVA_MAX, "Queen promotion before any capture");
static_assert(OrderingScores::CAPTURE + MVV_LVA_MIN > OrderingScores::KILLER_1,
              "Every captures before the killer moves");
static_assert(OrderingScores::KILLER_1 > OrderingScores::KILLER_2);
static_assert(OrderingScores::KILLER_2 > OrderingScores::HISTORY_MAX + static_cast<int>(MAX_PLY * MAX_PLY));
static_assert(OrderingScores::QUIET > OrderingScores::UNDERPROMOTION);

/**
 * @brief What move ordering learns during a search session: killer moves and history scores of quiet moves.
 *
 * Held by SearchContext, created empty for each "go" and kept across the iterations of iterative deepening, so
 * that depth d starts with what depth d-1 learned.
 */
struct OrderingTables {
  static CX_VALUE std::size_t KILLER_SLOTS = 2;  ///< Killer moves kept per ply

  /// killers[ply][slot]: quiet moves that caused a beta cutoff at this ply, the most recent in slot 0
  std::array<std::array<Move, KILLER_SLOTS>, MAX_PLY> killers{};

  /// history[side][from][to]: sum of depth² over the beta cutoffs this quiet move caused, below HISTORY_MAX
  std::array<std::array<std::array<int, BOARD_SIZE>, BOARD_SIZE>, COLOR_COUNT> history{};

  /**
   * @brief Records @p move, a quiet move that caused a beta cutoff at @p ply, as its first killer.
   */
  void store_killer(int ply, Move move) noexcept;

  /**
   * @brief Rewards @p move, a quiet move of @p side that caused a beta cutoff with @p depth plies left.
   */
  void update_history(Color side, Move move, std::size_t depth) noexcept;

  /**
   * @brief History score of @p move for @p side, in [0, HISTORY_MAX).
   */
  [[nodiscard]] int get_history_score(Color side, Move move) const noexcept;
};

inline int mvv_lva(const Board& board, const Move& move) noexcept {
  const Piece victim = board.get_piece(move.to());
  const Piece::Type victim_type = victim ? victim.type() : Piece::PAWN;  // En passant lands on an empty square
  const Piece::Type attacker_type = board.get_piece(move.from()).type();
  return (MVV_LVA_SCORE_STEP * static_cast<int>(to_index(victim_type))) - static_cast<int>(to_index(attacker_type));
}

inline int score_move(const Move& move, const Board& board, const OrderingTables& tables, int ply,
                      Move priority_move) noexcept {
  if (move == priority_move) {
    return OrderingScores::PRIORITY;
  }
  if (move.is_promotion() && move.promotion_type() != Piece::QUEEN) {
    return OrderingScores::UNDERPROMOTION;
  }
  if (move.is_capture() || move.is_promotion()) {
    return OrderingScores::CAPTURE + (move.is_capture() ? mvv_lva(board, move) : 0) +
           (move.is_promotion() ? OrderingScores::QUEEN_PROMOTION_BONUS : 0);
  }
  const auto& killers = tables.killers[static_cast<std::size_t>(ply)];
  if (move == killers[0]) {
    return OrderingScores::KILLER_1;
  }
  if (move == killers[1]) {
    return OrderingScores::KILLER_2;
  }
  return OrderingScores::QUIET + tables.get_history_score(board.get_side_to_move(), move);
}

/**
 * @brief The moves of a MoveList, iterated best score first: 'for (const Move& move: OrderedMoves(...))'.
 *
 * The constructor scores every move once. Iterating then swaps the best remaining move into place (lazy selection
 * sort): a move that cuts off after one or two moves never pays for ordering the others. The MoveList is reordered in
 * place and must outlive OrderedMoves.
 */
class OrderedMoves {
 private:
  MoveList& m_moves;
  std::array<int, MoveList::MAX_MOVE_COUNT> m_scores;

  /**
   * @brief Swaps the best-scored move of [index, size) into index. Does nothing past the end of the list.
   */
  void bring_best_to(std::size_t index) noexcept;

 public:
  /**
   * @brief Orders captures by MVV-LVA for the quiescence search.
   * @pre Every move of @p moves is a capture.
   */
  OrderedMoves(MoveList& moves, const Board& board) noexcept;

  /**
   * @brief Orders every legal move (via score_move) for the main search.
   */
  OrderedMoves(MoveList& moves, const Board& board, const OrderingTables& tables, int ply, Move priority_move) noexcept;

  ~OrderedMoves() = default;

  // Iterators point to the range: it must stay where it was built
  OrderedMoves& operator=(const OrderedMoves&) = delete;
  OrderedMoves(const OrderedMoves&) = delete;
  OrderedMoves& operator=(OrderedMoves&&) = delete;
  OrderedMoves(OrderedMoves&&) = delete;

  /**
   * @brief Input (forward) iterator over the moves, best first.
   * Incrementing selects the next best move.
   */
  class iterator {
   public:
    using value_type = Move;
    using difference_type = std::ptrdiff_t;

    iterator() = default;
    iterator(OrderedMoves* owner, std::size_t index) noexcept : m_owner(owner), m_index(index) {
      m_owner->bring_best_to(index);
    }
    [[nodiscard]] Move operator*() const noexcept { return m_owner->m_moves[m_index]; }
    iterator& operator++() noexcept {
      m_owner->bring_best_to(++m_index);
      return *this;
    }
    void operator++(int /*unused*/) noexcept { ++*this; }
    [[nodiscard]] bool operator==(std::default_sentinel_t /*end*/) const noexcept {
      return m_index == m_owner->m_moves.size();
    }

   private:
    OrderedMoves* m_owner = nullptr;  ///< Range iterated; it holds the moves and their scores
    std::size_t m_index = 0;          ///< Position of the current move in the list
  };

  [[nodiscard]] iterator begin() noexcept { return {this, 0}; }
  [[nodiscard]] static std::default_sentinel_t end() noexcept { return {}; }
};

}  // namespace bitbishop::engine