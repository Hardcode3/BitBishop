#include <bitbishop/attacks/bishop_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/bishop_moves.hpp>
#include <bitbishop/movegen/pins.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::movegen {

void generate_bishop_legal_moves(MoveList& moves, const Board& board, Color us, const Bitboard& check_mask,
                                 const PinResult& pins, const Bitboard& allowed_targets) {
  const Bitboard own = board.friendly(us);
  const Bitboard enemy = board.enemy(us);
  const Bitboard occupied = board.occupied();

  for (const Square from : board.bishops(us)) {
    Bitboard candidates = attacks::bishop_attacks(from, occupied);
    candidates &= ~own;
    candidates &= check_mask;
    candidates &= allowed_targets;
    if (pins.pinned.test(from)) {
      candidates &= pins.pin_ray[from.value()];
    }

    for (const Square to : (candidates & enemy)) {
      moves.push_back(Move::make_capture(from, to));
    }
    for (const Square to : (candidates & ~enemy)) {
      moves.push_back(Move::make_quiet(from, to));
    }
  }
}

}  // namespace bitbishop::movegen
