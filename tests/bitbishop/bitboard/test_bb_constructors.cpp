#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

/**
 * @test Verify default constructor.
 * @brief Ensures a new Bitboard starts empty (all bits = 0).
 */
TEST(BitboardTest, DefaultConstructorInitializesToZero) {
  const Bitboard bb;
  EXPECT_EQ(bb.value(), 0ULL);
}

/**
 * @test Construct from a raw 64-bit value.
 * @brief Confirms the stored value matches the given constant.
 */
TEST(BitboardTest, ConstructorFromValue) {
  const Bitboard bb(0xF0F0F0F0F0F0F0F0ULL);
  EXPECT_EQ(bb.value(), 0xF0F0F0F0F0F0F0F0ULL);
}

/**
 * @test Copy constructor with modified bitboards.
 * @brief Verifies that the copy is independent from the original.
 */
TEST(BitboardTest, CopyConstructor) {
  Bitboard bb;
  bb.set(Square::E4);
  bb.set(Square::D4);
  Bitboard copy(bb);
  EXPECT_EQ(bb, copy);
  copy.set(Square::F4);
  EXPECT_NE(bb, copy);
  EXPECT_TRUE(bb.test(Square::E4));
  EXPECT_FALSE(bb.test(Square::F4));
  EXPECT_TRUE(copy.test(Square::F4));
}

/**
 * @test Copy constructor with an empty bitboard.
 * @brief Confirms the copy matches the original empty state.
 */
TEST(BitboardTest, CopyConstructorEmptyBitboard) {
  const Bitboard bb;
  const Bitboard copy(bb);
  EXPECT_EQ(bb, copy);
}

/**
 * @test Copy constructor with a full bitboard.
 * @brief Confirms the copy matches the original with all squares set.
 */
TEST(BitboardTest, CopyConstructorFullBitboard) {
  Bitboard bb;
  for (int i = 0; i < BOARD_SIZE; ++i) {
    bb.set(static_cast<Square>(i));
  }
  const Bitboard copy(bb);
  EXPECT_EQ(bb, copy);
}

/**
 * @test Copy constructor is constexpr.
 * @brief Verifies that the copy constructor can be evaluated at compile time.
 */
TEST(BitboardTest, CopyConstructorIsConstexpr) {
  CX_CONST Bitboard bb(0x00000000000000FFULL);
  CX_CONST Bitboard copy(bb);
  VALIDATE_CX(copy.value() == 0x00000000000000FFULL);
  EXPECT_EQ(copy.value(), 0x00000000000000FFULL);
}

/**
 * @test Static Bitboard::Zeros() constructor.
 * @brief Verifies that the constructor can be evaluated at compile time.
 */
TEST(BitboardTest, ZerosStaticConstructor) {
  CX_CONST Bitboard bb = Bitboard::Zeros();

  VALIDATE_CX(bb.value() == 0ULL);
  EXPECT_EQ(bb.value(), 0ULL);
}

/**
 * @test Static Bitboard::Ones() constructor.
 * @brief Verifies that the constructor can be evaluated at compile time.
 */
TEST(BitboardTest, OnesStaticConstructor) {
  CX_CONST Bitboard bb = Bitboard::Ones();

  VALIDATE_CX(bb.value() == (~0ULL));
  EXPECT_EQ(bb.value(), (~0ULL));
}

/**
 * @test Bitboard(Square) constructor.
 * @brief Verifies that the constructor can be evaluated at compile time.
 */
TEST(BitboardConstructorsTest, SquareConstructorIsConstexpr) {
  CX_CONST Bitboard bb = Bitboard(squares::A4);

  VALIDATE_CX(bb.test(squares::A4) == true);
  EXPECT_TRUE(bb.test(squares::A4));
  EXPECT_EQ(bb.count(), 1);
}

}  // namespace bitbishop::testing