#include <bitbishop/attacks/bishop_attacks.hpp>
#include <bitbishop/attacks/checkers.hpp>
#include <bitbishop/attacks/rook_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/lookups/bishop_rays.hpp>
#include <bitbishop/lookups/king_attacks.hpp>
#include <bitbishop/lookups/knight_attacks.hpp>
#include <bitbishop/lookups/pawn_attacks.hpp>
#include <bitbishop/lookups/rook_rays.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::attacks {

Bitboard compute_checkers(const Board& board, Square king_sq, Color attacker) {
  using lookups::BISHOP_ATTACKER_RAYS, lookups::BLACK_PAWN_ATTACKERS, lookups::KING_ATTACKERS,
      lookups::KNIGHT_ATTACKERS, lookups::ROOK_ATTACKER_RAYS, lookups::WHITE_PAWN_ATTACKERS;

  Bitboard checkers;
  const Bitboard occupied = board.occupied();

  checkers |= KNIGHT_ATTACKERS[king_sq.value()] & board.knights(attacker);

  if (attacker == Color::WHITE) {
    checkers |= WHITE_PAWN_ATTACKERS[king_sq.value()] & board.pawns(attacker);
  } else {
    checkers |= BLACK_PAWN_ATTACKERS[king_sq.value()] & board.pawns(attacker);
  }

  checkers |= KING_ATTACKERS[king_sq.value()] & board.king(attacker);

  Bitboard diag_sliders = BISHOP_ATTACKER_RAYS[king_sq.value()] & (board.bishops(attacker) | board.queens(attacker));
  while (diag_sliders) {
    const Square sq = diag_sliders.pop_lsb();
    if (bishop_attacks(sq, occupied).test(king_sq)) {
      checkers.set(sq);
    }
  }

  Bitboard ortho_sliders = ROOK_ATTACKER_RAYS[king_sq.value()] & (board.rooks(attacker) | board.queens(attacker));
  while (ortho_sliders) {
    const Square sq = ortho_sliders.pop_lsb();
    if (rook_attacks(sq, occupied).test(king_sq)) {
      checkers.set(sq);
    }
  }

  return checkers;
}

}  // namespace bitbishop::attacks