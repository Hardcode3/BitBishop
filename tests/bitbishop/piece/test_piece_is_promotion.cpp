#include <gtest/gtest.h>

#include <bitbishop/piece.hpp>

namespace bitbishop::testing {

TEST(PieceTest, IsPromotionReturnsTrueOnPromotionPieces) {
  EXPECT_TRUE(pieces::BLACK_BISHOP.is_promotion());
  EXPECT_TRUE(pieces::BLACK_KNIGHT.is_promotion());
  EXPECT_TRUE(pieces::BLACK_QUEEN.is_promotion());
  EXPECT_TRUE(pieces::BLACK_ROOK.is_promotion());

  EXPECT_TRUE(pieces::WHITE_BISHOP.is_promotion());
  EXPECT_TRUE(pieces::WHITE_KNIGHT.is_promotion());
  EXPECT_TRUE(pieces::WHITE_QUEEN.is_promotion());
  EXPECT_TRUE(pieces::WHITE_ROOK.is_promotion());
}

TEST(PieceTest, IsPromotionReturnsFalseOnNonPromotionPieces) {
  EXPECT_FALSE(pieces::BLACK_KING.is_promotion());
  EXPECT_FALSE(pieces::BLACK_PAWN.is_promotion());

  EXPECT_FALSE(pieces::WHITE_KING.is_promotion());
  EXPECT_FALSE(pieces::WHITE_PAWN.is_promotion());
}

}  // namespace bitbishop::testing