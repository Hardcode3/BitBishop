#include <algorithm>
#include <bitbishop/color.hpp>
#include <bitbishop/uci/search_limits.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace bitbishop::uci {

namespace {

constexpr int DEFAULT_MOVES_TO_GO = 20;
constexpr int MIN_THINK_TIME_MS = 1;
constexpr int SAFETY_BUFFER_MS = 50;

[[nodiscard]] int estimate_clock_think_time_ms(int remaining_ms, int increment_ms) {
  remaining_ms = std::max(remaining_ms, 0);
  increment_ms = std::max(increment_ms, 0);

  if (remaining_ms <= MIN_THINK_TIME_MS) {
    return MIN_THINK_TIME_MS;
  }

  const int reserve_ms = std::min(remaining_ms - MIN_THINK_TIME_MS, std::max(SAFETY_BUFFER_MS, remaining_ms / 20));
  const int spendable_ms = std::max(MIN_THINK_TIME_MS, remaining_ms - reserve_ms);
  const int base_ms = spendable_ms / DEFAULT_MOVES_TO_GO;
  const int increment_bonus_ms = (increment_ms * 3) / 4;

  return std::clamp(base_ms + increment_bonus_ms, MIN_THINK_TIME_MS, spendable_ms);
}

}  // namespace

SearchLimits SearchLimits::from_uci_cmd(const std::vector<std::string>& line) {
  SearchLimits limits;

  for (std::size_t i = 1; i < line.size(); ++i) {
    const auto& tok = line[i];

    const auto read = [&](std::optional<int>& target) {
      if (i + 1 < line.size()) {
        target = std::stoi(line[++i]);
      }
    };

    if (tok == "depth") {
      read(limits.depth);
    } else if (tok == "movetime") {
      read(limits.movetime);
    } else if (tok == "wtime") {
      read(limits.wtime);
    } else if (tok == "btime") {
      read(limits.btime);
    } else if (tok == "winc") {
      read(limits.winc);
    } else if (tok == "binc") {
      read(limits.binc);
    } else if (tok == "infinite") {
      limits.infinite = true;
    }
  }

  if (!limits.depth && !limits.has_time_limit() && !limits.infinite) {
    limits.infinite = true;
  }

  return limits;
}

bool SearchLimits::has_time_limit() const {
  return movetime.has_value() || wtime.has_value() || btime.has_value() || winc.has_value() || binc.has_value();
}

std::optional<int> SearchLimits::think_time_ms(Color side_to_move) const {
  if (movetime.has_value()) {
    return std::max(*movetime, MIN_THINK_TIME_MS);
  }

  const std::optional<int>& remaining_opt = (side_to_move == Color::WHITE) ? wtime : btime;
  if (!remaining_opt.has_value()) {
    return std::nullopt;
  }

  const std::optional<int>& increment_opt = (side_to_move == Color::WHITE) ? winc : binc;
  return estimate_clock_think_time_ms(*remaining_opt, increment_opt.value_or(0));
}

bool SearchLimits::is_infinite(Color side_to_move) const {
  return infinite || (!depth.has_value() && !think_time_ms(side_to_move).has_value());
}

}  // namespace bitbishop::uci
