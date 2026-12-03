#include <gtest/gtest.h>

#include <bitbishop/attacks/bishop_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace attacks;
/**
 * @test bishop_south_west_attacks() with no blockers
 * @brief Verifies that bishop_south_west_attacks returns all squares in the SW diagonal when unobstructed.
 */
TEST(BishopMoveGeneratorTest, SouthWestRayNoBlockers) {
  const Bitboard occupied;
  const Square from = squares::H8;  // Top-right corner

  const Bitboard result = bishop_south_west_attacks(from, occupied);

  // Should include: G7, F6, E5, D4, C3, B2, A1
  EXPECT_TRUE(result.test(Square::G7));
  EXPECT_TRUE(result.test(Square::F6));
  EXPECT_TRUE(result.test(Square::E5));
  EXPECT_TRUE(result.test(Square::D4));
  EXPECT_TRUE(result.test(Square::C3));
  EXPECT_TRUE(result.test(Square::B2));
  EXPECT_TRUE(result.test(Square::A1));
  EXPECT_EQ(result.count(), 7);
}

/**
 * @test bishop_south_west_attacks() with a blocker
 * @brief Verifies that bishop_south_west_attacks stops at the first blocker (inclusive).
 */
TEST(BishopMoveGeneratorTest, SouthWestRayWithBlocker) {
  Bitboard occupied;
  occupied.set(Square::E5);  // Blocker at E5
  const Square from = squares::H8;

  const Bitboard result = bishop_south_west_attacks(from, occupied);

  // Should include: G7, F6, E5 (blocker), but not D4, C3, B2, A1
  EXPECT_TRUE(result.test(Square::G7));
  EXPECT_TRUE(result.test(Square::F6));
  EXPECT_TRUE(result.test(Square::E5));  // Blocker is included
  EXPECT_FALSE(result.test(Square::D4));
  EXPECT_FALSE(result.test(Square::C3));
  EXPECT_FALSE(result.test(Square::B2));
  EXPECT_FALSE(result.test(Square::A1));
  EXPECT_EQ(result.count(), 3);
}

/**
 * @test bishop_south_west_attacks() with immediate blocker
 * @brief Verifies that bishop_south_west_attacks handles a blocker on the first square.
 */
TEST(BishopMoveGeneratorTest, SouthWestRayWithImmediateBlocker) {
  Bitboard occupied;
  occupied.set(Square::G7);  // Immediate blocker
  const Square from = squares::H8;

  const Bitboard result = bishop_south_west_attacks(from, occupied);

  // Should only include G7
  EXPECT_TRUE(result.test(Square::G7));
  EXPECT_FALSE(result.test(Square::F6));
  EXPECT_EQ(result.count(), 1);
}

/**
 * @test bishop_south_west_attacks() with multiple blockers
 * @brief Verifies that each ray function only stops at the FIRST blocker, not subsequent ones.
 */
TEST(BishopMoveGeneratorTest, SouthWestRayStopAtFirstBlockerOnly) {
  Bitboard occupied;
  occupied.set(Square::C6);  // First blocker
  occupied.set(Square::F6);  // Second blocker (should be ignored)
  const Square from = squares::H8;

  const Bitboard result = bishop_south_west_attacks(from, occupied);

  // Should include: G7, F6 (first blocker), but not E5, D4, C3, B2, A1
  EXPECT_TRUE(result.test(Square::G7));
  EXPECT_TRUE(result.test(Square::F6));
  EXPECT_FALSE(result.test(Square::E5));
  EXPECT_FALSE(result.test(Square::D4));
  EXPECT_EQ(result.count(), 2);
}

/**
 * @test bishop_south_west_attacks() from edge squares
 * @brief Verifies that ray functions return empty bitboards when starting from edge squares
 *        where no moves are possible in that direction.
 */
TEST(BishopMoveGeneratorTest, SouthWestRayFromEdgeSquares) {
  const Bitboard occupied;

  // SW from A1 (bottom-left corner) - no squares available
  const Bitboard sw_result = bishop_south_west_attacks(squares::A1, occupied);
  EXPECT_EQ(sw_result.count(), 0);
}

}  // namespace bitbishop::testing