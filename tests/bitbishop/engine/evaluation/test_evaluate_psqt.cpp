#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/engine/evaluation.hpp>

namespace bitbishop::testing {

using namespace engine;
using namespace squares;
using namespace pieces;

TEST(PSqTEvaluationTest, StartingPosWhitesHaveNonZeroEvaluation) {
  const Board board = Board::StartingPosition();

  const int score = evaluate_psqt(board, Color::WHITE);

  EXPECT_NE(score, 0);
}

TEST(PSqTEvaluationTest, StartingPosBlacksHaveNonZeroEvaluation) {
  const Board board = Board::StartingPosition();

  const int score = evaluate_psqt(board, Color::BLACK);

  EXPECT_NE(score, 0);
}

TEST(PSqTEvaluationTest, EmptyBoardEvaluatesToZero) {
  const Board board = Board::Empty();

  const int white_score = evaluate_psqt(board, Color::WHITE);
  const int black_score = evaluate_psqt(board, Color::BLACK);

  EXPECT_EQ(white_score, 0);
  EXPECT_EQ(black_score, 0);
}

}  // namespace bitbishop::testing