#pragma once

#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::moves {

/**
 * @brief Everything needed to play a move on a board, and to take it back.
 *
 * Every chess move has the same shape: a piece leaves its square, at most one piece is captured, a piece (the moving
 * one, or the promotion piece) lands on the destination square, at most one rook moves (castling), and the game state
 * changes. MoveExecution records these parts, read from the board before the move, so that apply() plays the move and
 * revert() undoes it exactly.
 *
 * It is built from a board it only reads, then applied to that same board:
 * @code
 * const MoveExecution exec(board, move);
 * exec.apply(board);   // plays the move
 * exec.revert(board);  // restores the board as it was before apply()
 * @endcode
 */
class MoveExecution {
 public:
  /**
   * @brief Records the move as it would be played on the board.
   * @param board Board before the move, read only: apply() plays the move
   * @param move Move to record, legal on @p board, with its flag: as the move generator builds it
   * @pre A piece stands on move.from().
   */
  MoveExecution(const Board& board, const Move& move);

  /**
   * @brief Plays the move.
   * @param board Board to modify
   * @pre @p board is the board the execution was built from, still in that position: apply() must not be called
   * twice in a row.
   */
  void apply(Board& board) const noexcept;

  /**
   * @brief Undoes the move.
   * @param board Board to restore
   * @pre The last change made to @p board was apply() of this execution.
   */
  void revert(Board& board) const noexcept;

 private:
  Square from;                            ///< Square the moving piece leaves
  Square to;                              ///< Square the placed piece lands on
  Square captured_sq;                     ///< to, or the square of the pawn taken en passant
  Square rook_from = squares::NO_SQUARE;  ///< Square the rook leaves when castling, NO_SQUARE otherwise
  Square rook_to = squares::NO_SQUARE;    ///< Square the rook lands on when castling, NO_SQUARE otherwise
  Piece moving;                           ///< Piece leaving from
  Piece placed;                           ///< Piece landing on to: moving, or the promotion piece
  Piece captured;                         ///< Piece standing on captured_sq, or NO_PIECE
  BoardState prev_state;                  ///< Game state before the move
  BoardState next_state;                  ///< Game state after the move
};

}  // namespace bitbishop::moves
