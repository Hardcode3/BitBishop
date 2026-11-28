#pragma once

#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/lookups/king_attacks.hpp>
#include <bitbishop/move.hpp>
#include <utility>
#include <vector>

namespace bitbishop::movegen {

inline void generate_king_legal_moves(std::vector<Move>& moves, const Board& board, Color us, Square king_sq,
                                      const Bitboard& enemy_attacks,
                                      const Bitboard& allowed_targets = Bitboard::Ones()) {
  const Bitboard own = board.friendly(us);
  const Bitboard enemy = board.enemy(us);

  Bitboard candidates = lookups::KING_ATTACKS[king_sq.value()];

  candidates &= ~own;
  candidates &= ~enemy_attacks;
  candidates &= allowed_targets;

  for (Square to : candidates) {
    const bool is_capture = enemy.test(to);
    moves.emplace_back(Move::make(king_sq, to, is_capture));
  }
}

}  // namespace bitbishop::movegen