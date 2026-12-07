#include <gtest/gtest.h>

#include <bitbishop/color.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/piece.hpp>
#include <stdexcept>
#include <tuple>

namespace bitbishop::testing {

/**
 * @test Verifies construction from Type and Color.
 */
TEST(PieceTest, ConstructFromTypeAndColor) {
  const Piece white_pawn(Piece::PAWN, Color::WHITE);
  const Piece black_knight(Piece::KNIGHT, Color::BLACK);

  EXPECT_EQ(white_pawn.type(), Piece::PAWN);
  EXPECT_TRUE(white_pawn.is_white());

  EXPECT_EQ(black_knight.type(), Piece::KNIGHT);
  EXPECT_TRUE(black_knight.is_black());
}

/**
 * @test Verifies White pawn constructed from 'P'.
 */
TEST(PieceTest, ConstructWhitePawnFromChar) {
  const Piece piece('P');

  EXPECT_EQ(piece.type(), Piece::PAWN);
  EXPECT_TRUE(piece.is_pawn());
  EXPECT_FALSE(piece.is_slider());
  EXPECT_TRUE(piece.is_white());
  EXPECT_FALSE(piece.is_black());
  EXPECT_EQ(piece.to_char(), 'P');
}

/**
 * @test Verifies White knight constructed from 'N'.
 */
TEST(PieceTest, ConstructWhiteKnightFromChar) {
  const Piece piece('N');

  EXPECT_EQ(piece.type(), Piece::KNIGHT);
  EXPECT_TRUE(piece.is_knight());
  EXPECT_FALSE(piece.is_slider());
  EXPECT_TRUE(piece.is_white());
  EXPECT_EQ(piece.to_char(), 'N');
}

/**
 * @test Verifies White bishop constructed from 'B'.
 */
TEST(PieceTest, ConstructWhiteBishopFromChar) {
  const Piece piece('B');

  EXPECT_EQ(piece.type(), Piece::BISHOP);
  EXPECT_TRUE(piece.is_bishop());
  EXPECT_TRUE(piece.is_slider());
  EXPECT_TRUE(piece.is_white());
  EXPECT_EQ(piece.to_char(), 'B');
}

/**
 * @test Verifies White rook constructed from 'R'.
 */
TEST(PieceTest, ConstructWhiteRookFromChar) {
  const Piece piece('R');

  EXPECT_EQ(piece.type(), Piece::ROOK);
  EXPECT_TRUE(piece.is_rook());
  EXPECT_TRUE(piece.is_slider());
  EXPECT_TRUE(piece.is_white());
  EXPECT_EQ(piece.to_char(), 'R');
}

/**
 * @test Verifies White queen constructed from 'Q'.
 */
TEST(PieceTest, ConstructWhiteQueenFromChar) {
  const Piece piece('Q');

  EXPECT_EQ(piece.type(), Piece::QUEEN);
  EXPECT_TRUE(piece.is_queen());
  EXPECT_TRUE(piece.is_slider());
  EXPECT_TRUE(piece.is_white());
  EXPECT_EQ(piece.to_char(), 'Q');
}

/**
 * @test Verifies White king constructed from 'K'.
 */
TEST(PieceTest, ConstructWhiteKingFromChar) {
  const Piece piece('K');

  EXPECT_EQ(piece.type(), Piece::KING);
  EXPECT_TRUE(piece.is_king());
  EXPECT_FALSE(piece.is_slider());
  EXPECT_TRUE(piece.is_white());
  EXPECT_EQ(piece.to_char(), 'K');
}

/**
 * @test Verifies Black pawn constructed from 'p'.
 */
TEST(PieceTest, ConstructBlackPawnFromChar) {
  const Piece piece('p');

  EXPECT_EQ(piece.type(), Piece::PAWN);
  EXPECT_TRUE(piece.is_pawn());
  EXPECT_FALSE(piece.is_slider());
  EXPECT_TRUE(piece.is_black());
  EXPECT_FALSE(piece.is_white());
  EXPECT_EQ(piece.to_char(), 'p');
}

/**
 * @test Verifies Black knight constructed from 'n'.
 */
TEST(PieceTest, ConstructBlackKnightFromChar) {
  const Piece piece('n');

  EXPECT_EQ(piece.type(), Piece::KNIGHT);
  EXPECT_TRUE(piece.is_knight());
  EXPECT_FALSE(piece.is_slider());
  EXPECT_TRUE(piece.is_black());
  EXPECT_EQ(piece.to_char(), 'n');
}

/**
 * @test Verifies Black bishop constructed from 'b'.
 */
TEST(PieceTest, ConstructBlackBishopFromChar) {
  const Piece piece('b');

  EXPECT_EQ(piece.type(), Piece::BISHOP);
  EXPECT_TRUE(piece.is_bishop());
  EXPECT_TRUE(piece.is_slider());
  EXPECT_TRUE(piece.is_black());
  EXPECT_EQ(piece.to_char(), 'b');
}

/**
 * @test Verifies Black rook constructed from 'r'.
 */
TEST(PieceTest, ConstructBlackRookFromChar) {
  const Piece piece('r');

  EXPECT_EQ(piece.type(), Piece::ROOK);
  EXPECT_TRUE(piece.is_rook());
  EXPECT_TRUE(piece.is_slider());
  EXPECT_TRUE(piece.is_black());
  EXPECT_EQ(piece.to_char(), 'r');
}

/**
 * @test Verifies Black queen constructed from 'q'.
 */
TEST(PieceTest, ConstructBlackQueenFromChar) {
  const Piece piece('q');

  EXPECT_EQ(piece.type(), Piece::QUEEN);
  EXPECT_TRUE(piece.is_queen());
  EXPECT_TRUE(piece.is_slider());
  EXPECT_TRUE(piece.is_black());
  EXPECT_EQ(piece.to_char(), 'q');
}

/**
 * @test Verifies Black king constructed from 'k'.
 */
TEST(PieceTest, ConstructBlackKingFromChar) {
  const Piece piece('k');

  EXPECT_EQ(piece.type(), Piece::KING);
  EXPECT_TRUE(piece.is_king());
  EXPECT_FALSE(piece.is_slider());
  EXPECT_TRUE(piece.is_black());
  EXPECT_EQ(piece.to_char(), 'k');
}

/**
 * @test Verifies invalid character throws exception.
 */
TEST(PieceTest, InvalidCharThrowsException) {
  EXPECT_THROW(Piece('X'), std::invalid_argument);
  EXPECT_THROW(Piece('5'), std::invalid_argument);
  EXPECT_THROW(Piece(' '), std::invalid_argument);
  EXPECT_THROW(Piece('@'), std::invalid_argument);
}

/**
 * @test Verifies constructing from Type and Color sets correct properties.
 */
TEST(PieceTest, TypeColorConstructorSetsCorrectProperties) {
  const Piece white_queen(Piece::QUEEN, Color::WHITE);

  EXPECT_EQ(white_queen.type(), Piece::QUEEN);
  EXPECT_EQ(white_queen.color(), Color::WHITE);
  EXPECT_TRUE(white_queen.is_white());
  EXPECT_FALSE(white_queen.is_black());
}

TEST(PieceTest, FitsInOneByte) { EXPECT_EQ(sizeof(Piece), 1U); }

TEST(PieceTest, EveryTypeAndColorRoundTrips) {
  for (const Piece::Type type : Piece::ALL_TYPES) {
    for (const Color color : ALL_COLORS) {
      const Piece piece(type, color);

      EXPECT_EQ(piece.type(), type);
      EXPECT_EQ(piece.color(), color);
      EXPECT_TRUE(piece.is_valid());
    }
  }
}

TEST(PieceTest, NoPieceKeepsNoTypeAndNoColor) {
  EXPECT_EQ(pieces::NO_PIECE.type(), Piece::NO_TYPE);
  EXPECT_EQ(pieces::NO_PIECE.color(), Color::NO_COLOR);
  EXPECT_FALSE(pieces::NO_PIECE.is_valid());
  EXPECT_EQ(Piece(Piece::NO_TYPE, Color::NO_COLOR), pieces::NO_PIECE);
}

TEST(PieceDeathTest, RealTypeWithoutColorAsserts) {
  EXPECT_ASSERTION_FAILURE(std::ignore = Piece(Piece::QUEEN, Color::NO_COLOR), "Assertion.*type == NO_TYPE");
}

TEST(PieceDeathTest, RealColorWithoutTypeAsserts) {
  EXPECT_ASSERTION_FAILURE(std::ignore = Piece(Piece::NO_TYPE, Color::WHITE), "Assertion.*type == NO_TYPE");
}

}  // namespace bitbishop::testing