#pragma once

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/square.hpp>
#include <vector>

namespace bitbishop::movegen {

/**
 * @brief Generates the legal king moves of the given side (castling excluded, see generate_castling_moves()).
 *
 * The king may go to any adjacent square that is neither occupied by a friendly piece nor attacked by the
 * opponent. @p enemy_attacks must be computed with the moving king removed from the occupancy (see
 * attacks::generate_attacks()), so that the king cannot step back along the line of a slider checking it.
 *
 * @param[out] moves Vector to which generated king moves are appended.
 * @param[in] board Current board position.
 * @param[in] us Side to generate king moves for.
 * @param[in] king_sq Square of the king of @p us.
 * @param[in] enemy_attacks Squares attacked by the opponent.
 * @param[in] allowed_targets Destination filter (e.g. enemy pieces only for captures-only generation).
 */
void generate_king_legal_moves(std::vector<Move>& moves, const Board& board, Color us, Square king_sq,
                               const Bitboard& enemy_attacks, const Bitboard& allowed_targets = Bitboard::Ones());

}  // namespace bitbishop::movegen
