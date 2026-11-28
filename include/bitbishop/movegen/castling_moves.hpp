#pragma once

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <vector>

namespace bitbishop::movegen {

/**
 * @brief Generates all legal castling moves for the given side.
 *
 * Adds king-side and queen-side castling moves if and only if:
 * - The side is not currently in check
 * - The corresponding castling right is available
 * - The king and rook are on their initial squares
 * - All squares between the king and rook are empty
 * - The squares the king passes through and lands on are not attacked
 *
 * This function does not move any pieces. Castling is emitted as a king move
 * with the castling flag set; rook movement is handled during move execution.
 *
 * @param moves Vector to append generated castling moves to
 * @param board Current board position
 * @param us Color of the side to generate castling moves for
 * @param checkers Bitboard of pieces currently checking the king
 * @param enemy_attacks Bitboard of squares attacked by the opponent
 */
void generate_castling_moves(std::vector<Move>& moves, const Board& board, Color us, const Bitboard& checkers,
                             const Bitboard& enemy_attacks);

}  // namespace bitbishop::movegen