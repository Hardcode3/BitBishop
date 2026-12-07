#include <gtest/gtest.h>

#include <array>
#include <bitbishop/color.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/piece.hpp>
#include <cstddef>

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

  const Piece piece('P');
  EXPECT_EQ(piece, WHITE_PAWN);
  EXPECT_NE(piece, BLACK_PAWN);
  EXPECT_NE(piece, WHITE_KNIGHT);
}

/**
 * @test Verifies NO_PIECE is the default-constructed piece, has neither type nor color, and is not valid.
 */
TEST(PieceTest, NoPieceIsTheDefaultPieceAndIsNotValid) {
  using namespace pieces;

  VALIDATE_CX(Piece{} == NO_PIECE);
  VALIDATE_CX(NO_PIECE.type() == Piece::NO_TYPE);
  VALIDATE_CX(NO_PIECE.color() == Color::NO_COLOR);
  VALIDATE_CX(!NO_PIECE.is_valid());
  VALIDATE_CX(!NO_PIECE.is_white());
  VALIDATE_CX(!NO_PIECE.is_black());
  VALIDATE_CX(!NO_PIECE.is_promotion());
}

/**
 * @test Verifies is_valid() is true for every real piece and false for NO_PIECE only.
 */
TEST(PieceTest, IsValidIsFalseForNoPieceOnly) {
  for (const Color color : ALL_COLORS) {
    for (const Piece::Type type : Piece::ALL_TYPES) {
      EXPECT_TRUE(Piece(type, color).is_valid());
    }
  }

  VALIDATE_CX(pieces::WHITE_KING.is_valid());
  VALIDATE_CX(!pieces::NO_PIECE.is_valid());
}

/**
 * @test Verifies to_index() gives each piece its own entry below INDEX_COUNT: 0 to 5 for Black, 8 to 13 for White.
 */
TEST(PieceTest, ToIndexGivesEachPieceItsOwnEntry) {
  std::array<bool, Piece::INDEX_COUNT> taken{};
  for (const Color color : ALL_COLORS) {
    for (const Piece::Type type : Piece::ALL_TYPES) {
      const std::size_t index = to_index(Piece(type, color));

      ASSERT_LT(index, Piece::INDEX_COUNT);
      EXPECT_FALSE(taken.at(index)) << "two pieces share entry " << index;
      taken.at(index) = true;
    }
  }

  VALIDATE_CX(to_index(pieces::BLACK_PAWN) == 0);
  VALIDATE_CX(to_index(pieces::BLACK_KING) == 5);
  VALIDATE_CX(to_index(pieces::WHITE_PAWN) == 8);
  VALIDATE_CX(to_index(pieces::WHITE_KING) == Piece::INDEX_COUNT - 1);
}

/**
 * @test Verifies the boolean conversion of a piece is is_valid().
 */
TEST(PieceTest, BoolConversionIsIsValid) {
  using namespace pieces;

  VALIDATE_CX(!static_cast<bool>(NO_PIECE));
  VALIDATE_CX(static_cast<bool>(WHITE_PAWN));
  VALIDATE_CX(static_cast<bool>(BLACK_KING));
}

}  // namespace bitbishop::testing