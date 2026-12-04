#include <gtest/gtest.h>

#include <bitbishop/color.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/square.hpp>
#include <stdexcept>
#include <utility>

namespace bitbishop::testing {

using namespace squares;

// --- Construction Tests ---

/**
 * @test Construct a Square from raw integer values (0 and 63).
 * @brief Verifies correct mapping to "a1" and "h8".
 */
TEST(SquareTest, ConstructFromIntValid) {
  const Square square1(0);
  const Square square2(63);

  EXPECT_EQ(square1.to_string(), "a1");
  EXPECT_EQ(square2.to_string(), "h8");
}

/**
 * @test Construct a Square from invalid raw integer values.
 * @brief Ensures out-of-range values throw std::invalid_argument.
 */
TEST(SquareTest, ConstructFromIntInvalid) {
  EXPECT_THROW(Square(-1), std::invalid_argument);
  EXPECT_THROW(Square(64), std::invalid_argument);
}

/**
 * @test NO_SQUARE is the index right after H8, and the only square that is not valid.
 * @brief Confirms NO_SQUARE is 64, is what an unchecked index of 64 builds, and is_valid() is false only for it.
 */
TEST(SquareTest, NoSquareIsTheIndexAfterH8AndIsNotValid) {
  VALIDATE_CX(NO_SQUARE.value() == Square::NO_SQUARE);
  VALIDATE_CX(NO_SQUARE.flat_index() == BOARD_SIZE);
  VALIDATE_CX(Square(BOARD_SIZE, std::in_place) == NO_SQUARE);
  VALIDATE_CX(!NO_SQUARE.is_valid());

  for (int index = 0; index < BOARD_SIZE; ++index) {
    EXPECT_TRUE(Square(index).is_valid());
  }
}

/**
 * @test The boolean conversion of a square is is_valid().
 * @brief Confirms a square converts to false only for NO_SQUARE, and to true for A1 although its index is 0.
 */
TEST(SquareTest, BoolConversionIsIsValid) {
  VALIDATE_CX(!static_cast<bool>(NO_SQUARE));
  VALIDATE_CX(static_cast<bool>(A1));

  for (int index = 0; index < BOARD_SIZE; ++index) {
    const Square square(index);
    EXPECT_EQ(static_cast<bool>(square), square.is_valid());
  }
}

/**
 * @test Construct a Square from valid file/rank.
 * @brief Confirms mapping of (4,3) → "e4".
 */
TEST(SquareTest, ConstructFromFileRankValid) {
  const Square sq(4, 3);  // e4
  EXPECT_EQ(sq.file(), 4);
  EXPECT_EQ(sq.rank(), 3);
  EXPECT_EQ(sq.to_string(), "e4");
}

/**
 * @test Construct a Square from invalid file/rank.
 * @brief Ensures out-of-range file or rank throws std::invalid_argument.
 */
TEST(SquareTest, ConstructFromFileRankInvalid) {
  EXPECT_THROW(Square(-1, 0), std::invalid_argument);
  EXPECT_THROW(Square(8, 0), std::invalid_argument);
  EXPECT_THROW(Square(0, -1), std::invalid_argument);
  EXPECT_THROW(Square(0, 8), std::invalid_argument);
}

/**
 * @test Construct a Square from a valid algebraic string.
 * @brief Confirms "e4" maps to (file=4, rank=3).
 */
TEST(SquareTest, ConstructFromStringValid) {
  const Square sq("e4");
  EXPECT_EQ(sq.file(), 4);
  EXPECT_EQ(sq.rank(), 3);
  EXPECT_EQ(sq.to_string(), "e4");
}

/**
 * @test Construct a Square from invalid strings.
 * @brief Ensures malformed input throws std::invalid_argument.
 */
TEST(SquareTest, ConstructFromStringInvalid) {
  EXPECT_THROW(Square("z9"), std::invalid_argument);
  EXPECT_THROW(Square("abc"), std::invalid_argument);
  EXPECT_THROW(Square(""), std::invalid_argument);
}

/**
 * @test Construct a Square from strings with an out-of-range file or rank.
 * @brief Ensures each bound of the file (a to h) and of the rank (1 to 8) is checked.
 */
TEST(SquareTest, ConstructFromStringOutOfRangeFileOrRank) {
  EXPECT_THROW(Square("`1"), std::invalid_argument);  // file before 'a'
  EXPECT_THROW(Square("i1"), std::invalid_argument);  // file after 'h'
  EXPECT_THROW(Square("a0"), std::invalid_argument);  // rank before '1'
  EXPECT_THROW(Square("a9"), std::invalid_argument);  // rank after '8'
}

/**
 * @test Roundtrip conversion check.
 * @brief (file, rank) → string → Square must yield the same Square.
 */
TEST(SquareTest, RoundtripConsistency) {
  for (int f = 0; f < BOARD_WIDTH; ++f) {
    for (int r = 0; r < BOARD_WIDTH; ++r) {
      const Square sq(f, r);
      const std::string text = sq.to_string();
      const Square sq2(text);
      EXPECT_EQ(sq, sq2) << "Mismatch at " << text;
    }
  }
}

/**
 * @test Construct a Square from case-insensitive strings.
 * @brief Ensures "E4" and "e4" produce the same Square.
 */
TEST(SquareTest, ConstructFromStringCaseInsensitive) {
  const Square square1("E4");
  const Square square2("e4");
  EXPECT_EQ(square1, square2);
}

/**
 * @test Construct Squares from boundary strings.
 * @brief Confirms "a1" → (0,0) and "h8" → (7,7).
 */
TEST(SquareTest, ConstructFromStringBounds) {
  const Square square1("a1");
  const Square square2("h8");
  EXPECT_EQ(square1.file(), 0);
  EXPECT_EQ(square1.rank(), 0);
  EXPECT_EQ(square2.file(), 7);
  EXPECT_EQ(square2.rank(), 7);
}

/**
 * @test File/rank coverage.
 * @brief Ensures file() and rank() are consistent with raw enum values.
 */
TEST(SquareTest, FileAndRankCoverage) {
  for (int i = 0; i < BOARD_SIZE; ++i) {
    const Square sq(i);
    EXPECT_EQ(sq.value(), static_cast<Square::Value>(i));
    EXPECT_EQ(sq.file() + (BOARD_WIDTH * sq.rank()), i);
  }
}

// --- Equality ---

/**
 * @test Equality and inequality operators.
 * @brief Confirms correct comparison behavior for Squares.
 */
TEST(SquareTest, EqualityOperators) {
  const Square square1("e4");
  const Square square2(4, 3);
  const Square square3("d5");

  EXPECT_TRUE(square1 == square2);
  EXPECT_FALSE(square1 == square3);
  EXPECT_TRUE(square1 != square3);
}

/**
 * @test Self-equality.
 * @brief Ensures a Square always equals itself.
 */
TEST(SquareTest, EqualitySelf) {
  const Square sq("c6");
  EXPECT_TRUE(sq == sq);
  EXPECT_FALSE(sq != sq);
}

// --- Enum Mapping ---

/**
 * @test Enum value mapping.
 * @brief Confirms Square::A1 → "a1" and Square::H8 → "h8".
 */
TEST(SquareTest, EnumValueMapping) {
  const Square square1(Square::A1);
  const Square square2(Square::H8);

  EXPECT_EQ(square1.to_string(), "a1");
  EXPECT_EQ(square2.to_string(), "h8");
  EXPECT_EQ(square1.file(), 0);
  EXPECT_EQ(square1.rank(), 0);
  EXPECT_EQ(square2.file(), 7);
  EXPECT_EQ(square2.rank(), 7);
}

/**
 * @test Same file detection for vertical alignment.
 * @brief Confirms squares on the same file are detected correctly.
 */
TEST(SquareTest, SameFileVerticalAlignment) {
  EXPECT_TRUE(A1.same_file(A8));
  EXPECT_TRUE(E2.same_file(E7));
  EXPECT_TRUE(H1.same_file(H4));
  EXPECT_TRUE(D5.same_file(D5));
}

/**
 * @test Different file detection.
 * @brief Confirms squares on different files are detected correctly.
 */
TEST(SquareTest, SameFileDifferentFiles) {
  EXPECT_FALSE(A1.same_file(B1));
  EXPECT_FALSE(D4.same_file(E4));
  EXPECT_FALSE(H8.same_file(A8));
}

/**
 * @test Same rank detection for horizontal alignment.
 * @brief Confirms squares on the same rank are detected correctly.
 */
TEST(SquareTest, SameRankHorizontalAlignment) {
  EXPECT_TRUE(A1.same_rank(H1));
  EXPECT_TRUE(B4.same_rank(G4));
  EXPECT_TRUE(C8.same_rank(F8));
  EXPECT_TRUE(D5.same_rank(D5));
}

/**
 * @test Different rank detection.
 * @brief Confirms squares on different ranks are detected correctly.
 */
TEST(SquareTest, SameRankDifferentRanks) {
  EXPECT_FALSE(A1.same_rank(A2));
  EXPECT_FALSE(E4.same_rank(E5));
  EXPECT_FALSE(H1.same_rank(H8));
}

/**
 * @test NE-SW diagonal alignment (file - rank constant).
 * @brief Confirms squares on the same NE-SW diagonal are detected.
 */
TEST(SquareTest, SameNESWDiagonalAlignment) {
  EXPECT_TRUE(A1.same_ne_sw_diag(B2));
  EXPECT_TRUE(A1.same_ne_sw_diag(C3));
  EXPECT_TRUE(A1.same_ne_sw_diag(H8));
  EXPECT_TRUE(H8.same_ne_sw_diag(G7));
  EXPECT_TRUE(D4.same_ne_sw_diag(E5));
  EXPECT_TRUE(D4.same_ne_sw_diag(C3));
  EXPECT_TRUE(E5.same_ne_sw_diag(E5));
}

/**
 * @test NE-SW diagonal non-alignment.
 * @brief Confirms squares not on the same NE-SW diagonal are detected.
 */
TEST(SquareTest, SameNESWDiagonalNonAlignment) {
  EXPECT_FALSE(A1.same_ne_sw_diag(A8));
  EXPECT_FALSE(D4.same_ne_sw_diag(D5));
  EXPECT_FALSE(E4.same_ne_sw_diag(D5));
}

/**
 * @test NW-SE diagonal alignment (file + rank constant).
 * @brief Confirms squares on the same NW-SE diagonal are detected.
 */
TEST(SquareTest, SameNWSEDiagonalAlignment) {
  EXPECT_TRUE(A8.same_nw_se_diag(B7));
  EXPECT_TRUE(A8.same_nw_se_diag(H1));
  EXPECT_TRUE(H1.same_nw_se_diag(G2));
  EXPECT_TRUE(D4.same_nw_se_diag(E3));
  EXPECT_TRUE(D4.same_nw_se_diag(C5));
  EXPECT_TRUE(D4.same_nw_se_diag(B6));
  EXPECT_TRUE(E5.same_nw_se_diag(E5));
}

/**
 * @test NW-SE diagonal non-alignment.
 * @brief Confirms squares not on the same NW-SE diagonal are detected.
 */
TEST(SquareTest, SameNWSEDiagonalNonAlignment) {
  EXPECT_FALSE(A1.same_nw_se_diag(H8));
  EXPECT_FALSE(D4.same_nw_se_diag(D5));
  EXPECT_FALSE(E4.same_nw_se_diag(D3));
}

/**
 * @test General diagonal alignment (any diagonal).
 * @brief Confirms squares on either NE-SW or NW-SE diagonals are detected.
 */
TEST(SquareTest, SameDiagonalAnyAlignment) {
  EXPECT_TRUE(A1.same_diag(H8));
  EXPECT_TRUE(D4.same_diag(E5));
  EXPECT_TRUE(A8.same_diag(H1));
  EXPECT_TRUE(D4.same_diag(C5));
  EXPECT_TRUE(E3.same_diag(B6));
  EXPECT_TRUE(D5.same_diag(D5));
}

/**
 * @test General diagonal non-alignment.
 * @brief Confirms squares on neither diagonal type are detected.
 */
TEST(SquareTest, SameDiagonalNoAlignment) {
  EXPECT_FALSE(A1.same_diag(A8));
  EXPECT_FALSE(A1.same_diag(H1));
  EXPECT_FALSE(D4.same_diag(D5));
  EXPECT_FALSE(E4.same_diag(F6));
}

/**
 * @test Edge case: corner squares on main diagonals.
 * @brief Confirms A1-H8 and A8-H1 diagonal relationships.
 */
TEST(SquareTest, SameDiagonalCornerSquares) {
  EXPECT_TRUE(A1.same_ne_sw_diag(H8));
  EXPECT_TRUE(A8.same_nw_se_diag(H1));
  EXPECT_FALSE(A1.same_ne_sw_diag(H1));
  EXPECT_FALSE(A8.same_ne_sw_diag(H1));
}

/**
 * @test Edge case: single square files and ranks.
 * @brief Confirms edge squares correctly identify alignment.
 */
TEST(SquareTest, SameFileRankEdgeCases) {
  EXPECT_TRUE(A1.same_file(A1));
  EXPECT_TRUE(A1.same_rank(A1));
  EXPECT_TRUE(H8.same_file(H1));
  EXPECT_TRUE(H8.same_rank(A8));
}

TEST(SquareTest, SquareColorMatchesBoardLogic) {
  for (int i = 0; i < BOARD_SIZE; ++i) {
    const Square sq(i);
    const Color expected = ((sq.file() + sq.rank()) % 2 == 0) ? Color::WHITE : Color::BLACK;

    EXPECT_EQ(sq.color(), expected) << "Square " << sq.to_string() << " has wrong color";
  }
}

TEST(SquareTest, VerticalSquaresHaveDifferentColors) {
  for (int i = 0; i < BOARD_SIZE - BOARD_WIDTH; ++i) {
    const Square bottom(i);
    const Square top(i + BOARD_WIDTH);

    EXPECT_FALSE(bottom.same_color(top));
  }
}

TEST(SquareTest, DiagonalSquaresHaveSameColors) {
  for (int i = 0; i < BOARD_SIZE - (BOARD_WIDTH + 1); ++i) {
    if ((i + 1) % BOARD_WIDTH == 0) {
      continue;
    }

    const Square square(i);
    const Square diagonal_neighbour(i + BOARD_WIDTH + 1);

    EXPECT_TRUE(square.same_color(diagonal_neighbour));
  }
}

}  // namespace bitbishop::testing