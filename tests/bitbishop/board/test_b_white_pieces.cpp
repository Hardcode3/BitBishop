#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

/**
 * @test BoardTest.GetWhitePieces
 * @brief Confirms that white_pieces() returns the right squares using the standard fen opening.
 */
TEST(BoardTest, GetWhitePieces) {
  const Board board;  // default opening position

  const Bitboard white_pieces = board.white_pieces();

  // In the default opening position, white pieces are on rank 1 and 2
  for (int sq_index = Square::A1; sq_index <= Square::H2; sq_index++) {
    EXPECT_TRUE(white_pieces.test(Square(sq_index)));
  }
}

}  // namespace bitbishop::testing