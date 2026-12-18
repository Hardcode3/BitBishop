#include <gtest/gtest.h>

#include <bitbishop/engine/evaluation.hpp>
#include <bitbishop/engine/search.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/uci/search_reporter.hpp>
#include <chrono>
#include <cstdint>
#include <sstream>
#include <string>

namespace bitbishop::testing {
namespace {

using namespace engine;
using namespace uci;
using namespace std::chrono;

class SearchReporterTest : public ::testing::Test {
 protected:
  Move fake_move = Move::make_quiet(squares::E2, squares::E4);

  BestMove best_move{.move = fake_move};
  BestMove empty_move{.move = Move::null()};

  SearchStats stats{.negamax_nodes = 120, .quiescence_nodes = 80};
  static constexpr milliseconds iteration_time{10};  ///< 200 nodes in 10 ms: 20000 nps

  std::ostringstream out;
};

TEST_F(SearchReporterTest, UciOutputsBestMoveWhenPresent) {
  UciReporter reporter(out);

  reporter.on_finish(best_move, stats);

  EXPECT_EQ(out.str(), "bestmove " + best_move.move.to_uci() + "\n");
}

TEST_F(SearchReporterTest, UciOutputsNullMoveWhenMissing) {
  UciReporter reporter(out);

  reporter.on_finish(empty_move, stats);

  EXPECT_EQ(out.str(), "bestmove 0000\n");
}

TEST(UciScoreTest, OrdinaryScoresAreInCentipawns) {
  EXPECT_EQ(uci_score(0), "cp 0");
  EXPECT_EQ(uci_score(35), "cp 35");
  EXPECT_EQ(uci_score(-120), "cp -120");
  EXPECT_EQ(uci_score(MATE_THRESHOLD), "cp " + std::to_string(MATE_THRESHOLD));
  EXPECT_EQ(uci_score(-MATE_THRESHOLD), "cp -" + std::to_string(MATE_THRESHOLD));
}

TEST(UciScoreTest, MatingScoresCountFullMoves) {
  // The mated side has no move at ply 1 (mate in 1), ply 3 (mate in 2), ply 5 (mate in 3)
  EXPECT_EQ(uci_score(MATE_SCORE - 1), "mate 1");
  EXPECT_EQ(uci_score(MATE_SCORE - 3), "mate 2");
  EXPECT_EQ(uci_score(MATE_SCORE - 5), "mate 3");
}

TEST(UciScoreTest, MatedScoresAreNegative) {
  // The side to move has no move at ply 2 (mated in 1), ply 4 (mated in 2), ply 0 (already checkmated)
  EXPECT_EQ(uci_score(-(MATE_SCORE - 2)), "mate -1");
  EXPECT_EQ(uci_score(-(MATE_SCORE - 4)), "mate -2");
  EXPECT_EQ(uci_score(-MATE_SCORE), "mate 0");
}

TEST_F(SearchReporterTest, UciIterationOutputsInfoLine) {
  UciReporter reporter(out);

  constexpr int score = 25;
  constexpr milliseconds elapsed(100);
  reporter.on_iteration(BestMove{.move = fake_move, .score = score}, 3, stats, elapsed);

  // 200 nodes in 100 ms
  EXPECT_EQ(out.str(), "info depth 3 score cp 25 nodes 200 nps 2000 time 100 pv e2e4\n");
}

TEST_F(SearchReporterTest, UciIterationOutputsMateScore) {
  UciReporter reporter(out);

  reporter.on_iteration(BestMove{.move = fake_move, .score = MATE_SCORE - 3}, 4, stats, iteration_time);

  EXPECT_TRUE(out.str().contains(" score mate 2 ")) << out.str();
}

TEST_F(SearchReporterTest, UciIterationWithoutMoveHasNoPv) {
  UciReporter reporter(out);

  reporter.on_iteration(BestMove{.move = Move::null(), .score = -MATE_SCORE}, 1, stats, iteration_time);

  EXPECT_EQ(out.str(), "info depth 1 score mate 0 nodes 200 nps 20000 time 10\n");
}

TEST_F(SearchReporterTest, UciIterationUnderOneMillisecondStillHasASpeed) {
  UciReporter reporter(out);

  constexpr microseconds elapsed(500);
  reporter.on_iteration(BestMove{.move = fake_move, .score = 0}, 1, stats, elapsed);

  // 200 nodes in 0.5 ms
  EXPECT_EQ(out.str(), "info depth 1 score cp 0 nodes 200 nps 400000 time 0 pv e2e4\n");
}

TEST_F(SearchReporterTest, UciIterationHandlesZeroTime) {
  UciReporter reporter(out);

  reporter.on_iteration(BestMove{.move = fake_move, .score = 0}, 1, stats, steady_clock::duration::zero());

  EXPECT_EQ(out.str(), "info depth 1 score cp 0 nodes 200 nps 0 time 0 pv e2e4\n");
}

TEST_F(SearchReporterTest, BenchOutputsCorrectNodeAggregation) {
  BenchReporter reporter(out);

  reporter.on_finish(best_move, stats);

  const std::string result = out.str();

  const uint64_t total_nodes = stats.negamax_nodes + stats.quiescence_nodes;

  EXPECT_NE(result.find("bench nodes " + std::to_string(total_nodes)), std::string::npos);

  EXPECT_NE(result.find("negamax_nodes " + std::to_string(stats.negamax_nodes)), std::string::npos);

  EXPECT_NE(result.find("quiescence_nodes " + std::to_string(stats.quiescence_nodes)), std::string::npos);

  EXPECT_NE(result.find("time(s)"), std::string::npos);
  EXPECT_NE(result.find("nps"), std::string::npos);
}

TEST_F(SearchReporterTest, BenchHandlesZeroTimeGracefully) {
  const auto start_time = std::chrono::steady_clock::now();

  BenchReporter reporter(out, [start_time] { return start_time; });
  reporter.on_finish(best_move, stats);

  const std::string result = out.str();

  EXPECT_NE(result.find("bench nodes "), std::string::npos);
  EXPECT_NE(result.find("nps "), std::string::npos);
}

}  // namespace
}  // namespace bitbishop::testing