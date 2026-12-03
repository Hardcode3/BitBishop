#pragma once

#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cstdint>

namespace bitbishop::moves {

/**
 * @brief Represents a single low-level board modification.
 *
 * A chess move may consist of multiple effects: placing a piece, removing a
 * piece, or updating board state (e.g., castling rights, en passant). Each
 * MoveEffect describes exactly one such change and can be applied or reverted.
 *
 *  * Responsibilities:
 * - Apply a board mutation (place or remove a piece, update state)
 */
struct MoveEffect {
  /**
   * @brief Type of board modification.
   */
  enum class Type : uint8_t { Place, Remove, BoardState };

  Type type;                           ///< Effect category
  Square square = squares::NO_SQUARE;  ///< Target square (for Place/Remove), NO_SQUARE otherwise
  Piece piece = pieces::NO_PIECE;      ///< Piece involved (for Place/Remove), NO_PIECE otherwise
  BoardState prev_state;               ///< State before change (for BoardState effect)
  BoardState next_state;               ///< State after change (for BoardState effect)

  /**
   * @brief Creates a piece placement effect.
   * @param sq   Destination square
   * @param piece Piece to place
   */
  static MoveEffect place(Square sq, Piece piece);

  /**
   * @brief Creates a piece removal effect.
   * @param sq   Square to clear
   * @param piece Piece being removed
   */
  static MoveEffect remove(Square sq, Piece piece);

  /**
   * @brief Creates a board state update effect.
   * @param prev The previous state
   * @param next The new state
   */
  static MoveEffect state_change(const BoardState& prev, const BoardState& next);

  /**
   * @brief Applies the effect to the board.
   * @param board Board to modify
   */
  void apply(Board& board) const;

  /**
   * @brief Reverts the effect on the board.
   * @param board Board to restore
   */
  void revert(Board& board) const;
};

}  // namespace bitbishop::moves