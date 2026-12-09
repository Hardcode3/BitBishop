#pragma once

#include <array>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/pins.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::movegen {

/**
 * @brief Types a pawn can promote to, strongest first. A move stores the type only: the destination rank gives the
 * color.
 */
CX_INLINE std::array<Piece::Type, 4> PROMOTION_TYPES = {
    Piece::QUEEN,
    Piece::ROOK,
    Piece::BISHOP,
    Piece::KNIGHT,
};

/**
 * @brief Checks if a square is on the pawn's starting rank.
 *
 * Pawns start on rank 2 (index 1) for White and rank 7 (index 6) for Black.
 * This is used to determine if a pawn is eligible to perform a double push.
 *
 * @param square Square to check
 * @param color Color of the pawn
 * @return true if the square is on the starting rank for the given color, false otherwise
 */
CX_FN bool is_pawn_starting_rank(Square square, Color color) {
  return color == Color::WHITE ? (square.rank() == RANK_2_IND) : (square.rank() == RANK_7_IND);
}

/**
 * @brief Checks if a square is on the pawn's promotion rank.
 *
 * Pawns promote when reaching rank 8 (index 7) for White or rank 1 (index 0) for Black.
 *
 * @param square Square to check
 * @param color Color of the pawn
 * @return true if the square is on the promotion rank for the given color, false otherwise
 */
CX_FN bool is_promotion_rank(Square square, Color color) {
  return color == Color::WHITE ? (square.rank() == RANK_8_IND) : (square.rank() == RANK_1_IND);
}

/**
 * @brief Validates if an en passant capture is geometrically legal.
 *
 * En passant geometry is valid when:
 * - The capturing pawn is on rank 5 for White (index 4) or rank 4 for Black (index 3)
 * - The en passant target square is exactly one file adjacent (horizontally)
 * - The en passant target square is on rank 6 for White (index 5) or rank 3 for Black (index 2)
 *
 * Note: This only checks geometric validity. The caller must separately verify that
 * en passant is actually available (i.e., an enemy pawn just performed a double push
 * to the square behind the target square).
 *
 * @param from Square of the capturing pawn
 * @param epsq Available en passant target square
 * @param side Color of the capturing pawn
 * @return true if the capture geometry is valid for en passant, false otherwise
 */
CX_FN bool can_capture_en_passant(Square from, Square epsq, Color side) noexcept {
  // MSVC have not yet made std::abs() constexpr for C++ 23, forcing us to define a generic constexpr one...
  // For this, lets apply the abs() function manually. This is sad, but you know, MSVC...
  // The code should not adapt to the compiler for the same language, the compiler should...
  int dif = from.file() - epsq.file();
  dif = (dif < 0) ? -dif : dif;

  if (dif != 1) {
    return false;
  }
  if (side == Color::WHITE && from.rank() == RANK_5_IND && epsq.rank() == RANK_6_IND) {
    return true;
  }
  if (side == Color::BLACK && from.rank() == RANK_4_IND && epsq.rank() == RANK_3_IND) {
    return true;
  }
  return false;
}

/**
 * @brief Adds the four non-capturing promotion moves (Queen, Rook, Bishop, Knight) of a pawn push to the move list.
 *
 * When a pawn reaches the opposite end of the board (rank 8 for White, rank 1 for Black),
 * it must promote to another piece. This function adds all four possible promotions
 * for a single pawn push.
 *
 * @param moves List to append promotion moves to
 * @param from Source square of the promoting pawn
 * @param to Destination square (must be empty and on the promotion rank)
 * @see add_pawn_promotions_captures for a pawn that captures onto the promotion rank
 */
CX_FN void add_pawn_promotions(MoveList& moves, Square from, Square to) noexcept {
  for (const Piece::Type type : PROMOTION_TYPES) {
    moves.push_back(Move::make_promotion(from, to, type));
  }
}

/**
 * @brief Adds the four capturing promotion moves (Queen, Rook, Bishop, Knight) of a pawn capture to the move list.
 *
 * Same as add_pawn_promotions(), for a pawn that reaches the promotion rank by capturing an enemy piece: the four
 * moves carry the capture flag.
 *
 * @param moves List to append promotion moves to
 * @param from Source square of the promoting pawn
 * @param to Destination square (must hold an enemy piece and be on the promotion rank)
 */
CX_FN void add_pawn_promotions_captures(MoveList& moves, Square from, Square to) noexcept {
  for (const Piece::Type type : PROMOTION_TYPES) {
    moves.push_back(Move::make_promotion_capture(from, to, type));
  }
}

/**
 * @brief Generates all single-square pawn pushes from the given square.
 *
 * Applies occupancy, check mask, and pin mask filters. If the target square
 * is a promotion rank, all promotion moves are added.
 *
 * @param moves List to append generated moves to
 * @param from Source square of the pawn
 * @param us Color of the pawn
 * @param occupied Bitboard of all occupied squares
 * @param check_mask Bitboard mask to restrict moves under check
 * @param pin_mask Bitboard mask to restrict moves due to pins
 */
void generate_pawn_single_push(MoveList& moves, Square from, Color us, const Bitboard& occupied,
                               const Bitboard& check_mask, const Bitboard& pin_mask);

/**
 * @brief Generates all double-square pawn pushes from the given square.
 *
 * Only allowed from the starting rank. Ensures the intermediate square is empty
 * and respects occupancy, check mask, and pin mask constraints.
 *
 * @param moves List to append generated moves to
 * @param from Source square of the pawn
 * @param us Color of the pawn
 * @param occupied Bitboard of all occupied squares
 * @param check_mask Bitboard mask to restrict moves under check
 * @param pin_mask Bitboard mask to restrict moves due to pins
 */
void generate_pawn_double_push(MoveList& moves, Square from, Color us, const Bitboard& occupied,
                               const Bitboard& check_mask, const Bitboard& pin_mask);

/**
 * @brief Generates all pawn capture moves from the given square.
 *
 * Only captures squares occupied by enemy pieces. Applies check mask and pin mask.
 * Automatically adds promotion moves if the destination is on the promotion rank.
 *
 * @param moves List to append generated moves to
 * @param from Source square of the pawn
 * @param us Color of the pawn
 * @param enemy Bitboard of enemy pieces
 * @param check_mask Bitboard mask to restrict moves under check
 * @param pin_mask Bitboard mask to restrict moves due to pins
 */
void generate_pawn_captures(MoveList& moves, Square from, Color us, const Bitboard& enemy, const Bitboard& check_mask,
                            const Bitboard& pin_mask);

/**
 * @brief Generates a pawn en passant move from the given square, if legal.
 *
 * Verifies en passant square exists, the pawn can capture, and that
 * performing the move does not leave the king in check.
 *
 * @note Check and pin masks are deliberately not used here: en passant removes a pawn that is not on the
 * destination square (so a check given by the double-pushed pawn is not resolved through the check mask), and
 * it can expose the king along the rank of both pawns. The move is therefore validated by looking for attacks on
 * the king with the occupancy after the move: sliders from the king square, plus knights and the other pawns.
 *
 * @param moves List to append generated moves to
 * @param from Source square of the pawn
 * @param us Color of the pawn
 * @param board Current board position
 * @param king_sq Square of the king for this side
 */
void generate_pawn_en_passant(MoveList& moves, Square from, Color us, const Board& board, Square king_sq);

/**
 * @brief Generates all legal pawn moves for the given side.
 *
 * Includes single pushes, double pushes, captures, promotions, and en passant,
 * taking into account occupancy, checks, and pins. Iterates over all pawns of
 * the specified color.
 *
 * @param moves List to append generated moves to
 * @param board Current board position
 * @param us Color of the side to generate moves for
 * @param king_sq Square of the king for this side
 * @param check_mask Bitboard mask to restrict moves under check
 * @param pins Pin result structure indicating which pieces are pinned
 */
void generate_pawn_legal_moves(MoveList& moves, const Board& board, Color us, Square king_sq,
                               const Bitboard& check_mask, const PinResult& pins, bool captures_only = false);

}  // namespace bitbishop::movegen