/**
 * @file repetition.hpp
 * @brief Utility helpers for constructing repetition scenarios in tests.
 */

#pragma once

#include <bitbishop/move.hpp>
#include <bitbishop/moves/position.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

/**
 * @brief Reaches the same position again after 4 plies from the starting position.
 *
 * Sequence:
 *   1. Ng1-f3  ... Ng8-f6
 *   2. Nf3-g1  ... Nf6-g8
 */
inline void apply_knight_repetition_cycle(moves::Position& pos) {
  pos.apply_move(Move::make_quiet(squares::G1, squares::F3));
  pos.apply_move(Move::make_quiet(squares::G8, squares::F6));
  pos.apply_move(Move::make_quiet(squares::F3, squares::G1));
  pos.apply_move(Move::make_quiet(squares::F6, squares::G8));
}

}  // namespace bitbishop::testing