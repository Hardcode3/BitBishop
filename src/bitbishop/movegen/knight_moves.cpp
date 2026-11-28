#include <bitbishop/lookups/knight_attacks.hpp>
#include <bitbishop/movegen/knight_moves.hpp>

namespace bitbishop::movegen {

void generate_knight_legal_moves(std::vector<Move>& moves, const Board& board, Color us, const Bitboard& check_mask,
                                 const PinResult& pins, const Bitboard& allowed_targets) {
  const Bitboard own = board.friendly(us);
  const Bitboard enemy = board.enemy(us);
  const Bitboard knights = board.knights(us) & ~pins.pinned;

  for (Square from : knights) {
    Bitboard candidates = lookups::KNIGHT_ATTACKS[from.value()];
    candidates &= ~own;
    candidates &= check_mask;
    candidates &= allowed_targets;

    for (Square to : candidates) {
      const bool is_capture = enemy.test(to);
      moves.emplace_back(Move::make(from, to, is_capture));
    }
  }
}

}  // namespace bitbishop::movegen
