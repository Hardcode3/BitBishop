#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

/**
 * @test BoardTest.GetBlackPieces
 * @brief Confirms that black_pieces() returns the right squares using the standard fen opening.
 */
TEST(BoardTest, GetBlackPieces) {
  const Board board;  // default opening position

  const Bitboard black_pieces = board.black_pieces();

  // In the default opening position, black pieces are on rank 7 and 8
  for (int sq_index = Square::A7; sq_index <= Square::H8; sq_index++) {
    EXPECT_TRUE(black_pieces.test(Square(sq_index)));
  }
}

}  // namespace bitbishop::testing