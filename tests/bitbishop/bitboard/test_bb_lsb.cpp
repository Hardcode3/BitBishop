#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/square.hpp>
#include <tuple>

namespace bitbishop::testing {

/**
 * @test Bitboard::lsb() on an empty bitboard
 * @brief Ensures lsb() returns squares::NO_SQUARE when called on an empty bitboard.
 */
TEST(BitboardTest, LsbOnEmptyReturnsNoSquare) {
  const Bitboard bb;

  EXPECT_FALSE(bb.lsb().is_valid());
}

/**
 * @test Bitboard::lsb() returns the lowest set bit
 * @brief Confirms lsb() returns the index of the lowest set bit without modifying the bitboard.
 */
TEST(BitboardTest, LsbReturnsLowestBitIndex) {
  Bitboard bb;
  bb.set(Square::C5);  // 34
  bb.set(Square::H2);  // 15
  bb.set(Square::A1);  // 0

  const auto result = bb.lsb();
  ASSERT_TRUE(result.is_valid());
  EXPECT_EQ(result.value(), Square::A1);
}

/**
 * @test Bitboard::lsb() does not modify the bitboard
 * @brief Verifies that calling lsb() does not change the state of the bitboard.
 */
TEST(BitboardTest, LsbDoesNotModifyBitboard) {
  Bitboard bb;
  bb.set(Square::C5);  // 34
  bb.set(Square::H2);  // 15
  bb.set(Square::A1);  // 0

  const auto before = bb.count();
  std::ignore = bb.lsb();
  EXPECT_EQ(bb.count(), before);
}

}  // namespace bitbishop::testing