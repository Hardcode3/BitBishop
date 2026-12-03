#include <gtest/gtest.h>

#include <bitbishop/attacks/rook_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace attacks;
/**
 * @test rook_east_attacks() with no blockers
 * @brief Verifies that rook_east_attacks returns all squares to the east when unobstructed.
 */
TEST(RookMoveGeneratorTest, EastRayNoBlockers) {
  const Bitboard occupied;
  const Square from = squares::A4;  // Left side of board, rank 4
  const Bitboard result = rook_east_attacks(from, occupied);

  // Should include: B4, C4, D4, E4, F4, G4, H4
  EXPECT_TRUE(result.test(Square::B4));
  EXPECT_TRUE(result.test(Square::C4));
  EXPECT_TRUE(result.test(Square::D4));
  EXPECT_TRUE(result.test(Square::E4));
  EXPECT_TRUE(result.test(Square::F4));
  EXPECT_TRUE(result.test(Square::G4));
  EXPECT_TRUE(result.test(Square::H4));
  EXPECT_EQ(result.count(), 7);
}

/**
 * @test rook_east_attacks() with a blocker
 * @brief Verifies that rook_east_attacks stops at the first blocker (inclusive).
 */
TEST(RookMoveGeneratorTest, EastRayWithBlocker) {
  Bitboard occupied;
  occupied.set(Square::E4);  // Blocker at E4
  const Square from = squares::A4;
  const Bitboard result = rook_east_attacks(from, occupied);

  // Should include: B4, C4, D4, E4 (blocker), but not F4, G4, H4
  EXPECT_TRUE(result.test(Square::B4));
  EXPECT_TRUE(result.test(Square::C4));
  EXPECT_TRUE(result.test(Square::D4));
  EXPECT_TRUE(result.test(Square::E4));  // Blocker is included
  EXPECT_FALSE(result.test(Square::F4));
  EXPECT_FALSE(result.test(Square::G4));
  EXPECT_FALSE(result.test(Square::H4));
  EXPECT_EQ(result.count(), 4);
}

/**
 * @test rook_east_attacks() with immediate blocker
 * @brief Verifies that rook_east_attacks handles a blocker on the first square.
 */
TEST(RookMoveGeneratorTest, EastRayWithImmediateBlocker) {
  Bitboard occupied;
  occupied.set(Square::B4);  // Immediate blocker
  const Square from = squares::A4;
  const Bitboard result = rook_east_attacks(from, occupied);

  // Should only include B4
  EXPECT_TRUE(result.test(Square::B4));
  EXPECT_FALSE(result.test(Square::C4));
  EXPECT_EQ(result.count(), 1);
}

/**
 * @test rook_east_attacks() with multiple blockers
 * @brief Verifies that rook_east_attacks stops at the FIRST blocker, not subsequent ones.
 */
TEST(RookMoveGeneratorTest, EastRayStopAtFirstBlockerOnly) {
  Bitboard occupied;
  occupied.set(Square::D4);  // First blocker
  occupied.set(Square::G4);  // Second blocker (should be ignored)
  const Square from = squares::A4;
  const Bitboard result = rook_east_attacks(from, occupied);

  // Should include: B4, C4, D4 (first blocker), but not E4, F4, G4, H4
  EXPECT_TRUE(result.test(Square::B4));
  EXPECT_TRUE(result.test(Square::C4));
  EXPECT_TRUE(result.test(Square::D4));
  EXPECT_FALSE(result.test(Square::E4));
  EXPECT_FALSE(result.test(Square::F4));
  EXPECT_FALSE(result.test(Square::G4));
  EXPECT_EQ(result.count(), 3);
}

/**
 * @test rook_east_attacks() from H-file edge squares
 * @brief Verifies that rook_east_attacks returns empty bitboard when starting from the east edge
 *        where no moves are possible in that direction.
 */
TEST(RookMoveGeneratorTest, EastRayFromHFileEdgeSquares) {
  const Bitboard occupied;

  // East from H1 (rightmost column, rank 1) - no squares available
  Bitboard east_result = rook_east_attacks(squares::H1, occupied);
  EXPECT_EQ(east_result.count(), 0);

  // East from H8 (rightmost column, rank 8) - no squares available
  east_result = rook_east_attacks(squares::H8, occupied);
  EXPECT_EQ(east_result.count(), 0);
}

/**
 * @test rook_east_attacks() from H-file with different ranks
 * @brief Verifies that rook_east_attacks returns empty bitboard from any H-file square.
 */
TEST(RookMoveGeneratorTest, EastRayFromHFileDifferentRanks) {
  const Bitboard occupied;

  // East from H4 (rightmost column, rank 4) - no squares available
  Bitboard east_result = rook_east_attacks(squares::H4, occupied);
  EXPECT_EQ(east_result.count(), 0);

  // East from H5 (rightmost column, rank 5) - no squares available
  east_result = rook_east_attacks(squares::H5, occupied);
  EXPECT_EQ(east_result.count(), 0);
}

/**
 * @test rook_east_attacks() from center board positions
 * @brief Verifies that rook_east_attacks correctly handles starting positions in the middle of the board.
 */
TEST(RookMoveGeneratorTest, EastRayFromCenterPositions) {
  const Bitboard occupied;

  // From D4 (middle of board)
  Bitboard result = rook_east_attacks(squares::D4, occupied);
  EXPECT_TRUE(result.test(Square::E4));
  EXPECT_TRUE(result.test(Square::F4));
  EXPECT_TRUE(result.test(Square::G4));
  EXPECT_TRUE(result.test(Square::H4));
  EXPECT_EQ(result.count(), 4);

  // From C5 (also middle of board)
  result = rook_east_attacks(squares::C5, occupied);
  EXPECT_TRUE(result.test(Square::D5));
  EXPECT_TRUE(result.test(Square::E5));
  EXPECT_TRUE(result.test(Square::F5));
  EXPECT_TRUE(result.test(Square::G5));
  EXPECT_TRUE(result.test(Square::H5));
  EXPECT_EQ(result.count(), 5);
}

/**
 * @test rook_east_attacks() from near-edge positions
 * @brief Verifies that rook_east_attacks correctly handles starting positions near the eastern edge.
 */
TEST(RookMoveGeneratorTest, EastRayFromNearEdgePositions) {
  const Bitboard occupied;

  // From G1 (one square from edge)
  Bitboard result = rook_east_attacks(squares::G1, occupied);
  EXPECT_TRUE(result.test(Square::H1));
  EXPECT_EQ(result.count(), 1);

  // From F3 (two squares from edge)
  result = rook_east_attacks(squares::F3, occupied);
  EXPECT_TRUE(result.test(Square::G3));
  EXPECT_TRUE(result.test(Square::H3));
  EXPECT_EQ(result.count(), 2);
}

}  // namespace bitbishop::testing