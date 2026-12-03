#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/zobrist.hpp>
#include <ostream>
#include <utility>

namespace bitbishop::zobrist {

// Not inline, unlike the other Hash methods: it needs the full Board definition (see bitbishop/zobrist.hpp).
Hash Hash::compute(const Board& board) noexcept {
  Hash hash;

  for (int sq = 0; sq < BOARD_SIZE; ++sq) {
    const Square square(sq, std::in_place);
    if (const Piece piece = board.get_piece(square)) {
      hash.toggle_piece(square, piece);
    }
  }

  if (board.get_side_to_move() == Color::BLACK) {
    hash.toggle_side_to_move();
  }

  hash.toggle_castling_rights(board.get_state());

  if (const Square epsq = board.en_passant_square()) {
    hash.toggle_en_passant_square(epsq);
  }

  return hash;
}

std::ostream& operator<<(std::ostream& out, Hash hash) { return out << hash.value(); }

}  // namespace bitbishop::zobrist
