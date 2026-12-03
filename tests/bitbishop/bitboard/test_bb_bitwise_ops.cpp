#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

/**
 * @test Bitwise OR operator.
 * @brief Combines two bitboards, keeping all occupied squares.
 */
TEST(BitboardTest, OrOperatorCombinesBitboards) {
  Bitboard lhs;
  Bitboard rhs;
  lhs.set(Square::A1);
  rhs.set(Square::H8);

  const Bitboard result = lhs | rhs;
  EXPECT_TRUE(result.test(Square::A1));
  EXPECT_TRUE(result.test(Square::H8));
  EXPECT_FALSE(result.test(Square::E4));
}

/**
 * @test Bitwise AND operator.
 * @brief Returns the intersection of two bitboards (only common bits set).
 */
TEST(BitboardTest, AndOperatorFindsIntersection) {
  Bitboard lhs;
  Bitboard rhs;
  lhs.set(Square::E2);
  lhs.set(Square::E4);
  rhs.set(Square::E2);
  rhs.set(Square::D2);

  const Bitboard result = lhs & rhs;
  EXPECT_TRUE(result.test(Square::E2));
  EXPECT_FALSE(result.test(Square::E4));
  EXPECT_FALSE(result.test(Square::D2));
}

/**
 * @test Exclusive bitwise (X)OR operator.
 * @brief Returns the bitboard with common bits set to zero.
 */
TEST(BitboardTest, ExlusiveOrOperatorDeletesCommonBits) {
  Bitboard lhs;
  Bitboard rhs;
  lhs.set(Square::E2);
  lhs.set(Square::E4);
  rhs.set(Square::E2);
  rhs.set(Square::D2);

  const Bitboard result = lhs ^ rhs;

  EXPECT_FALSE(result.test(Square::E2));
  EXPECT_TRUE(result.test(Square::E4));
  EXPECT_TRUE(result.test(Square::D2));
}

/**
 * @test Compound OR operator.
 * @brief Ensures |= adds squares.
 */
TEST(BitboardTest, CompoundOr) {
  Bitboard lhs;
  Bitboard rhs;
  lhs.set(Square::A1);
  rhs.set(Square::B2);

  lhs |= rhs;
  EXPECT_TRUE(lhs.test(Square::A1));
  EXPECT_TRUE(lhs.test(Square::B2));
}

/**
 * @test Compound AND operator.
 * @brief Ensures &= keeps only intersections.
 */
TEST(BitboardTest, CompoundAnd) {
  Bitboard lhs;
  Bitboard rhs;
  lhs.set(Square::A1);
  lhs.set(Square::B2);
  rhs.set(Square::A1);
  lhs &= rhs;

  EXPECT_TRUE(lhs.test(Square::A1));
  EXPECT_FALSE(lhs.test(Square::B2));
}

/**
 * @test Compound XOR.
 * @brief Ensures ^= removes common set bits.
 */
TEST(BitboardTest, CompoundXOr) {
  Bitboard lhs;
  lhs.set(Square::A1);
  lhs.set(Square::B3);

  Bitboard rhs;
  rhs.set(Square::A1);
  rhs ^= lhs;

  EXPECT_FALSE(rhs.test(Square::A1));
  EXPECT_TRUE(rhs.test(Square::B3));
}

/**
 * @test Bitwise NOT operator.
 * @brief Inverts all bits: occupied squares become empty and vice versa.
 */
TEST(BitboardTest, NotOperatorInvertsBits) {
  Bitboard lhs;
  lhs.set(Square::A1);
  const Bitboard rhs = ~lhs;
  EXPECT_FALSE(rhs.test(Square::A1));
  EXPECT_TRUE(rhs.test(Square::B1));  // square that wasn’t set
}

}  // namespace bitbishop::testing