#include <gtest/gtest.h>

#include <algorithm>
#include <bitbishop/interface/search_worker.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

namespace bitbishop::testing {

TEST(SearchWorkerTest, StartPublishesFinishReportWithDepth1) {
  Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.depth = 1;

  uci::SearchWorker worker(board, limits);
  worker.start();
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_TRUE(reports.back().best.move.has_value());
  EXPECT_TRUE(std::any_of(reports.begin(), reports.end(), [](const uci::SearchReport& report) {
    return report.kind == uci::SearchReportKind::Iteration;
  }));
}

TEST(SearchWorkerTest, StartPublishesFinishReportWithInfiniteSearch) {
  Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.infinite = true;

  uci::SearchWorker worker(board, limits);
  worker.start();
  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  worker.stop();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_TRUE(reports.back().best.move.has_value());
  EXPECT_TRUE(std::any_of(reports.begin(), reports.end(), [](const uci::SearchReport& report) {
    return report.kind == uci::SearchReportKind::Iteration;
  }));
}

TEST(SearchWorkerTest, DepthLimitIsHonoredWithATimeLimit) {
  Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.depth = 2;
  limits.movetime = 60'000;  // way longer than a depth 2 search

  uci::SearchWorker worker(board, limits);
  worker.start();
  const auto start = std::chrono::steady_clock::now();
  while (!worker.is_finished() && std::chrono::steady_clock::now() - start < std::chrono::seconds(10)) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  ASSERT_TRUE(worker.is_finished()) << "the search should stop at depth 2 without waiting for the clock";
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_EQ(reports.back().depth, 2);
  EXPECT_TRUE(reports.back().best.move.has_value());
}

TEST(SearchWorkerTest, NonPositiveDepthStillProducesAMove) {
  Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.depth = 0;

  uci::SearchWorker worker(board, limits);
  worker.start();
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_TRUE(reports.back().best.move.has_value());
}

TEST(SearchWorkerTest, TinyTimeBudgetStillProducesALegalMove) {
  // Kiwipete: a depth 1 search takes far more than 1 ms, so it is stopped before completing.
  Board board("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
  uci::SearchLimits limits;
  limits.movetime = 1;

  uci::SearchWorker worker(board, limits);
  worker.start();
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  ASSERT_TRUE(reports.back().best.move.has_value()) << "the engine must never answer bestmove 0000 with legal moves";

  std::vector<Move> legal_moves;
  movegen::generate_legal_moves(legal_moves, board);
  const std::string played = reports.back().best.move->to_uci();
  EXPECT_TRUE(std::ranges::any_of(legal_moves, [&](const Move& move) { return move.to_uci() == played; }))
      << played << " is not a legal move";
}

TEST(SearchWorkerTest, CheckmatedSideReportsNoMove) {
  // Black king h8 is mated by the queen on g7, protected by the king on f7.
  Board board("7k/5KQ1/8/8/8/8/8/8 b - - 0 1");
  uci::SearchLimits limits;
  limits.depth = 1;

  uci::SearchWorker worker(board, limits);
  worker.start();
  worker.wait();

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_FALSE(reports.back().best.move.has_value());
}

TEST(SearchWorkerTest, MovetimeStopsSearchAutomatically) {
  Board board = Board::StartingPosition();
  uci::SearchLimits limits;
  limits.movetime = 50;

  uci::SearchWorker worker(board, limits);
  const auto start = std::chrono::steady_clock::now();
  worker.start();
  worker.wait();
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);

  const auto reports = worker.drain_reports();
  ASSERT_FALSE(reports.empty());
  EXPECT_EQ(reports.back().kind, uci::SearchReportKind::Finish);
  EXPECT_TRUE(reports.back().best.move.has_value());
  EXPECT_GE(elapsed.count(), *limits.movetime);
  EXPECT_LT(elapsed.count(), *limits.movetime * 4);  // very permissive for slow ci builds and tests
  EXPECT_TRUE(std::any_of(reports.begin(), reports.end(), [](const uci::SearchReport& report) {
    return report.kind == uci::SearchReportKind::Iteration;
  }));
}

}  // namespace bitbishop::testing