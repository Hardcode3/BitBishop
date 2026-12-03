#include <gtest/gtest.h>

#include <bitbishop/attacks/bishop_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace attacks;
/**
 * @test bishop_north_east_attacks() with no blockers
 * @brief Verifies that bishop_north_east_attacks returns all squares in the NE diagonal when unobstructed.
 */
TEST(BishopMoveGeneratorTest, NorthEastRayNoBlockers) {
  const Bitboard occupied;
  const Square from = squares::A1;  // Bottom-left corner

  const Bitboard result = bishop_north_east_attacks(from, occupied);

  // Should include: B2, C3, D4, E5, F6, G7, H8
  EXPECT_TRUE(result.test(Square::B2));
  EXPECT_TRUE(result.test(Square::C3));
  EXPECT_TRUE(result.test(Square::D4));
  EXPECT_TRUE(result.test(Square::E5));
  EXPECT_TRUE(result.test(Square::F6));
  EXPECT_TRUE(result.test(Square::G7));
  EXPECT_TRUE(result.test(Square::H8));
  EXPECT_EQ(result.count(), 7);
}

/**
 * @test bishop_north_east_attacks() with a blocker
 * @brief Verifies that bishop_north_east_attacks stops at the first blocker (inclusive).
 */
TEST(BishopMoveGeneratorTest, NorthEastRayWithBlocker) {
  Bitboard occupied;
  occupied.set(Square::D4);  // Blocker at D4
  const Square from = squares::A1;

  const Bitboard result = bishop_north_east_attacks(from, occupied);

  // Should include: B2, C3, D4 (blocker), but not E5, F6, G7, H8
  EXPECT_TRUE(result.test(Square::B2));
  EXPECT_TRUE(result.test(Square::C3));
  EXPECT_TRUE(result.test(Square::D4));  // Blocker is included
  EXPECT_FALSE(result.test(Square::E5));
  EXPECT_FALSE(result.test(Square::F6));
  EXPECT_FALSE(result.test(Square::G7));
  EXPECT_FALSE(result.test(Square::H8));
  EXPECT_EQ(result.count(), 3);
}

/**
 * @test bishop_north_east_attacks() with immediate blocker
 * @brief Verifies that bishop_north_east_attacks handles a blocker on the first square.
 */
TEST(BishopMoveGeneratorTest, NorthEastRayWithImmediateBlocker) {
  Bitboard occupied;
  occupied.set(Square::B2);  // Immediate blocker
  const Square from = squares::A1;

  const Bitboard result = bishop_north_east_attacks(from, occupied);

  // Should only include B2
  EXPECT_TRUE(result.test(Square::B2));
  EXPECT_FALSE(result.test(Square::C3));
  EXPECT_EQ(result.count(), 1);
}

/**
 * @test bishop_north_east_attacks() from center of board
 * @brief Verifies bishop_north_east_attacks works correctly from a central square.
 */
TEST(BishopMoveGeneratorTest, NorthEastRayFromCenter) {
  const Bitboard occupied;
  const Square from = squares::D4;

  const Bitboard result = bishop_north_east_attacks(from, occupied);

  // Should include: E5, F6, G7, H8
  EXPECT_TRUE(result.test(Square::E5));
  EXPECT_TRUE(result.test(Square::F6));
  EXPECT_TRUE(result.test(Square::G7));
  EXPECT_TRUE(result.test(Square::H8));
  EXPECT_EQ(result.count(), 4);
}

/**
 * @test bishop_north_east_attacks() with multiple blockers
 * @brief Verifies that each ray function only stops at the FIRST blocker, not subsequent ones.
 */
TEST(BishopMoveGeneratorTest, NorthEastRayStopAtFirstBlockerOnly) {
  Bitboard occupied;
  occupied.set(Square::C3);  // First blocker
  occupied.set(Square::E5);  // Second blocker (should be ignored)
  const Square from = squares::A1;

  const Bitboard result = bishop_north_east_attacks(from, occupied);

  // Should include: B2, C3 (first blocker), but not D4, E5, F6, G7, H8
  EXPECT_TRUE(result.test(Square::B2));
  EXPECT_TRUE(result.test(Square::C3));
  EXPECT_FALSE(result.test(Square::D4));
  EXPECT_FALSE(result.test(Square::E5));
  EXPECT_EQ(result.count(), 2);
}

/**
 * @test bishop_north_east_attacks() from edge squares
 * @brief Verifies that ray functions return empty bitboards when starting from edge squares
 *        where no moves are possible in that direction.
 */
TEST(BishopMoveGeneratorTest, NorthEastRayFromEdgeSquares) {
  const Bitboard occupied;

  // NE from H8 (top-right corner) - no squares available
  const Bitboard ne_result = bishop_north_east_attacks(squares::H8, occupied);
  EXPECT_EQ(ne_result.count(), 0);
}

}  // namespace bitbishop::testing