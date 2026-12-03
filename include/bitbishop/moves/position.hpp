#pragma once

#include <bitbishop/board.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/moves/move_execution.hpp>
#include <bitbishop/zobrist.hpp>
#include <vector>

namespace bitbishop::moves {

/**
 * @brief Represents a chess position and move history.
 *
 * Tracks a Board (by reference) and allows applying/reverting moves. The Position
 * itself does not own the Board; it modifies the provided board safely using
 * MoveExecution history.
 */
class Position {
 private:
  /** Reference to the board being managed */
  Board& board;

  /** History of executed moves for rollback */
  std::vector<MoveExecution> move_execution_history;

  /**
   * History of Zobrist hashes for threefold and fivefold repetition rules.
   *
   * Never empty: it holds the hash of the board before each move of move_execution_history, then the hash of the
   * current board, last.
   */
  std::vector<zobrist::Hash> zobrist_hashes_history;

 public:
  Position() = delete;  ///< Default construction not allowed
  explicit Position(Board& board) : board(board) { zobrist_hashes_history.push_back(board.get_zobrist_hash()); }
  ~Position() = default;

  // A copy would apply its moves to the same board, out of sync with the history of the original
  Position(const Position&) = delete;
  Position& operator=(const Position&) = delete;
  Position(Position&&) = delete;
  Position& operator=(Position&&) = delete;

  /**
   * @brief Applies a move to the board and records it for undo.
   * @param move Move to apply
   */
  void apply_move(const Move& move);

  /**
   * @brief Reverts the last applied move.
   * Safe to call only if can_unmake() returns true.
   */
  void revert_move();

  /**
   * @brief Clears move history and re-syncs repetition tracking with the current board.
   *
   * Use this after externally resetting the underlying Board (e.g., new game, FEN load).
   */
  void reset();

  /**
   * @brief Returns the current board (read-only).
   */
  [[nodiscard]] const Board& get_board() const { return board; }

  /**
   * @brief Checks if a move can be reverted.
   * @return true if move history is non-empty
   */
  [[nodiscard]] bool can_unmake() const { return !move_execution_history.empty(); }

  /**
   * @brief Calculates the frequency of the current position in the game history.
   *
   * This function performs an optimized lookback to detect repetitions (3-fold, 5-fold).
   *
   * ### Optimization Logic:
   *
   * - Irreversibility: The search is bounded by the halfmove clock.
   * Since pawn moves and captures are irreversible, a position cannot repeat if it occurred prior to the last reset of
   * the clock.
   *
   * - Side-to-Move: For a position to be identical, the same player must be on move.
   * The function skips every other ply because positions with different players to move are mathematically distinct.
   *
   * - Early Exit: The search terminates early if the count reaches the mandatory fivefold repetition count.
   *
   * * @return The number of occurrences found, including the current one (minimum is 1).
   */
  [[nodiscard]] int repetition_count() const noexcept;

  /**
   * @brief Returns true if the current position occurred 3 or more times.
   */
  [[nodiscard]] bool is_threefold_repetition() const noexcept {
    return repetition_count() >= THREEFOLD_REPETITION_COUNT;
  }

  /**
   * @brief Returns true if the current position occurred 5 or more times.
   */
  [[nodiscard]] bool is_fivefold_repetition() const noexcept { return repetition_count() >= FIVEFOLD_REPETITION_COUNT; }

  /**
   * @brief Tells if a position is in a check situation.
   * @return true if the king is in check, false otherwise
   * @note if there is no king on the board, returns false
   */
  [[nodiscard]] bool is_in_check() const;
};

}  // namespace bitbishop::moves