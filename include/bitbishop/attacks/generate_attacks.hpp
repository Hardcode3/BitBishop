#pragma once

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>

namespace bitbishop::attacks {

/**
 * @brief Computes the set of squares attacked by all pieces of a given side,
 *        assuming the opposing king is not present on the board.
 *
 * This attack map is suitable for validating king moves and castling legality.
 * Sliding attacks (rook, bishop, queen) are generated with the opposing king
 * removed from occupancy to correctly model x-ray attacks.
 *
 * The result represents geometric attacks only and does not account for
 * move legality, pins, or whether attacking pieces are defended.
 *
 * @param board The current board position.
 * @param enemy The side whose attacks are to be generated.
 * @return A bitboard of all squares attacked by the given side.
 */
Bitboard generate_attacks(const Board& board, Color enemy);

}  // namespace bitbishop::attacks