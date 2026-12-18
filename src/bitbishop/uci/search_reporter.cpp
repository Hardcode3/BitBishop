#include <bitbishop/engine/evaluation.hpp>
#include <bitbishop/engine/search.hpp>
#include <bitbishop/uci/search_reporter.hpp>
#include <chrono>
#include <cstdint>
#include <functional>
#include <ostream>
#include <string>
#include <utility>

namespace bitbishop::uci {

std::string uci_score(int score) {
  // A mate found `ply` half-moves from the root scores MATE_SCORE - ply for the mating side (see negamax()). The mated
  // side has no move at an odd ply when the side to move mates, at an even ply when it is mated.
  if (score > engine::MATE_THRESHOLD) {
    const int plies = engine::MATE_SCORE - score;
    return "mate " + std::to_string((plies + 1) / 2);  // Mate at ply 1: mate in 1 move, at ply 3: in 2...
  }
  if (score < -engine::MATE_THRESHOLD) {
    const int plies = engine::MATE_SCORE + score;
    return "mate " + std::to_string(-(plies / 2));  // Mated at ply 2: in 1 move, at ply 0: already checkmated
  }
  return "cp " + std::to_string(score);
}

UciReporter::UciReporter(std::ostream& out) : out_stream(out) {}

void UciReporter::on_iteration(const engine::BestMove& best, int depth, const engine::SearchStats& stats,
                               std::chrono::steady_clock::duration elapsed) {
  const auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
  const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();

  constexpr uint64_t MICROSECONDS_PER_SECOND = 1'000'000;
  const uint64_t nodes = stats.negamax_nodes + stats.quiescence_nodes;
  // Microseconds rather than the milliseconds printed: a fast iteration still gets a speed
  const uint64_t nps = elapsed_us > 0 ? nodes * MICROSECONDS_PER_SECOND / static_cast<uint64_t>(elapsed_us) : 0;

  out_stream << "info depth " << depth << " score " << uci_score(best.score) << " nodes " << nodes << " nps " << nps
             << " time " << elapsed_ms;
  if (!best.move.is_null()) {
    out_stream << " pv " << best.move.to_uci();
  }
  out_stream << "\n" << std::flush;
}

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