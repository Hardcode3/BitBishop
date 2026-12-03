#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/lookups/between_squares.hpp>
#include <bitbishop/movegen/check_mask.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::movegen {

Bitboard compute_check_mask(Square king_sq, const Bitboard& checkers, const Board& board) {
  if (!checkers) {
    return Bitboard::Ones();
  }

  if (checkers.count() > 1) {
    return Bitboard::Zeros();
  }

  const Square checker_sq = checkers.lsb();

  const Bitboard knights_and_pawns =
      board.knights(Color::WHITE) | board.knights(Color::BLACK) | board.pawns(Color::WHITE) | board.pawns(Color::BLACK);
  const bool is_knight_or_pawn = knights_and_pawns.test(checker_sq);
  if (is_knight_or_pawn) {
    return checkers;
  }

  return lookups::ray_between(checker_sq, king_sq) | checkers;
}

}  // namespace bitbishop::movegen