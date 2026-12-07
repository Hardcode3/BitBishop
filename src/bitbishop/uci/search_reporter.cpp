#include <bitbishop/engine/search.hpp>
#include <bitbishop/uci/search_reporter.hpp>
#include <chrono>
#include <cstdint>
#include <functional>
#include <ostream>
#include <utility>

namespace bitbishop::uci {

UciReporter::UciReporter(std::ostream& out) : out_stream(out) {}

void UciReporter::on_finish(const engine::BestMove& best, const engine::SearchStats& /*stats*/) {
  // Move::null(), when there is no legal move, is written "0000" as UCI expects
  out_stream << "bestmove " << best.move.to_uci() << "\n";
  out_stream << std::flush;
}

BenchReporter::BenchReporter(std::ostream& out) : BenchReporter(out, Clock::now) {}

BenchReporter::BenchReporter(std::ostream& out, std::function<Clock::time_point()> now_fn)
    : now(std::move(now_fn)), out_stream(out), start(now()) {}

void BenchReporter::on_finish(const engine::BestMove& /*best*/, const engine::SearchStats& stats) {
  using Duration = std::chrono::duration<double>;

  const auto end = now();
  const double seconds = Duration(end - start).count();

  const uint64_t total = stats.negamax_nodes + stats.quiescence_nodes;
  const uint64_t nps = (seconds > 0.0) ? static_cast<uint64_t>(static_cast<double>(total) / seconds) : 0;

  out_stream << "bench nodes " << total << " negamax_nodes " << stats.negamax_nodes << " quiescence_nodes "
             << stats.quiescence_nodes << " time(s) " << seconds << "s" << " nps " << nps << "\n"
             << std::flush;
}

}  // namespace bitbishop::uci