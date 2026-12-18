#pragma once

#include <atomic>
#include <bitbishop/config.hpp>
#include <bitbishop/engine/ordering.hpp>
#include <bitbishop/move.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace bitbishop::moves {
class Position;
}  // namespace bitbishop::moves

namespace bitbishop::engine {

/**
 * @brief Contains statistics about a best move search.
 */
struct SearchStats {
  uint64_t negamax_nodes = 0;     ///< Number of explored negamax nodes
  uint64_t quiescence_nodes = 0;  ///< Number of explored quiescence nodes
};

/**
 * @brief State shared by all the nodes of a search, passed down the recursion of negamax() and quiesce().
 *
 * One object instead of one parameter per piece of state: what later search features need across nodes (move
 * ordering, killer moves, history tables...) can join it without changing every signature.
 */
struct SearchContext {
  SearchStats stats{};                           ///< Nodes explored so far
  const std::atomic<bool>* stop_flag = nullptr;  ///< Set by another thread to stop the search; nullptr: never stops
  OrderingTables ordering_tbl{};                 ///< Killer moves and history learned across iterations
  Move previous_best_move = Move::null();        ///< Searched first at the root: best move of the previous iteration

  /**
   * @brief Whether the search must stop: read at every node and after every move.
   *
   * Relaxed: the flag carries no data, the search only has to see it eventually. What the search found is handed
   * over once it is done, by the synchronization of whoever waits for it.
   */
  [[nodiscard]] bool stop_requested() const noexcept {
    return stop_flag != nullptr && stop_flag->load(std::memory_order_relaxed);
  }
};

// We implement negamax with alpha-beta by flipping the window at each ply:
//   score = -negamax(child, depth-1, -beta, -alpha, ...)
// That requires negating `alpha`/`beta`. Negating `INT_MIN` is undefined behaviour in C++,
// so we never use it as the initial alpha bound:
// In Two's Complement, the range of signed integers is asymmetric:
// [-2^(n-1), 2^(n-1) - 1].
// Negating the most negative value (e.g., -2147483648) results in a value
// that exceeds INT_MAX (2147483647). In C++, signed integer overflow
// is Undefined Behavior (UB). We use min() + 1 to ensure that -alpha
// is always representable within the bounds of a standard int.
CX_INLINE int ALPHA_INIT = std::numeric_limits<int>::min() + 1;
CX_INLINE int BETA_INIT = std::numeric_limits<int>::max();

struct BestMove {
  /**
   * @brief Best move to play, only meaningful at root: Move::null() when no move was found (no legal move, or a
   * search stopped before any root move was searched)
   */
  Move move = Move::null();

  /**
   * @brief Evaluation for the current side to move
   */
  int score = ALPHA_INIT;
};

/**
 * @brief Searches captures only until the position is quiet, then scores it.
 *
 * @param position Current position (board + history)
 * @param alpha Best score the current side can guarantee
 * @param beta Best score the opponent side can guarantee
 * @param context State of the search: node counts and stop flag
 *
 * @return Score from the perspective of the side to move
 *
 * @note negamax depends on quiescence search
 *
 * What quiescence search is doing:
 * - Used in negamax when recursion depth has been reached
 * - Instead of evaluating directly at this depth, we enter a quiescence search
 * - It searches capture moves only, until the position is quiet
 * - Avoids horizon effect
 *
 * @see https://www.chessprogramming.org/Quiescence_Search:
 *
 * """
 * Consider the situation where the last move you consider is QxP. If you stop there and evaluate, you might think that
 * you have won a pawn. But what if you were to search one move deeper and find that the next move is PxQ? You didn't
 * win a pawn, you actually lost a queen. Hence the need to make sure that you are evaluating only quiescent (quiet)
 * positions.
 * """
 */
[[nodiscard]] int quiesce(moves::Position& position, int alpha, int beta, SearchContext& context);

/**
 * @brief Finds the best achievable move for the side to move assuming an optimal play on both sides.
 *
 * @param position Current position (board + history)
 * @param depth Remaining search depth
 * @param alpha Lower bound, aka. minimum score we already guaranteed to get.
 * @param beta Upper bound, aka. maximum score the opponent is willing to let us have.
 * @param ply Number of half-moves from root, used for mate distance and to select the killer moves of the node
 * @param context State of the search: node counts, stop flag and move ordering tables
 *
 * @pre ply + depth <= MAX_PLY: every node that orders its moves has killer moves (see OrderingTables).
 * @pre Each side has exactly one king (see Board::has_insufficient_material()). The UCI engine refuses to search
 * other positions.
 * @return Move and score in a BestMove object
 *
 * Negamax is essentially a clever mathematical shortcut for the Minimax algorithm. While Minimax alternates between
 * "I want the highest score" and "My opponent wants the lowest score," Negamax uses a single rule: "I want to
 * maximize my score, and my opponent's gain is my loss." Because of the identity max(alpha, beta) = -min(-alpha,
 * -beta), we can simplify the code by negating the scores and swapping the roles of alpha and beta at every level.
 *
 * @see https://www.chessprogramming.org/Alpha-Beta
 * @see https://www.dogeystamp.com/chess2/
 */
[[nodiscard]] BestMove negamax(moves::Position& position, std::size_t depth, int alpha, int beta, int ply,
                               SearchContext& context);

}  // namespace bitbishop::engine
