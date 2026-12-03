#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/castling_moves.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::movegen {

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): masks with distinct roles, a swap fails the perft tests
void generate_castling_moves(MoveList& moves, const Board& board, Color us, const Bitboard& checkers,
                             const Bitboard& enemy_attacks) {
  using squares::C1, squares::C8, squares::D1, squares::D8, squares::E1, squares::E8, squares::F1, squares::F8,
      squares::G1, squares::G8;

  if (checkers.any()) {
    return;
  }

  const Square king_from = (us == Color::WHITE) ? E1 : E8;

  if (board.can_castle_kingside(us)) {
    const Square f_square = (us == Color::WHITE) ? F1 : F8;
    const Square g_square = (us == Color::WHITE) ? G1 : G8;

    if (!enemy_attacks.test(f_square) && !enemy_attacks.test(g_square)) {
      moves.emplace_back(Move::make_castling(king_from, g_square));
    }
  }

  if (board.can_castle_queenside(us)) {
    const Square d_square = (us == Color::WHITE) ? D1 : D8;
    const Square c_square = (us == Color::WHITE) ? C1 : C8;

    if (!enemy_attacks.test(d_square) && !enemy_attacks.test(c_square)) {
      moves.emplace_back(Move::make_castling(king_from, c_square));
    }
  }
}

}  // namespace bitbishop::movegen
