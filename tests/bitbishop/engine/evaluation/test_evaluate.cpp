#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/engine/evaluation.hpp>

namespace bitbishop::testing {

using namespace engine;
using namespace squares;
using namespace pieces;

TEST(TestScoreEvaluation, StartingPosWhiteHasZeroScore) {
  Board board = Board::StartingPosition();
  board.set_side_to_move(Color::WHITE);

  const int score = evaluate(board);

  EXPECT_EQ(score, 0);
}

TEST(TestScoreEvaluation, StartingPosBlackHasZeroScore) {
  Board board = Board::StartingPosition();
  board.set_side_to_move(Color::BLACK);

  const int score = evaluate(board);

  EXPECT_EQ(score, 0);
}

TEST(TestScoreEvaluation, ExtraWhiteQueenIsPositive) {
  const Board board("3qk3/8/8/8/8/8/8/2QQK3 w - - 0 1");

  EXPECT_GT(evaluate(board), 0);
}

TEST(TestScoreEvaluation, ScoreForSideToMoveMatchesWhiteScoreWhenWhiteToMove) {
  const Board board("3qk3/8/8/8/8/8/8/2QQK3 w - - 0 1");

  EXPECT_EQ(evaluate_for_side_to_move(board), evaluate(board));
}

TEST(TestScoreEvaluation, ScoreForSideToMoveIsNegatedWhenBlackToMove) {
  const Board board("3qk3/8/8/8/8/8/8/2QQK3 b - - 0 1");

  EXPECT_EQ(evaluate_for_side_to_move(board), -evaluate(board));
  EXPECT_LT(evaluate_for_side_to_move(board), 0);
}

TEST(TestScoreEvaluation, EmptyBoardEvaluatesToZero) {
  Board board = Board::Empty();
  board.set_side_to_move(Color::WHITE);

  const int white_score = evaluate(board);

  board.set_side_to_move(Color::BLACK);

  const int black_score = evaluate(board);

  EXPECT_EQ(white_score, 0);
  EXPECT_EQ(black_score, 0);
}

}  // namespace bitbishop::testing