#pragma once

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/pins.hpp>
#include <vector>

namespace bitbishop::movegen {

/**
 * @brief Generate all legal rook moves for the side to move.
 *
 * This function enumerates every rook belonging to the given side and
 * generates all legal destination squares, taking into account:
 *
 * - Occupied squares on the board
 * - Friendly piece blocking
 * - Enemy captures
 * - Active check constraints via @p check_mask
 * - Absolute pins via @p pins
 *
 * The resulting moves are appended to @p moves. Existing contents are
 * preserved.
 *
 * @param[out] moves
 *   Vector to which generated rook moves will be appended.
 *
 * @param[in] board
 *   Current board position.
 *
 * @param[in] us
 *   Side to generate rook moves for.
 *
 * @param[in] check_mask
 *   Bitboard restricting legal move destinations when the king is in check.
 *   Only moves intersecting this mask are generated.
 *
 * @param[in] pins
 *   Precomputed pin information. If a rook is absolutely pinned, its legal
 *   moves are restricted to the corresponding pin ray.
 *
 * @param[in] allowed_targets
 *   Destination filter (e.g. enemy pieces only for captures-only generation).
 *
 * @note
 * - This function assumes that @p check_mask and @p pins have already been
 *   computed for the current position.
 * - Promotions, en passant, and castling are not applicable to rook moves.
 */
void generate_rook_legal_moves(std::vector<Move>& moves, const Board& board, Color us, const Bitboard& check_mask,
                               const PinResult& pins, const Bitboard& allowed_targets = Bitboard::Ones());

}  // namespace bitbishop::movegen