#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

/**
 * @test BoardTest.Unoccupied
 * @brief Validates that unoccupied() returns all unoccupied squares.
 */
TEST(BoardTest, UnoccupiedBoardSquares) {
  const Board board;  // default opening position

  const Bitboard empty = board.unoccupied();

  // Empty squares for the default starting position
  // corresponds to ranks 3, 4, 5, 6
  for (int sq_index = Square::A3; sq_index <= Square::H6; sq_index++) {
    EXPECT_TRUE(empty.test(Square(sq_index)));
  }
}

}  // namespace bitbishop::testing