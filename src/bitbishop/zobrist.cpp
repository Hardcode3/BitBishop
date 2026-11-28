#include <bitbishop/board.hpp>
#include <bitbishop/zobrist.hpp>

namespace bitbishop::zobrist {

namespace {

/**
 * @brief Encodes the castling rights of a state as a 4-bit index into Tables::castling.
 *
 *   [ bq | bk | wq | wk ]
 *      3    2    1    0
 */
[[nodiscard]] std::size_t castling_rights_index(const BoardState& state) noexcept {
  std::size_t index = 0;
  if (state.m_white_castle_kingside) {
    index |= 1U;
  }
  if (state.m_white_castle_queenside) {
    index |= 2U;
  }
  if (state.m_black_castle_kingside) {
    index |= 4U;
  }
  if (state.m_black_castle_queenside) {
    index |= 8U;  // NOLINT(readability-magic-numbers)
  }
  return index;
}

}  // namespace

void mutate_piece(Square square, Piece piece, Key& key) noexcept {
  const int sq_ind = square.flat_index();
  const int p_ind = piece_index(piece);
  key ^= tables.pieces[p_ind][sq_ind];
}

void mutate_side_to_move(Key& key) noexcept { key ^= tables.side; }

void mutate_castling_rights(const BoardState& state, Key& key) noexcept {
  key ^= tables.castling[castling_rights_index(state)];
}

void mutate_board_state_diff(const BoardState& prev, const BoardState& next, Key& key) noexcept {
  if (prev.m_is_white_turn != next.m_is_white_turn) {
    mutate_side_to_move(key);
  }

  if (castling_rights_index(prev) != castling_rights_index(next)) {
    mutate_castling_rights(prev, key);
    mutate_castling_rights(next, key);
  }

  if (prev.m_en_passant_sq != next.m_en_passant_sq) {
    if (prev.m_en_passant_sq) {
      mutate_en_passant_square(*prev.m_en_passant_sq, key);
    }
    if (next.m_en_passant_sq) {
      mutate_en_passant_square(*next.m_en_passant_sq, key);
    }
  }
}

void mutate_en_passant_square(Square epsq, Key& key) noexcept { key ^= tables.en_passant[epsq.file()]; }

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
