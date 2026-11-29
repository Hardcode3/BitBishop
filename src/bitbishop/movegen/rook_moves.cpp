#include <bitbishop/attacks/rook_attacks.hpp>
#include <bitbishop/movegen/rook_moves.hpp>

namespace bitbishop::movegen {

void generate_rook_legal_moves(std::vector<Move>& moves, const Board& board, Color us, const Bitboard& check_mask,
                               const PinResult& pins, const Bitboard& allowed_targets) {
  const Bitboard own = board.friendly(us);
  const Bitboard enemy = board.enemy(us);
  const Bitboard occupied = board.occupied();

  for (Square from : board.rooks(us)) {
    Bitboard candidates = attacks::rook_attacks(from, occupied);
    candidates &= ~own;
    candidates &= check_mask;
    candidates &= allowed_targets;
    if (pins.pinned.test(from)) {
      candidates &= pins.pin_ray[from.value()];
    }

    for (Square to : candidates) {
      const bool is_capture = enemy.test(to);
      moves.emplace_back(Move::make(from, to, is_capture));
    }
  }
}

}  // namespace bitbishop::movegen
