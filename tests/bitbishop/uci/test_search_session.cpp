#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/helpers/async.hpp>
#include <bitbishop/uci/search_limits.hpp>
#include <bitbishop/uci/search_session.hpp>
#include <chrono>
#include <functional>
#include <sstream>
#include <thread>

namespace bitbishop::testing {
namespace {

using namespace std::chrono_literals;

bool wait_until_idle(uci::SearchSession& session, std::chrono::milliseconds timeout = 1000ms) {
  return wait_for(
      [&session] {
        session.poll();
        return session.is_idle();
      },
      timeout);
}

TEST(SearchSessionTest, StartsIdleAndPollIsNoopWhenNoSearchIsRunning) {
  std::stringstream output;
  uci::SearchSession session(output);

  EXPECT_TRUE(session.is_idle());
  session.poll();
  EXPECT_TRUE(session.is_idle());
  EXPECT_TRUE(output.str().empty());
}

TEST(SearchSessionTest, StartGoDepthOneProducesBestMoveAndBecomesIdle) {
  std::stringstream output;
  uci::SearchSession session(output);

  const uci::SearchLimits limits{.depth = 1};

  session.start_go(Board::StartingPosition(), limits);

  ASSERT_TRUE(wait_until_idle(session));

  const std::string result = output.str();
  EXPECT_NE(result.find("bestmove "), std::string::npos);
}

TEST(SearchSessionTest, StartBenchDepthOneProducesBenchSummaryAndBecomesIdle) {
  std::stringstream output;
  uci::SearchSession session(output);

  const uci::SearchLimits limits{.depth = 1};

  session.start_bench(Board::StartingPosition(), limits);

  ASSERT_TRUE(wait_until_idle(session));

  const std::string result = output.str();
  EXPECT_NE(result.find("bench nodes "), std::string::npos);
  EXPECT_NE(result.find("negamax_nodes "), std::string::npos);
  EXPECT_NE(result.find("quiescence_nodes "), std::string::npos);
  EXPECT_NE(result.find("nps "), std::string::npos);
}

TEST(SearchSessionTest, RequestStopInterruptsInfiniteSearchAndStillFinalizes) {
  std::stringstream output;
  uci::SearchSession session(output);

  const uci::SearchLimits limits{.infinite = true};

  session.start_go(Board::StartingPosition(), limits);
  std::this_thread::sleep_for(20ms);
  session.request_stop();

  ASSERT_TRUE(wait_until_idle(session, 1500ms));
  EXPECT_NE(output.str().find("bestmove "), std::string::npos);
}

TEST(SearchSessionTest, StartBenchWithInfiniteLimitCompletesWithoutManualStop) {
  std::stringstream output;
  uci::SearchSession session(output);

  // Stalemate position keeps the converted fixed-depth bench path very fast.
  const Board board("K7/8/8/8/8/8/5Q2/7k b - - 0 1");

  const uci::SearchLimits limits{.infinite = true};

  session.start_bench(board, limits);

  ASSERT_TRUE(wait_until_idle(session, 1500ms));
  EXPECT_NE(output.str().find("bench nodes "), std::string::npos);
}

TEST(SearchSessionTest, StartBenchWithTheClockOfTheOtherSideOnlyCompletesWithoutManualStop) {
  std::stringstream output;
  uci::SearchSession session(output);

  // Black to move, with a clock for White only: the search would run until "stop", so the bench gets a fixed depth.
  // The stalemate keeps that depth very fast.
  const Board board("K7/8/8/8/8/8/5Q2/7k b - - 0 1");

  const uci::SearchLimits limits{.wtime = 1'000};

  session.start_bench(board, limits);

  ASSERT_TRUE(wait_until_idle(session, 1500ms));
  EXPECT_NE(output.str().find("bench nodes "), std::string::npos);
}

}  // namespace
}  // namespace bitbishop::testing