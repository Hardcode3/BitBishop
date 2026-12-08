#pragma once

#include <bitbishop/color.hpp>
#include <optional>
#include <string>
#include <vector>

namespace bitbishop::uci {

/**
 * @brief Represents search limits for the UCI interface.
 *
 * This struct holds the parameters of a "go" (or "bench") command that control the search depth and timing.
 */
struct SearchLimits {
  std::optional<int> depth = std::nullopt;     ///< Search depth limit (in ply)
  std::optional<int> movetime = std::nullopt;  ///< Move time limit (in milliseconds)
  std::optional<int> wtime = std::nullopt;     ///< White time limit (in milliseconds)
  std::optional<int> btime = std::nullopt;     ///< Black time limit (in milliseconds)
  std::optional<int> winc = std::nullopt;      ///< White increment (in milliseconds)
  std::optional<int> binc = std::nullopt;      ///< Black increment (in milliseconds)
  bool infinite = false;                       ///< Flag for infinite search mode

  /**
   * @brief Parses arguments from a search uci command into a SearchLimits object.
   *
   * UCI command is like: `go depth 2` or `go movetime 5000`, etc...
   * When no limit is given at all, the search is infinite.
   *
   * @return The built SearchLimits object.
   * @throw std::invalid_argument or std::out_of_range if a limit value is not an integer.
   */
  static SearchLimits from_uci_cmd(const std::vector<std::string>& line);

  /**
   * @brief Returns whether any time-based search limit was provided.
   */
  [[nodiscard]] bool has_time_limit() const;

  /**
   * @brief Estimates how much time the current side should spend on this move.
   *
   * `movetime` takes precedence when present. Otherwise the estimate is derived
   * from the side-to-move remaining clock and increment.
   *
   * @param side_to_move Side that is currently searching.
   * @return Think time budget in milliseconds, or std::nullopt if no clock is available.
   */
  [[nodiscard]] std::optional<int> think_time_ms(Color side_to_move) const;

  /**
   * @brief Returns whether the search runs until "stop", as with "go infinite".
   *
   * It does with "go infinite", and when nothing else would end it: no depth limit, and no time budget for the side
   * to move (see think_time_ms()). A clock given for the other side only, such as "go wtime 1000" with Black to move
   * or "go winc 100", gives no budget: without a depth limit, such a search is infinite too.
   *
   * @param side_to_move Side that is searching.
   */
  [[nodiscard]] bool is_infinite(Color side_to_move) const;
};

}  // namespace bitbishop::uci
