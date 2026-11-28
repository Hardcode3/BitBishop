#pragma once

#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/lookups/knight_attacks.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/pins.hpp>
#include <utility>
#include <vector>

namespace bitbishop::movegen {

// pinned knights cannot move at all due to knight's l-shaped move geometry
inline void generate_knight_legal_moves(std::vector<Move>& moves, const Board& board, Color us,
                                        const Bitboard& check_mask, const PinResult& pins,
                                        const Bitboard& allowed_targets = Bitboard::Ones()) {
  const Bitboard own = board.friendly(us);
  const Bitboard enemy = board.enemy(us);
  Bitboard knights = board.knights(us);
  knights &= ~pins.pinned;

  // warning: this loop is destructive on Bitboard knights
  while (auto from_opt = knights.pop_lsb()) {
    Square from = from_opt.value();

    Bitboard candidates = lookups::KNIGHT_ATTACKS[from.value()];
    candidates &= ~own;
    candidates &= check_mask;
    candidates &= allowed_targets;

    for (Square to : candidates) {
      const bool is_capture = enemy.test(to);
      moves.emplace_back(Move::make(from, to, is_capture));
    }
  }
}

}  // namespace bitbishop::movegen