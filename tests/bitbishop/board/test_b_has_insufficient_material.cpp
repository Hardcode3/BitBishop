#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <tuple>

namespace bitbishop::testing {

TEST(BoardTest, TwoKingsIsInsufficientMaterial) {
  const Board board("8/8/8/8/4k3/8/8/2K5 w KQkq - 0 1");
  EXPECT_TRUE(board.has_insufficient_material());
}

TEST(BoardTest, KingKnightVsKingIsInsufficientMaterial) {
  const Board board("8/8/8/8/4k3/2N5/8/2K5 b KQkq - 0 1");
  EXPECT_TRUE(board.has_insufficient_material());
}

TEST(BoardTest, KingBishopVsKingIsInsufficientMaterial) {
  const Board board("8/8/8/1B6/4k3/8/8/2K5 b KQkq - 0 1");
  EXPECT_TRUE(board.has_insufficient_material());
}

TEST(BoardTest, KingVsKingKnightIsInsufficientMaterial) {
  const Board board("8/8/6n1/8/4k3/8/8/2K5 w KQkq - 0 1");
  EXPECT_TRUE(board.has_insufficient_material());
}

TEST(BoardTest, KingVsKingBishopIsInsufficientMaterial) {
  const Board board("8/2b5/8/8/4k3/8/8/2K5 w KQkq - 0 1");
  EXPECT_TRUE(board.has_insufficient_material());
}

TEST(BoardTest, KingBishopVsKingBishopOnSameColorIsInsufficientMaterial) {
  const Board board_bishops_on_black_square("8/2b5/8/8/4k3/8/5B2/2K5 b KQkq - 0 1");
  EXPECT_TRUE(board_bishops_on_black_square.has_insufficient_material());

  const Board board_bishops_on_white_square("8/3b4/8/8/4k3/8/4B3/2K5 b KQkq - 0 1");
  EXPECT_TRUE(board_bishops_on_white_square.has_insufficient_material());
}

TEST(BoardTest, KingKnightVsKingKnightIsInsufficientMaterial) {
  const Board board("8/2N5/4n3/8/4k3/8/8/2K5 w KQkq - 0 1");
  EXPECT_TRUE(board.has_insufficient_material());
}

TEST(BoardTest, KingBishopVsKingKnightIsSufficientMaterial) {
  const Board board("8/8/6n1/8/4k3/8/5B2/2K5 w - - 0 1");
  EXPECT_FALSE(board.has_insufficient_material());
}

TEST(BoardTest, KingKnightVsKingBishopIsSufficientMaterial) {
  const Board board("8/2b5/8/8/4k3/2N5/8/2K5 w - - 0 1");
  EXPECT_FALSE(board.has_insufficient_material());
}

TEST(BoardTest, StartingPosIsNotInsufficientMaterial) {
  const Board board = Board::StartingPosition();
  EXPECT_FALSE(board.has_insufficient_material());
}

TEST(BoardDeathTest, HasInsufficientMaterialAssertsWithoutWhiteKing) {
  const Board board("4k3/8/8/8/8/8/8/8 w - - 0 1");
  EXPECT_ASSERTION_FAILURE(std::ignore = board.has_insufficient_material(), "Assertion.*king.Color::WHITE..count");
}

TEST(BoardDeathTest, HasInsufficientMaterialAssertsWithoutBlackKing) {
  const Board board("8/8/8/8/8/8/8/4K3 w - - 0 1");
  EXPECT_ASSERTION_FAILURE(std::ignore = board.has_insufficient_material(), "Assertion.*king.Color::BLACK..count");
}

}  // namespace bitbishop::testing