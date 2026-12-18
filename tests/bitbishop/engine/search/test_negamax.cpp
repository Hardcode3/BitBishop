#include <gtest/gtest.h>

#include <atomic>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/engine/evaluation.hpp>
#include <bitbishop/engine/ordering.hpp>
#include <bitbishop/engine/search.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/helpers/repetition.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/moves/position.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cstddef>
#include <tuple>
#include <vector>

namespace bitbishop::testing {

using namespace moves;
using namespace engine;
using namespace pieces;
using namespace squares;

TEST(NegaMaxDeathTest, BoardWithoutKingsAsserts) {
  Board board = Board::Empty();
  Position pos(board);
  SearchContext context;

  EXPECT_ASSERTION_FAILURE(std::ignore = negamax(pos, 1, ALPHA_INIT, BETA_INIT, 0, context),
                           "Assertion.*king.Color::WHITE..count");
}

TEST(NegaMaxTest, EmptyBoardWithBothKingsDontThrow) {
  Board board = Board::Empty();
  board.set_piece(E5, WHITE_KING);
  board.set_piece(H8, BLACK_KING);

  board.set_side_to_move(Color::WHITE);
  Position pos(board);

  SearchContext context;
  EXPECT_NO_THROW(std::ignore = negamax(pos, 1, ALPHA_INIT, BETA_INIT, 0, context));
}

TEST(NegaMaxTest, FindsScolarsMateInOne) {
  // White to move, Queen can take on f7 for mate
  Board board = Board("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5Q2/PPPP1PPP/RNB1K1NR w KQkq - 0 1");
  Position pos(board);
  SearchContext context;

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);

  EXPECT_GT(best.score, engine::MATE_THRESHOLD);
  ASSERT_FALSE(best.move.is_null());
  EXPECT_EQ(best.move, Move::make_capture(F3, F7));
}

TEST(NegaMaxTest, FindsCornerMateInOne) {
  Board board("7k/5K2/6Q1/8/8/8/8/8 w - - 0 1");
  Position pos(board);
  SearchContext context;

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);

  EXPECT_GT(best.score, engine::MATE_THRESHOLD);
  ASSERT_FALSE(best.move.is_null());
  EXPECT_EQ(best.move, Move::make_quiet(G6, H5));
}

TEST(NegaMaxTest, FindsStaleMateByWhiteQueenInCorner) {
  Board board("K7/8/8/8/8/8/5Q2/7k b - - 0 1");
  Position pos(board);
  SearchContext context;

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);

  EXPECT_EQ(best.score, 0);
  EXPECT_TRUE(best.move.is_null());
}

TEST(NegaMaxTest, FindsStaleMateByWhiteAllBlackPiecesBlocked) {
  Board board("k7/7R/8/7p/b4p1P/5N2/8/RQ5K b - - 0 1");
  Position pos(board);
  SearchContext context;

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);

  EXPECT_EQ(best.score, 0);
  EXPECT_TRUE(best.move.is_null());
}

TEST(NegaMaxTest, KingVsKingIsInsufficientMaterialDraw) {
  Board board("8/8/8/8/8/8/8/K1k5 w - - 0 1");
  Position pos(board);
  SearchContext context;

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);

  EXPECT_EQ(best.score, 0);
  EXPECT_TRUE(best.move.is_null());
}

TEST(NegaMaxTest, KingVsKingAndBishopIsInsufficientMaterialDraw) {
  Board board("8/8/8/8/8/8/8/KBk5 w - - 0 1");
  Position pos(board);
  SearchContext context;

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);

  EXPECT_EQ(best.score, 0);
  EXPECT_TRUE(best.move.is_null());
}

TEST(NegaMaxTest, KingVsKingAndKnightIsInsufficientMaterialDraw) {
  Board board("8/8/8/8/8/8/8/KNk5 w - - 0 1");
  Position pos(board);
  SearchContext context;

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);

  EXPECT_EQ(best.score, 0);
  EXPECT_TRUE(best.move.is_null());
}

TEST(NegaMaxTest, KingAndBishopVsKingAndSameColorBishopIsInsufficientMaterialDraw) {
  Board board("8/8/8/3b4/8/3B4/8/K1k5 w - - 0 1");
  Position pos(board);
  SearchContext context;

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);

  EXPECT_EQ(best.score, 0);
  EXPECT_TRUE(best.move.is_null());
}

/**
 * @test Quiescence scores are relative to the side to move.
 * @brief Black to move with an extra queen must be a positive score for the side to move.
 */
TEST(QuiesceTest, ScoreIsRelativeToTheSideToMove) {
  Board black_to_move("4k3/8/8/8/3q4/8/8/4K3 b - - 0 1");
  Position black_pos(black_to_move);
  Board white_to_move("4k3/8/8/8/3q4/8/8/4K3 w - - 0 1");
  Position white_pos(white_to_move);
  SearchContext context;

  EXPECT_GT(quiesce(black_pos, ALPHA_INIT, BETA_INIT, context), 0);
  EXPECT_LT(quiesce(white_pos, ALPHA_INIT, BETA_INIT, context), 0);
}

/**
 * @test Search wins a hanging queen, whatever the side to move and the search depth parity.
 * @brief A pawn can capture an undefended queen: it must be the best move from depth 1 to 4.
 */
TEST(NegaMaxTest, WhiteCapturesHangingQueenAtEveryDepth) {
  for (std::size_t depth = 1; depth <= 4; ++depth) {
    Board board("4k3/8/8/3q4/4P3/8/8/4K3 w - - 0 1");
    Position pos(board);
    SearchContext context;

    const BestMove best = negamax(pos, depth, ALPHA_INIT, BETA_INIT, 0, context);

    ASSERT_FALSE(best.move.is_null()) << "depth " << depth;
    EXPECT_EQ(best.move, Move::make_capture(E4, D5)) << "depth " << depth;
    EXPECT_GT(best.score, 0) << "depth " << depth;
  }
}

TEST(NegaMaxTest, BlackCapturesHangingQueenAtEveryDepth) {
  for (std::size_t depth = 1; depth <= 4; ++depth) {
    Board board("4k3/8/8/4p3/3Q4/8/8/4K3 b - - 0 1");
    Position pos(board);
    SearchContext context;

    const BestMove best = negamax(pos, depth, ALPHA_INIT, BETA_INIT, 0, context);

    ASSERT_FALSE(best.move.is_null()) << "depth " << depth;
    EXPECT_EQ(best.move, Move::make_capture(E5, D4)) << "depth " << depth;
    EXPECT_GT(best.score, 0) << "depth " << depth;
  }
}

/**
 * @test Search returns a draw score on threefold repetition.
 * @brief Validates the new repetition cut-off in `engine::negamax(Position&, ...)` and `engine::quiesce(Position&,
 * ...)`.
 *
 * We explicitly pre-load the Position history to a threefold repetition, then assert the search returns `0`
 * immediately (draw) and does not propose a move (since it should not search further from a repeated node).
 */
TEST(NegaMaxTest, ThreefoldRepetitionIsDraw) {
  Board board = Board::StartingPosition();
  Position pos(board);
  SearchContext context;

  apply_knight_repetition_cycle(pos);
  apply_knight_repetition_cycle(pos);
  EXPECT_TRUE(pos.is_threefold_repetition());

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);
  EXPECT_EQ(best.score, 0);
  EXPECT_TRUE(best.move.is_null());

  EXPECT_EQ(quiesce(pos, ALPHA_INIT, BETA_INIT, context), 0);
}

/**
 * @test Twofold repetition does not trigger the repetition draw cut-off.
 * @brief Ensures we don't treat "position seen twice" as an immediate draw.
 */
TEST(NegaMaxTest, TwofoldRepetitionDoesNotAutoDraw) {
  Board board = Board::StartingPosition();
  Position pos(board);
  SearchContext context;

  apply_knight_repetition_cycle(pos);
  EXPECT_FALSE(pos.is_threefold_repetition());

  const BestMove best = negamax(pos, 1, ALPHA_INIT, BETA_INIT, 0, context);
  EXPECT_FALSE(best.move.is_null());
}

/**
 * @test Search returns a draw score on the 50-move rule.
 * @brief Ensures halfmove clock >= 100 is treated as a claimable draw during search.
 */
TEST(NegaMaxTest, FiftyMoveRuleIsDraw) {
  Board board("8/8/8/8/8/8/8/RKk5 w - - 100 1");
  Position pos(board);
  SearchContext context;

  const BestMove best = negamax(pos, 2, ALPHA_INIT, BETA_INIT, 0, context);
  EXPECT_EQ(best.score, 0);
  EXPECT_TRUE(best.move.is_null());

  EXPECT_EQ(quiesce(pos, ALPHA_INIT, BETA_INIT, context), 0);
}

/**
 * @test A stopped search returns at once.
 * @brief With the stop flag already set, negamax explores no node below the root and returns no move.
 */
TEST(NegaMaxTest, StoppedSearchReturnsWithoutMove) {
  Board board = Board::StartingPosition();
  Position pos(board);
  const std::atomic<bool> stop_flag{true};
  SearchContext context{.stop_flag = &stop_flag};

  const BestMove best = negamax(pos, 3, ALPHA_INIT, BETA_INIT, 0, context);
  EXPECT_TRUE(best.move.is_null());
  EXPECT_EQ(best.score, 0);
  EXPECT_EQ(context.stats.negamax_nodes, 1U);
  EXPECT_EQ(context.stats.quiescence_nodes, 0U);
}

/**
 * @test A stopped quiescence search returns at once.
 * @brief With the stop flag already set, quiesce returns alpha without searching the capture of the hanging queen.
 */
TEST(QuiesceTest, StoppedSearchReturnsAlpha) {
  Board board("4k3/8/8/3q4/4P3/8/8/4K3 w - - 0 1");
  Position pos(board);
  const std::atomic<bool> stop_flag{true};
  SearchContext context{.stop_flag = &stop_flag};

  EXPECT_EQ(quiesce(pos, -100, 100, context), -100);
  EXPECT_EQ(context.stats.quiescence_nodes, 1U);
}

/**
 * @test A quiet move that causes a beta cutoff teaches the ordering tables.
 * @brief Every move of the start position scores above beta: the first one searched cuts off, becomes the first
 * killer of its ply, and gains depth² in history. At depth 1 the children are quiescence nodes, which never cut off
 * into the tables: the root is the only node that teaches them.
 */
TEST(NegaMaxTest, QuietCutoffMoveBecomesKillerAndGainsHistory) {
  Board board = Board::StartingPosition();
  Position pos(board);
  SearchContext context;
  constexpr std::size_t PLY = 3;
  constexpr std::size_t DEPTH = 1;
  constexpr int BETA = -1000;

  const BestMove best = negamax(pos, DEPTH, ALPHA_INIT, BETA, static_cast<int>(PLY), context);

  EXPECT_EQ(best.score, BETA);
  ASSERT_FALSE(best.move.is_null());
  EXPECT_FALSE(best.move.is_capture() || best.move.is_promotion());
  EXPECT_EQ(context.ordering_tbl.killers[PLY][0], best.move);
  EXPECT_TRUE(context.ordering_tbl.killers[PLY][1].is_null());
  EXPECT_EQ(context.ordering_tbl.get_history_score(Color::WHITE, best.move), static_cast<int>(DEPTH * DEPTH));
}

/**
 * @test Captures and promotions that cause a beta cutoff leave the ordering tables untouched.
 * @brief In each position the move searched first, a capture or a queen promotion, scores above beta and cuts off.
 * MVV-LVA already orders these moves: they are neither killers nor history.
 */
TEST(NegaMaxTest, CaptureOrPromotionCutoffMoveIsNotKiller) {
  const std::vector<const char*> fens = {
      "7k/8/8/8/8/8/1p6/K7 w - - 0 1",  // The king takes the pawn b2
      "7k/P7/8/8/8/8/8/K7 w - - 0 1",   // The pawn a7 promotes to a queen
  };
  constexpr std::size_t PLY = 3;
  constexpr std::size_t DEPTH = 1;
  constexpr int BETA = -1000;

  for (const char* fen : fens) {
    Board board(fen);
    Position pos(board);
    SearchContext context;

    const BestMove best = negamax(pos, DEPTH, ALPHA_INIT, BETA, static_cast<int>(PLY), context);

    EXPECT_EQ(best.score, BETA) << fen;
    EXPECT_TRUE(best.move.is_capture() || best.move.is_promotion()) << fen;
    EXPECT_TRUE(context.ordering_tbl.killers[PLY][0].is_null()) << fen;
    EXPECT_EQ(context.ordering_tbl.get_history_score(Color::WHITE, best.move), 0) << fen;
  }
}

}  // namespace bitbishop::testing