#pragma once

#include <bitbishop/engine/search.hpp>
#include <chrono>
#include <functional>
#include <ostream>

namespace bitbishop::uci {

/**
 * @brief Interface for reporting progress and results of a search.
 *
 * SearchReporter provides a callback-based mechanism for observing the
 * progress of a search as well as its final result. Implementations can
 * forward this information to different outputs (e.g., UCI protocol,
 * benchmarking logs, GUI, etc.).
 */
struct SearchReporter {
  SearchReporter() = default;
  virtual ~SearchReporter() = default;

  /**
   * @brief Called after each completed search iteration.
   *
   * @param best  Current best move found so far.
   * @param depth Depth reached in the current iteration.
   * @param stats Accumulated search statistics.
   */
  virtual void on_iteration(const engine::BestMove& /*best*/, int /*depth*/, const engine::SearchStats& /*stats*/) {}

  /**
   * @brief Called once when the search finishes.
   *
   * Must be implemented by derived classes to handle final reporting.
   *
   * @param best  Final best move found by the search.
   * @param stats Final search statistics.
   */
  virtual void on_finish(const engine::BestMove& best, const engine::SearchStats& stats) = 0;

 protected:
  // Copying or moving through a SearchReporter would slice the reporter: only the derived classes can
  SearchReporter(const SearchReporter&) = default;
  SearchReporter& operator=(const SearchReporter&) = default;
  SearchReporter(SearchReporter&&) = default;
  SearchReporter& operator=(SearchReporter&&) = default;
};

/**
 * @brief Reporter that outputs results in UCI (Universal Chess Interface) format.
 *
 * UciReporter writes the final best move to the provided output stream
 * following the UCI protocol specification. Intended for communication
 * with chess GUIs or other UCI-compatible tools.
 */
struct UciReporter : SearchReporter {
 private:
  /** Output stream used for writing UCI messages. */
  std::ostream& out_stream;

 public:
  /**
   * @brief Constructs a UciReporter.
   *
   * @param out Output stream where UCI messages will be written.
   */
  explicit UciReporter(std::ostream& out);
  ~UciReporter() override = default;

  // Refers to a stream it does not own
  UciReporter(const UciReporter&) = delete;
  UciReporter& operator=(const UciReporter&) = delete;
  UciReporter(UciReporter&&) = delete;
  UciReporter& operator=(UciReporter&&) = delete;

  /**
   * @brief Outputs the final best move in UCI format.
   *
   * Prints a line of the form:
   *   "bestmove <move>"
   * If no move is available, "0000" is used.
   *
   * @param best  Final best move found by the search.
   * @param stats Final search statistics (unused).
   */
  void on_finish(const engine::BestMove& best, const engine::SearchStats& stats) override;
};

/**
 * @brief Reporter that outputs benchmarking information.
 *
 * BenchReporter measures elapsed time from construction to completion
 * and reports total nodes searched along with nodes-per-second (NPS).
 */
struct BenchReporter : SearchReporter {
  using Clock = std::chrono::steady_clock;

 public:
  /** Injectable time source. Mainly for testing.
   * Must be declared *before* start.
   */
  std::function<Clock::time_point()> now;

 private:
  /** Output stream used for writing benchmark results. */
  std::ostream& out_stream;

  /** Start time of the benchmark measurement. */
  Clock::time_point start;

 public:
  /**
   * @brief Constructs a BenchReporter and records the start time.
   *
   * @param out Output stream where benchmark results will be written.
   */
  explicit BenchReporter(std::ostream& out);
  BenchReporter(std::ostream& out, std::function<Clock::time_point()> now_fn);
  ~BenchReporter() override = default;

  // Refers to a stream it does not own
  BenchReporter(const BenchReporter&) = delete;
  BenchReporter& operator=(const BenchReporter&) = delete;
  BenchReporter(BenchReporter&&) = delete;
  BenchReporter& operator=(BenchReporter&&) = delete;

  /**
   * @brief Outputs benchmark statistics upon search completion.
   *
   * Computes total nodes searched (negamax + quiescence), elapsed time,
   * and nodes per second (NPS), then prints a summary line (see implementation for details).
   *
   * @param best  Final best move found by the search (unused).
   * @param stats Final search statistics.
   */
  void on_finish(const engine::BestMove& best, const engine::SearchStats& stats) override;
};

}  // namespace bitbishop::uci