#include <algorithm>
#include <bitbishop/board.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/engine/evaluation.hpp>
#include <bitbishop/engine/search.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/moves/position.hpp>
#include <cstddef>

#include "bitbishop/engine/ordering.hpp"

namespace bitbishop::engine {

// https://www.chessprogramming.org/Quiescence_Search
// NOLINTNEXTLINE(misc-no-recursion): one call per capture, so the recursion stops when no capture is left
int quiesce(moves::Position& position, int alpha, int beta, SearchContext& context) {
  context.stats.quiescence_nodes++;

  if (context.stop_requested()) {
    return alpha;
  }

  if (position.is_threefold_repetition()) {
    return 0;
  }

  const Board& board = position.get_board();

  if (board.get_state().get_halfmove_clock() >= MAX_HALF_MOVES_BEFORE_DRAW) {
    return 0;
  }

  if (board.has_insufficient_material()) {
    return 0;
  }

  if (!position.is_in_check()) {
    // Negamax scores are relative to the side to move (evaluate() is white-relative).
    const int stand_pat = evaluate_for_side_to_move(board);
    if (stand_pat >= beta) {
      return beta;
    }
    alpha = std::max(alpha, stand_pat);
  }

  MoveList legal_moves;
  movegen::generate_legal_capture_moves(legal_moves, board);

  for (const Move move : OrderedMoves(legal_moves, board)) {
    if (context.stop_requested()) {
      return alpha;
    }
    position.apply_move(move);

    // Quiescence window flip: child is searched with (-beta, -alpha) and the returned score is negated.
    // This relies on `ALPHA_INIT` not being `INT_MIN` (see `include/bitbishop/engine/search.hpp`).
    const int score = -quiesce(position, -beta, -alpha, context);
    position.revert_move();

    if (context.stop_requested()) {
      return alpha;
    }

    if (score >= beta) {
      return beta;
    }

    alpha = std::max(alpha, score);
  }
  return alpha;
}

// NOLINTNEXTLINE(misc-no-recursion): one call per ply, down to the search depth
BestMove negamax(moves::Position& position, std::size_t depth, int alpha, int beta, int ply, SearchContext& context) {
  context.stats.negamax_nodes++;

  const Board& board = position.get_board();

  BestMove best;

  if (context.stop_requested()) {
    best.score = 0;
    return best;
  }

  if (position.is_threefold_repetition()) {
    best.score = 0;
    return best;
  }

  if (depth == 0) {
    best.score = quiesce(position, alpha, beta, context);
    return best;
  }

  // A draw that needs no move: checked before generating them
  if (board.has_insufficient_material()) {
    best.score = 0;
    return best;
  }

  MoveList legal_moves;
  movegen::generate_legal_moves(legal_moves, board);

  if (legal_moves.empty()) {
    if (position.is_in_check()) {
      best.score = -MATE_SCORE + ply;
    } else {  // stalemate
      best.score = 0;
    }
    return best;
  }

  if (board.get_state().get_halfmove_clock() >= MAX_HALF_MOVES_BEFORE_DRAW) {
    best.score = 0;
    return best;
  }

  int bestScore = ALPHA_INIT;
  const Move priority_move = (ply == 0) ? context.previous_best_move : Move::null();
  for (const Move move : OrderedMoves(legal_moves, board, context.ordering_tbl, ply, priority_move)) {
    if (context.stop_requested()) {
      best.score = bestScore;
      return best;
    }
    position.apply_move(move);
    // Negamax window flip: child is searched with (-beta, -alpha) and the returned score is negated.
    // This relies on `ALPHA_INIT` not being `INT_MIN` (see `include/bitbishop/engine/search.hpp`).
    const int score = -negamax(position, depth - 1, -beta, -alpha, ply + 1, context).score;
    position.revert_move();

    if (context.stop_requested()) {
      best.score = bestScore;
      return best;
    }

    if (score > bestScore) {
      bestScore = score;
      best.move = move;
    }

    alpha = std::max(score, alpha);

    if (alpha >= beta) {
      if (!move.is_capture() && !move.is_promotion()) {  // MVV-LVA already orders these moves
        context.ordering_tbl.store_killer(ply, move);
        context.ordering_tbl.update_history(board.get_side_to_move(), move, depth);
      }
      best.score = beta;
      return best;
    }
  }

  best.score = bestScore;
  return best;
}

}  // namespace bitbishop::engine