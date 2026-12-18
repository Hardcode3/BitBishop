#include <gtest/gtest.h>

#include <algorithm>
#include <bitbishop/board.hpp>
#include <bitbishop/engine/evaluation.hpp>
#include <bitbishop/helpers/async.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/uci/search_limits.hpp>
#include <bitbishop/uci/search_worker.hpp>
#include <chrono>
#include <string>
#include <thread>

namespace bitbishop::testing {

// Time a search runs before a test stops it
constexpr std::chrono::milliseconds SEARCH_TIME(200);

TEST(SearchWorkerTest, StartPublishesFinishReportWithDepth1) {
  const Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.depth = 1;

  uci::SearchWorker worker(board, limits);
  worker.start();
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_FALSE(reports.back().best.move.is_null());
  EXPECT_TRUE(std::ranges::any_of(
      reports, [](const uci::SearchReport& report) { return report.kind == uci::SearchReportKind::Iteration; }));
}

TEST(SearchWorkerTest, StartPublishesFinishReportWithInfiniteSearch) {
  const Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.infinite = true;

  uci::SearchWorker worker(board, limits);
  worker.start();
  std::this_thread::sleep_for(SEARCH_TIME);
  worker.stop();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_FALSE(reports.back().best.move.is_null());
  EXPECT_TRUE(std::ranges::any_of(
      reports, [](const uci::SearchReport& report) { return report.kind == uci::SearchReportKind::Iteration; }));
}

TEST(SearchWorkerTest, ReportsAreTimedFromTheStartOfTheSearch) {
  const Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.movetime = static_cast<int>(SEARCH_TIME.count());

  uci::SearchWorker worker(board, limits);
  worker.start();
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_GE(reports.size(), 3U) << "a few iterations, then the finish report";
  EXPECT_GT(reports.front().elapsed, std::chrono::steady_clock::duration::zero());
  EXPECT_TRUE(std::ranges::is_sorted(reports, {}, &uci::SearchReport::elapsed)) << "each report comes after the last";
  EXPECT_GE(reports.back().elapsed, SEARCH_TIME) << "the search stops once its time is spent";
}

TEST(SearchWorkerTest, DepthLimitIsHonoredWithATimeLimit) {
  const Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.depth = 2;
  constexpr int one_minute_ms = 60'000;  // way longer than a depth 2 search
  limits.movetime = one_minute_ms;

  uci::SearchWorker worker(board, limits);
  worker.start();
  ASSERT_TRUE(wait_for([&] { return worker.is_finished(); }, std::chrono::seconds(10)))
      << "the search should stop at depth 2 without waiting for the clock";
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_EQ(reports.back().depth, 2);
  EXPECT_FALSE(reports.back().best.move.is_null());
}

TEST(SearchWorkerTest, NonPositiveDepthStillProducesAMove) {
  const Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.depth = 0;

  uci::SearchWorker worker(board, limits);
  worker.start();
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_FALSE(reports.back().best.move.is_null());
}

TEST(SearchWorkerTest, TinyTimeBudgetStillProducesALegalMove) {
  // Kiwipete: a depth 1 search takes far more than 1 ms, so it is stopped before completing.
  const Board board("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
  uci::SearchLimits limits;
  limits.movetime = 1;

  uci::SearchWorker worker(board, limits);
  worker.start();
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  ASSERT_FALSE(reports.back().best.move.is_null()) << "the engine must never answer bestmove 0000 with legal moves";

  MoveList legal_moves;
  movegen::generate_legal_moves(legal_moves, board);
  const Move played = reports.back().best.move;
  EXPECT_TRUE(std::ranges::any_of(legal_moves, [&](Move move) { return move == played; }))
      << played << " is not a legal move";
}

TEST(SearchWorkerTest, InterruptedFirstIterationKeepsTheBestRootMoveSearched) {
  // Black mates in one with Ra1#, the first root move searched. The search of the next root move can never complete
  // at this depth, so the first iteration is still running when it is stopped.
  const Board board("r6k/4N1pp/8/8/8/8/5PPP/6K1 b - - 0 1");
  MoveList legal_moves;
  movegen::generate_legal_moves(legal_moves, board);
  ASSERT_GT(legal_moves.size(), 1U);
  ASSERT_EQ(legal_moves.front().to_uci(), "a8a1") << "the mate must be the first root move searched";

  uci::SearchLimits limits;
  constexpr int search_depth = 30;
  limits.depth = search_depth;

  uci::SearchWorker worker(board, limits);
  worker.start();
  std::this_thread::sleep_for(SEARCH_TIME);
  worker.stop();

  const auto reports = worker.drain_reports();
  ASSERT_EQ(reports.size(), 1U) << "no iteration completed, only the finish report is expected";
  const uci::SearchReport& finish = reports.back();
  EXPECT_EQ(finish.kind, uci::SearchReportKind::Finish);
  ASSERT_FALSE(finish.best.move.is_null());
  EXPECT_EQ(finish.best.move.to_uci(), "a8a1");
  // The depth and the score of the interrupted iteration (the fallback to the first legal move has neither)
  EXPECT_EQ(finish.depth, search_depth);
  EXPECT_EQ(finish.best.score, engine::MATE_SCORE - 1);
}

TEST(SearchWorkerTest, PositionWithoutOneKingPerSideIsNotSearched) {
  // No white king, no black king, two white kings
  for (const char* fen :
       {"4k3/8/8/8/8/8/8/8 w - - 0 1", "8/8/8/8/8/8/8/4K3 w - - 0 1", "4k3/8/8/8/8/8/8/3KK3 w - - 0 1"}) {
    const Board board(fen);
    uci::SearchLimits limits;
    limits.depth = 3;

    uci::SearchWorker worker(board, limits);
    worker.start();
    worker.wait();

    const auto reports = worker.drain_reports();
    ASSERT_EQ(reports.size(), 1U) << fen;
    EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish) << fen;
    EXPECT_TRUE(reports.back().best.move.is_null()) << fen;
  }
}

TEST(SearchWorkerTest, CheckmatedSideReportsNoMove) {
  // Black king h8 is mated by the queen on g7, protected by the king on f7.
  const Board board("7k/5KQ1/8/8/8/8/8/8 b - - 0 1");
  uci::SearchLimits limits;
  limits.depth = 1;

  uci::SearchWorker worker(board, limits);
  worker.start();
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_TRUE(reports.back().best.move.is_null());
}

// An infinite search on a checkmated side ends at once: each iteration finds no legal move. UCI still forbids
// "bestmove" before "stop" in infinite mode, so the worker must wait for it.
TEST(SearchWorkerTest, InfiniteSearchThatEndsOnItsOwnWaitsForStop) {
  const Board board("7k/5KQ1/8/8/8/8/8/8 b - - 0 1");
  uci::SearchLimits limits;
  limits.infinite = true;

  uci::SearchWorker worker(board, limits);
  worker.start();
  EXPECT_FALSE(wait_for([&] { return worker.is_finished(); }, SEARCH_TIME)) << "finished before stop";
  worker.stop();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_TRUE(reports.back().best.move.is_null());
}

// "go wtime 1000" with Black to move: no budget for Black and no depth limit, so the search is infinite
TEST(SearchWorkerTest, ClockOfTheOtherSideOnlyMakesTheSearchInfinite) {
  const Board board("7k/5KQ1/8/8/8/8/8/8 b - - 0 1");
  uci::SearchLimits limits;
  constexpr int one_second_ms = 1'000;
  limits.wtime = one_second_ms;

  uci::SearchWorker worker(board, limits);
  worker.start();
  EXPECT_FALSE(wait_for([&] { return worker.is_finished(); }, SEARCH_TIME)) << "finished before stop";
  worker.stop();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
}

TEST(SearchWorkerTest, MovetimeStopsSearchAutomatically) {
  const Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  constexpr int movetime_ms = 50;
  limits.movetime = movetime_ms;

  uci::SearchWorker worker(board, limits);
  const auto start = std::chrono::steady_clock::now();
  worker.start();
  worker.wait();
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_FALSE(reports.back().best.move.is_null());
  EXPECT_GE(elapsed.count(), *limits.movetime);
  EXPECT_LT(elapsed.count(), *limits.movetime * 4);  // very permissive for slow ci builds and tests
  EXPECT_TRUE(std::ranges::any_of(
      reports, [](const uci::SearchReport& report) { return report.kind == uci::SearchReportKind::Iteration; }));
}

}  // namespace bitbishop::testing