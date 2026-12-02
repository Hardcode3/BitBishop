#include <bitbishop/board.hpp>
#include <bitbishop/zobrist.hpp>
#include <ostream>

namespace bitbishop::zobrist {

// Defined here rather than inline in bitbishop/zobrist.hpp: it needs the full Board definition, and
// bitbishop/board.hpp includes bitbishop/zobrist.hpp.
Key Key::compute(const Board& board) noexcept {
  Key key;

  for (int sq = 0; sq < BOARD_SIZE; ++sq) {
    const Square square(sq, std::in_place);
    if (const std::optional<Piece> piece = board.get_piece(square)) {
      key.toggle_piece(square, *piece);
    }
  }

  if (board.get_side_to_move() == Color::BLACK) {
    key.toggle_side_to_move();
  }

  key.toggle_castling_rights(board.get_state());

  if (const std::optional<Square> epsq = board.en_passant_square()) {
    key.toggle_en_passant_square(*epsq);
  }

  return key;
}

std::ostream& operator<<(std::ostream& out, Key key) { return out << key.value(); }

}  // namespace bitbishop::zobrist
