#include <bitbishop/board.hpp>
#include <bitbishop/uci/search_limits.hpp>
#include <bitbishop/uci/search_reporter.hpp>
#include <bitbishop/uci/search_session.hpp>
#include <bitbishop/uci/search_worker.hpp>
#include <memory>
#include <ostream>

namespace bitbishop::uci {

namespace {

// Depth of a benchmark run without a depth limit, which would never end otherwise
constexpr int DEFAULT_BENCH_DEPTH = 10;

}  // namespace

SearchSession::SearchSession(std::ostream& out_stream) : out_stream(out_stream), worker(nullptr), reporter(nullptr) {}

SearchSession::~SearchSession() { stop_and_join(); }

void SearchSession::start_go(Board board, SearchLimits limits) {
  stop_and_join();

  reporter = std::make_unique<UciReporter>(out_stream);
  worker = std::make_unique<SearchWorker>(board, limits);
  worker->start();
}

void SearchSession::start_bench(Board board, SearchLimits limits) {
  stop_and_join();

  // A benchmark must end on its own: a search that would run until "stop" gets a fixed depth instead
  if (limits.is_infinite(board.get_side_to_move())) {
    limits.depth = DEFAULT_BENCH_DEPTH;
    limits.infinite = false;
  }

  reporter = std::make_unique<BenchReporter>(out_stream);
  worker = std::make_unique<SearchWorker>(board, limits);
  worker->start();
}

void SearchSession::request_stop() {
  if (worker) {
    worker->request_stop();
  }
}

void SearchSession::emit_reports() {
  // The reporter is created before the worker and destroyed after it: there is a reporter whenever there is a worker
  if (!worker) {
    return;
  }

  const auto reports = worker->drain_reports();
  for (const SearchReport& report : reports) {
    if (report.kind == SearchReportKind::Iteration) {
      reporter->on_iteration(report.best, report.depth, report.stats);
    } else {  // SearchReportKind::Finish
      reporter->on_finish(report.best, report.stats);
    }
  }
}

void SearchSession::finalize_if_done() {
  if (!worker || !worker->is_finished()) {
    return;
  }

  worker->wait();
  emit_reports();
  worker.reset();
  reporter.reset();
}

void SearchSession::poll() {
  emit_reports();
  finalize_if_done();
}

void SearchSession::stop_and_join() {
  if (worker) {
    worker->stop();
    emit_reports();
    worker.reset();
  }
  reporter.reset();
}

}  // namespace bitbishop::uci