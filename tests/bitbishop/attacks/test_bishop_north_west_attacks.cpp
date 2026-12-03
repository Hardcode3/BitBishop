#include <gtest/gtest.h>

#include <bitbishop/attacks/bishop_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace attacks;
/**
 * @test bishop_north_west_attacks() with no blockers
 * @brief Verifies that bishop_north_west_attacks returns all squares in the NW diagonal when unobstructed.
 */
TEST(BishopMoveGeneratorTest, NorthWestRayNoBlockers) {
  const Bitboard occupied;
  const Square from = squares::H1;  // Bottom-right corner

  const Bitboard result = bishop_north_west_attacks(from, occupied);

  // Should include: G2, F3, E4, D5, C6, B7, A8
  EXPECT_TRUE(result.test(Square::G2));
  EXPECT_TRUE(result.test(Square::F3));
  EXPECT_TRUE(result.test(Square::E4));
  EXPECT_TRUE(result.test(Square::D5));
  EXPECT_TRUE(result.test(Square::C6));
  EXPECT_TRUE(result.test(Square::B7));
  EXPECT_TRUE(result.test(Square::A8));
  EXPECT_EQ(result.count(), 7);
}

/**
 * @test bishop_north_west_attacks() with a blocker
 * @brief Verifies that bishop_north_west_attacks stops at the first blocker (inclusive).
 */
TEST(BishopMoveGeneratorTest, NorthWestRayWithBlocker) {
  Bitboard occupied;
  occupied.set(Square::E4);  // Blocker at E4
  const Square from = squares::H1;

  const Bitboard result = bishop_north_west_attacks(from, occupied);

  // Should include: G2, F3, E4 (blocker), but not D5, C6, B7, A8
  EXPECT_TRUE(result.test(Square::G2));
  EXPECT_TRUE(result.test(Square::F3));
  EXPECT_TRUE(result.test(Square::E4));  // Blocker is included
  EXPECT_FALSE(result.test(Square::D5));
  EXPECT_FALSE(result.test(Square::C6));
  EXPECT_FALSE(result.test(Square::B7));
  EXPECT_FALSE(result.test(Square::A8));
  EXPECT_EQ(result.count(), 3);
}

/**
 * @test bishop_north_west_attacks() with immediate blocker
 * @brief Verifies that bishop_north_west_attacks handles a blocker on the first square.
 */
TEST(BishopMoveGeneratorTest, NorthWestRayWithImmediateBlocker) {
  Bitboard occupied;
  occupied.set(Square::G2);  // Immediate blocker
  const Square from = squares::H1;

  const Bitboard result = bishop_north_west_attacks(from, occupied);

  // Should only include G2
  EXPECT_TRUE(result.test(Square::G2));
  EXPECT_FALSE(result.test(Square::F3));
  EXPECT_EQ(result.count(), 1);
}

/**
 * @test bishop_north_west_attacks() with multiple blockers
 * @brief Verifies that each ray function only stops at the FIRST blocker, not subsequent ones.
 */
TEST(BishopMoveGeneratorTest, NorthWestRayStopAtFirstBlockerOnly) {
  Bitboard occupied;
  occupied.set(Square::F3);  // First blocker
  occupied.set(Square::D5);  // Second blocker (should be ignored)
  const Square from = squares::H1;

  const Bitboard result = bishop_north_west_attacks(from, occupied);

  // Should include: G2, F3 (first blocker), but not E4, D5, C6, B7, A8
  EXPECT_TRUE(result.test(Square::G2));
  EXPECT_TRUE(result.test(Square::F3));
  EXPECT_FALSE(result.test(Square::E4));
  EXPECT_FALSE(result.test(Square::D5));
  EXPECT_EQ(result.count(), 2);
}

/**
 * @test bishop_north_west_attacks() from edge squares
 * @brief Verifies that ray functions return empty bitboards when starting from edge squares
 *        where no moves are possible in that direction.
 */
TEST(BishopMoveGeneratorTest, NorthWestRayFromEdgeSquares) {
  const Bitboard occupied;

  // NW from A8 (top-left corner) - no squares available
  const Bitboard nw_result = bishop_north_west_attacks(squares::A8, occupied);
  EXPECT_EQ(nw_result.count(), 0);
}

}  // namespace bitbishop::testing