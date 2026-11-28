#include <gtest/gtest.h>

#include <bitbishop/piece.hpp>

namespace bitbishop::testing {

/**
 * @test Verifies same piece type for both colors.
 */
TEST(PieceTest, SameTypeForBothColors) {
  EXPECT_EQ(pieces::WHITE_PAWN.type(), pieces::BLACK_PAWN.type());
  EXPECT_EQ(pieces::WHITE_KNIGHT.type(), pieces::BLACK_KNIGHT.type());
  EXPECT_EQ(pieces::WHITE_BISHOP.type(), pieces::BLACK_BISHOP.type());
  EXPECT_EQ(pieces::WHITE_ROOK.type(), pieces::BLACK_ROOK.type());
  EXPECT_EQ(pieces::WHITE_QUEEN.type(), pieces::BLACK_QUEEN.type());
  EXPECT_EQ(pieces::WHITE_KING.type(), pieces::BLACK_KING.type());
}

/**
 * @test Verifies all piece types are distinct.
 */
TEST(PieceTest, AllPieceTypesAreDistinct) {
  EXPECT_NE(Piece::PAWN, Piece::KNIGHT);
  EXPECT_NE(Piece::PAWN, Piece::BISHOP);
  EXPECT_NE(Piece::PAWN, Piece::ROOK);
  EXPECT_NE(Piece::PAWN, Piece::QUEEN);
  EXPECT_NE(Piece::PAWN, Piece::KING);

  EXPECT_NE(Piece::KNIGHT, Piece::BISHOP);
  EXPECT_NE(Piece::KNIGHT, Piece::ROOK);
  EXPECT_NE(Piece::KNIGHT, Piece::QUEEN);
  EXPECT_NE(Piece::KNIGHT, Piece::KING);
}

TEST(PieceTest, GetAllPieceTypes) {
  std::array<Piece::Type, Piece::TYPE_COUNT> types = Piece::ALL_TYPES;

  std::array<Piece::Type, Piece::TYPE_COUNT> expected = {Piece::PAWN, Piece::KNIGHT, Piece::BISHOP,
                                                         Piece::ROOK, Piece::QUEEN,  Piece::KING};

  EXPECT_EQ(types, expected);
}

}  // namespace bitbishop::testing