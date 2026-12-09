#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/lookups/knight_attacks.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/knight_moves.hpp>
#include <bitbishop/movegen/pins.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::movegen {

void generate_knight_legal_moves(MoveList& moves, const Board& board, Color us, const Bitboard& check_mask,
                                 const PinResult& pins, const Bitboard& allowed_targets) {
  const Bitboard own = board.friendly(us);
  const Bitboard enemy = board.enemy(us);
  const Bitboard knights = board.knights(us) & ~pins.pinned;

  for (const Square from : knights) {
    Bitboard candidates = lookups::KNIGHT_ATTACKS[from.value()];
    candidates &= ~own;
    candidates &= check_mask;
    candidates &= allowed_targets;

    for (const Square to : (candidates & enemy)) {
      moves.push_back(Move::make_capture(from, to));
    }
    for (const Square to : (candidates & ~enemy)) {
      moves.push_back(Move::make_quiet(from, to));
    }
  }
}

}  // namespace bitbishop::movegen
