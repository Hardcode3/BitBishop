#include <gtest/gtest.h>

#include <bitbishop/piece.hpp>

namespace bitbishop::testing {

/**
 * @test Verifies White piece constants are correctly defined.
 */
TEST(PieceTest, WhitePieceConstantsAreCorrect) {
  using namespace pieces;

  EXPECT_EQ(WHITE_PAWN.type(), Piece::PAWN);
  EXPECT_TRUE(WHITE_PAWN.is_white());

  EXPECT_EQ(WHITE_KNIGHT.type(), Piece::KNIGHT);
  EXPECT_TRUE(WHITE_KNIGHT.is_white());

  EXPECT_EQ(WHITE_BISHOP.type(), Piece::BISHOP);
  EXPECT_TRUE(WHITE_BISHOP.is_white());

  EXPECT_EQ(WHITE_ROOK.type(), Piece::ROOK);
  EXPECT_TRUE(WHITE_ROOK.is_white());

  EXPECT_EQ(WHITE_QUEEN.type(), Piece::QUEEN);
  EXPECT_TRUE(WHITE_QUEEN.is_white());

  EXPECT_EQ(WHITE_KING.type(), Piece::KING);
  EXPECT_TRUE(WHITE_KING.is_white());
}

/**
 * @test Verifies Black piece constants are correctly defined.
 */
TEST(PieceTest, BlackPieceConstantsAreCorrect) {
  using namespace pieces;

  EXPECT_EQ(BLACK_PAWN.type(), Piece::PAWN);
  EXPECT_TRUE(BLACK_PAWN.is_black());

  EXPECT_EQ(BLACK_KNIGHT.type(), Piece::KNIGHT);
  EXPECT_TRUE(BLACK_KNIGHT.is_black());

  EXPECT_EQ(BLACK_BISHOP.type(), Piece::BISHOP);
  EXPECT_TRUE(BLACK_BISHOP.is_black());

  EXPECT_EQ(BLACK_ROOK.type(), Piece::ROOK);
  EXPECT_TRUE(BLACK_ROOK.is_black());

  EXPECT_EQ(BLACK_QUEEN.type(), Piece::QUEEN);
  EXPECT_TRUE(BLACK_QUEEN.is_black());

  EXPECT_EQ(BLACK_KING.type(), Piece::KING);
  EXPECT_TRUE(BLACK_KING.is_black());
}

/**
 * @test Verifies constants can be used in comparisons.
 */
TEST(PieceTest, ConstantsCanBeUsedInComparisons) {
  using namespace pieces;

  Piece piece('P');
  EXPECT_EQ(piece, WHITE_PAWN);
  EXPECT_NE(piece, BLACK_PAWN);
  EXPECT_NE(piece, WHITE_KNIGHT);
}

}  // namespace bitbishop::testing