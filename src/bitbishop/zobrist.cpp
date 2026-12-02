#include <bitbishop/board.hpp>
#include <bitbishop/zobrist.hpp>

namespace bitbishop::zobrist {

// Defined here rather than inline in bitbishop/zobrist.hpp: it needs the full Board definition, and
// bitbishop/board.hpp includes bitbishop/zobrist.hpp.
Key compute_hash(const Board& board) noexcept {
  Key key = NULL_HASH;

  for (int sq = 0; sq < BOARD_SIZE; ++sq) {
    const Square square(sq, std::in_place);
    if (const std::optional<Piece> piece = board.get_piece(square)) {
      mutate_piece(square, *piece, key);
    }
  }

  if (board.get_side_to_move() == Color::BLACK) {
    mutate_side_to_move(key);
  }

  mutate_castling_rights(board.get_state(), key);

  if (const std::optional<Square> epsq = board.en_passant_square()) {
    mutate_en_passant_square(*epsq, key);
  }

  return key;
}

}  // namespace bitbishop::zobrist
