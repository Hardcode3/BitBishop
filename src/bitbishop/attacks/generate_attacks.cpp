#include <bitbishop/attacks/bishop_attacks.hpp>
#include <bitbishop/attacks/generate_attacks.hpp>
#include <bitbishop/attacks/queen_attacks.hpp>
#include <bitbishop/attacks/rook_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/lookups/king_attacks.hpp>
#include <bitbishop/lookups/knight_attacks.hpp>
#include <bitbishop/lookups/pawn_attacks.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::attacks {

Bitboard generate_attacks(const Board& board, Color enemy) {
  Bitboard attacks = Bitboard::Zeros();

  const Bitboard occupied_no_king = board.occupied() ^ board.king(opposite(enemy));

  Bitboard king = board.king(enemy);
  if (king.any()) {
    const Square sq = king.pop_lsb();
    attacks |= lookups::KING_ATTACKS[sq.value()];
  }

  Bitboard knights = board.knights(enemy);
  while (knights) {
    const Square sq = knights.pop_lsb();
    attacks |= lookups::KNIGHT_ATTACKS[sq.value()];
  }

  Bitboard pawns = board.pawns(enemy);
  if (enemy == Color::WHITE) {
    while (pawns) {
      const Square sq = pawns.pop_lsb();
      attacks |= lookups::WHITE_PAWN_ATTACKS[sq.value()];
    }
  } else {
    while (pawns) {
      const Square sq = pawns.pop_lsb();
      attacks |= lookups::BLACK_PAWN_ATTACKS[sq.value()];
    }
  }

  Bitboard rooks = board.rooks(enemy);
  while (rooks) {
    const Square sq = rooks.pop_lsb();
    attacks |= rook_attacks(sq, occupied_no_king);
  }

  Bitboard bishops = board.bishops(enemy);
  while (bishops) {
    const Square sq = bishops.pop_lsb();
    attacks |= bishop_attacks(sq, occupied_no_king);
  }

  Bitboard queens = board.queens(enemy);
  while (queens) {
    const Square sq = queens.pop_lsb();
    attacks |= queen_attacks(sq, occupied_no_king);
  }

  return attacks;
}

}  // namespace bitbishop::attacks
