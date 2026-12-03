#include <gtest/gtest.h>

#include <bitbishop/color.hpp>
#include <bitbishop/piece.hpp>

namespace bitbishop::testing {

/**
 * @test Verifies equality operator for same pieces.
 */
TEST(PieceTest, EqualityOperatorForSamePieces) {
  EXPECT_EQ(pieces::WHITE_PAWN, pieces::WHITE_PAWN);
  EXPECT_EQ(pieces::BLACK_KNIGHT, pieces::BLACK_KNIGHT);
}

/**
 * @test Verifies equality operator for different pieces.
 */
TEST(PieceTest, EqualityOperatorForDifferentPieces) {
  EXPECT_NE(pieces::WHITE_PAWN, pieces::WHITE_KNIGHT);
  EXPECT_NE(pieces::WHITE_PAWN, pieces::BLACK_PAWN);
}

/**
 * @test Verifies inequality operator.
 */
TEST(PieceTest, InequalityOperator) {
  EXPECT_TRUE(pieces::WHITE_PAWN != pieces::WHITE_KNIGHT);
  EXPECT_TRUE(pieces::WHITE_PAWN != pieces::BLACK_PAWN);
  EXPECT_FALSE(pieces::WHITE_PAWN != pieces::WHITE_PAWN);
}

/**
 * @test Verifies pieces of same type but different colors are not equal.
 */
TEST(PieceTest, SameTypeDifferentColorsNotEqual) {
  const Piece white_pawn(Piece::PAWN, Color::WHITE);
  const Piece black_pawn(Piece::PAWN, Color::BLACK);

  EXPECT_EQ(white_pawn.type(), black_pawn.type());
  EXPECT_NE(white_pawn.color(), black_pawn.color());
  EXPECT_NE(white_pawn, black_pawn);
}

}  // namespace bitbishop::testing