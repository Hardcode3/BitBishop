#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/lookups/king_attacks.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/king_moves.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::movegen {

void generate_king_legal_moves(MoveList& moves, const Board& board, Color us, Square king_sq,
                               // Masks with distinct roles: a swap fails the perft tests
                               // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
                               const Bitboard& enemy_attacks, const Bitboard& allowed_targets) {
  const Bitboard own = board.friendly(us);
  const Bitboard enemy = board.enemy(us);

  Bitboard candidates = lookups::KING_ATTACKS[king_sq.value()];

  candidates &= ~own;
  candidates &= ~enemy_attacks;
  candidates &= allowed_targets;

  for (const Square to : (candidates & enemy)) {
    moves.push_back(Move::make_capture(king_sq, to));
  }
  for (const Square to : (candidates & ~enemy)) {
    moves.push_back(Move::make_quiet(king_sq, to));
  }
}

}  // namespace bitbishop::movegen
