#pragma once

#include <bitbishop/square.hpp>
#include <optional>

namespace bitbishop {

/**
 * @brief Game state that is not encoded by piece placement (FEN fields 2 to 6).
 *
 * Every field has a default value so that a state is always fully initialized, even when it is built from
 * a partial FEN (e.g. an EPD-like FEN without the two clocks).
 *
 * Kept in its own header, separate from Board, so that bitbishop/zobrist.hpp can define the state toggles of
 * zobrist::Hash inline without including bitbishop/board.hpp (which itself includes bitbishop/zobrist.hpp).
 */
struct BoardState {
  bool m_is_white_turn = true;                           ///< True if it is White's turn
  std::optional<Square> m_en_passant_sq = std::nullopt;  ///< En passant target square, or nullopt if none

  // Castling abilities
  // TODO: Use a 4-bits mask instead: same meaning but there is no conversion from booleans
  // to int to compute Zobrist hash.
  bool m_white_castle_kingside = false;   ///< White may castle kingside
  bool m_white_castle_queenside = false;  ///< White may castle queenside
  bool m_black_castle_kingside = false;   ///< Black may castle kingside
  bool m_black_castle_queenside = false;  ///< Black may castle queenside

  // 50-move rule state
  int m_halfmove_clock = 0;   ///< Counts halfmoves since last pawn move or capture
  int m_fullmove_number = 1;  ///< Move number (starts at 1, incremented after Black’s move)

  /// Two states are equal when all their fields are equal (operator!= is generated from it).
  [[nodiscard]] bool operator==(const BoardState& other) const noexcept = default;
};

}  // namespace bitbishop
