#include <algorithm>
#include <atomic>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/engine/search.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/uci/search_limits.hpp>
#include <bitbishop/uci/search_worker.hpp>
#include <bitbishop/uci/time_guard.hpp>
#include <chrono>
#include <cstddef>
#include <mutex>
#include <optional>
#include <vector>

#include "bitbishop/engine/ordering.hpp"

namespace bitbishop::uci {

namespace {

constexpr int MAX_DEPTH = 50;  ///< Deepest iteration of an iterative deepening search
static_assert(static_cast<std::size_t>(MAX_DEPTH) < engine::MAX_PLY, "Killer moves are stored for every ply searched");

}  // namespace

SearchWorker::SearchWorker(Board board, SearchLimits limits) : board(board), position(this->board), limits(limits) {}

SearchWorker::~SearchWorker() { stop(); }

void SearchWorker::push_report(SearchReport report) {
  const std::scoped_lock lock(reports_mutex);
  reports.push_back(report);
}

void SearchWorker::run() {
  // scope_exit function  is not yet shipped in all stdlibs (linux is fine, not windows nor macos - 2026-04-29)
  // const auto guard = std::experimental::scope_exit([this] { finished.store(true); });
  // Replacing it by a struct with custom destructor.
  struct FinishGuard {
    std::atomic<bool>& finished_ref;
    explicit FinishGuard(std::atomic<bool>& finished_flag) : finished_ref(finished_flag) {}
    ~FinishGuard() { finished_ref.store(true); }
    FinishGuard(const FinishGuard&) = delete;
    FinishGuard& operator=(const FinishGuard&) = delete;
    FinishGuard(FinishGuard&&) = delete;
    FinishGuard& operator=(FinishGuard&&) = delete;
  };
  const FinishGuard guard{finished};
  const auto search_start = std::chrono::steady_clock::now();

  // Move generation needs the king of the side to move, and the draw rules (Board::has_insufficient_material()) need
  // the king of each side: a position without exactly one king per side is not searched, and gets "bestmove 0000".
  if (board.king(Color::WHITE).count() != 1 || board.king(Color::BLACK).count() != 1) {
    push_report(SearchReport{.kind = SearchReportKind::Finish});
    return;
  }

  engine::SearchContext context{.stop_flag = &stop_flag};
  SearchReport current_best_report{.kind = SearchReportKind::Iteration};

  const auto side = board.get_side_to_move();
  const bool infinite = limits.is_infinite(side);
  const auto think_time = infinite ? std::nullopt : limits.think_time_ms(side);
  std::optional<TimeGuard> timeguard;
  if (think_time) {
    timeguard.emplace(stop_flag, std::chrono::milliseconds(*think_time));
  }

  const auto perform_search_at_depth = [&](int depth) {
    context.previous_best_move = current_best_report.best.move;
    const engine::BestMove result =
        engine::negamax(position, static_cast<std::size_t>(depth), engine::ALPHA_INIT, engine::BETA_INIT, 0, context);

    if (!stop_flag.load()) {
      current_best_report.best = result;
      current_best_report.depth = depth;
      current_best_report.stats = context.stats;
      current_best_report.elapsed = std::chrono::steady_clock::now() - search_start;
      push_report(current_best_report);
      return true;
    }

    // Interrupted iteration: the root moves searched before the stop were fully searched, so its best move is
    // still meaningful. Keep it only when no iteration has completed yet (better than having no move at all).
    if (current_best_report.best.move.is_null() && !result.move.is_null()) {
      current_best_report.best = result;
      current_best_report.depth = depth;
    }
    return false;
  };

  // A depth limit is ignored by "go infinite" and kept within [1, MAX_DEPTH] otherwise
  // (depth 0 would only run a quiescence search, which never returns a move).
  const bool has_depth_limit = limits.depth.has_value() && !infinite;
  const int max_depth = has_depth_limit ? std::clamp(*limits.depth, 1, MAX_DEPTH) : MAX_DEPTH;

  if (has_depth_limit && !think_time) {
    // Case: Fixed depth search (e.g., "go depth 10")
    perform_search_at_depth(max_depth);
  } else {
    // Case: Iterative deepening (infinite or time-limited, optionally capped by a depth limit)
    for (int depth = 1; depth <= max_depth && !stop_flag.load(); ++depth) {
      if (!perform_search_at_depth(depth)) {
        break;
      }
    }
  }

  // An infinite search may end on its own: at MAX_DEPTH, or at once in a position without legal moves. UCI only
  // allows "bestmove" after "stop" in that mode, so the worker waits for it. request_stop() wakes this wait.
  if (infinite) {
    constexpr bool not_stopped = false;
    stop_flag.wait(not_stopped);
  }

  // The search may have been stopped before any root move was fully searched (tiny time budget, early "stop"):
  // "bestmove 0000" is only acceptable when there is no legal move, so fall back to the first legal move.
  if (current_best_report.best.move.is_null()) {
    MoveList legal_moves;
    movegen::generate_legal_moves(legal_moves, board);
    if (!legal_moves.empty()) {
      current_best_report.best.move = legal_moves.front();
    }
  }

  current_best_report.kind = SearchReportKind::Finish;
  current_best_report.elapsed = std::chrono::steady_clock::now() - search_start;
  push_report(current_best_report);
}

void SearchWorker::start() {
  stop();
  stop_flag.store(false);
  finished.store(false);
  {
    const std::scoped_lock lock(reports_mutex);
    reports.clear();
  }
  worker = std::thread(&SearchWorker::run, this);
}

void SearchWorker::wait() {
  if (worker.joinable()) {
    worker.join();
  }
}

void SearchWorker::request_stop() {
  stop_flag.store(true);
  stop_flag.notify_all();  // Wakes an infinite search waiting for "stop" (see run())
}

void SearchWorker::stop() {
  request_stop();
  wait();
}

std::vector<SearchReport> SearchWorker::drain_reports() {
  const std::scoped_lock lock(reports_mutex);
  std::vector<SearchReport> drained;
  drained.swap(reports);
  return drained;
}

}  // namespace bitbishop::uci