#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

/**
 * @test Equality and inequality operators.
 * @brief Confirms bitboards compare equal only when they have identical bits.
 */
TEST(BitboardTest, EqualityOperators) {
  Bitboard lhs;
  Bitboard rhs;
  lhs.set(Square::E2);
  rhs.set(Square::E2);

  EXPECT_TRUE(lhs == rhs);
  EXPECT_FALSE(lhs != rhs);

  rhs.set(Square::E4);
  EXPECT_FALSE(lhs == rhs);
  EXPECT_TRUE(lhs != rhs);
}

}  // namespace bitbishop::testing