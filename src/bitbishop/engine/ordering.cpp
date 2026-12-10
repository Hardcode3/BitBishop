#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/engine/ordering.hpp>
#include <bitbishop/move.hpp>
#include <cassert>
#include <cstddef>
#include <utility>

namespace bitbishop::engine {

void OrderingTables::store_killer(int ply, Move move) noexcept {
  assert(ply >= 0 && static_cast<std::size_t>(ply) < MAX_PLY);
  auto& slots = killers[static_cast<std::size_t>(ply)];
  if (slots[0] == move) {
    return;
  }
  slots[1] = slots[0];
  slots[0] = move;
}

void OrderingTables::update_history(Color side, Move move, std::size_t depth) noexcept {
  auto& table = history[to_index(side)];
  int& entry = table[move.from().flat_index()][move.to().flat_index()];

  // A cutoff with many plies left prunes a much larger subtree than one near the leaves, so it is worth more.
  // Rewarding with depth squared is a 'classic' weight: it rewards deep cutoffs strongly without letting a
  // single one dominate.
  entry += static_cast<int>(depth * depth);

  // Capping each entry at HISTORY_MAX would make all strong moves tie at the cap.
  // Halving the side's whole table keeps every relative order and slowly forgets old cutoffs which may come
  // from parts of the tree that no longer matters
  const auto halve_scores = [&table] {
    for (auto& row : table) {
      for (int& value : row) {
        value /= 2;
      }
    }
  };

  if (entry >= OrderingScores::HISTORY_MAX) {
    halve_scores();
  }
}

int OrderingTables::get_history_score(Color side, Move move) const noexcept {
  return history[to_index(side)][move.from().flat_index()][move.to().flat_index()];
}

// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init): only the scores of the moves are written, like MoveList
OrderedMoves::OrderedMoves(MoveList& moves, const Board& board) noexcept : m_moves(moves) {
  for (std::size_t i = 0; i < moves.size(); ++i) {
    assert(moves[i].is_capture());
    m_scores[i] = mvv_lva(board, moves[i]);
  }
}

// NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init): only the scores of the moves are written, like MoveList
OrderedMoves::OrderedMoves(MoveList& moves, const Board& board, const OrderingTables& tables, int ply,
                           Move priority_move) noexcept
    : m_moves(moves) {
  for (std::size_t i = 0; i < moves.size(); i++) {
    m_scores[i] = score_move(moves[i], board, tables, ply, priority_move);
  }
}

void OrderedMoves::bring_best_to(std::size_t index) noexcept {
  if (index >= m_moves.size()) {
    return;
  }
  std::size_t best = index;
  for (std::size_t i = index + 1; i < m_moves.size(); ++i) {
    if (m_scores[i] > m_scores[best]) {
      best = i;
    }
  }
  std::swap(m_moves[best], m_moves[index]);
  std::swap(m_scores[best], m_scores[index]);
}

}  // namespace bitbishop::engine