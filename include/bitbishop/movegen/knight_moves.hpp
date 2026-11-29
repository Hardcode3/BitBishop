#pragma once

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/pins.hpp>
#include <vector>

namespace bitbishop::movegen {

/**
 * @brief Generates all legal knight moves for the given side.
 *
 * Pinned knights cannot move at all: a knight jump always leaves the line of its pin.
 *
 * @param[out] moves Vector to which generated knight moves are appended.
 * @param[in] board Current board position.
 * @param[in] us Side to generate knight moves for.
 * @param[in] check_mask Bitboard restricting destinations when the king is in check.
 * @param[in] pins Precomputed pin information.
 * @param[in] allowed_targets Destination filter (e.g. enemy pieces only for captures-only generation).
 */
void generate_knight_legal_moves(std::vector<Move>& moves, const Board& board, Color us, const Bitboard& check_mask,
                                 const PinResult& pins, const Bitboard& allowed_targets = Bitboard::Ones());

}  // namespace bitbishop::movegen
