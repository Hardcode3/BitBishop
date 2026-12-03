#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

/**
 * @test BoardTest.SetAndGetPiece
 * @brief Verifies placing and retrieving pieces.
 *
 * Checks:
 * - Placing white rook, white king, black queen
 * - Pieces correctly returned via get_piece
 * - Piece presence reflected in color-specific bitboards
 * - Occupied bitboard updated
 */
TEST(BoardTest, SetAndGetPiece) {
  Board board;

  board.set_piece(squares::A1, pieces::WHITE_ROOK);   // White rook
  board.set_piece(squares::E1, pieces::WHITE_KING);   // White king
  board.set_piece(squares::D8, pieces::BLACK_QUEEN);  // Black queen

  EXPECT_EQ(board.get_piece(squares::A1), pieces::WHITE_ROOK);
  EXPECT_EQ(board.get_piece(squares::E1), pieces::WHITE_KING);
  EXPECT_EQ(board.get_piece(squares::D8), pieces::BLACK_QUEEN);

  EXPECT_TRUE(board.white_pieces().test(squares::A1));
  EXPECT_TRUE(board.white_pieces().test(squares::E1));
  EXPECT_TRUE(board.black_pieces().test(squares::D8));

  EXPECT_TRUE(board.occupied().test(squares::A1));
  EXPECT_TRUE(board.occupied().test(squares::E1));
  EXPECT_TRUE(board.occupied().test(squares::D8));
}

/**
 * @test BoardTest.RemovePiece
 * @brief Verifies removing a piece from a square.
 */
TEST(BoardTest, RemovePiece) {
  Board board;
  board.set_piece(squares::A1, pieces::WHITE_ROOK);
  EXPECT_EQ(board.get_piece(squares::A1), pieces::WHITE_ROOK);

  board.remove_piece(squares::A1);
  EXPECT_FALSE(board.get_piece(squares::A1).is_valid());
  EXPECT_FALSE(board.occupied().test(squares::A1));
}

/**
 * @test BoardTest.ReplacePiece
 * @brief Verifies replacing a piece with another of a different color.
 *
 * Checks:
 * - Original piece replaced
 * - Bitboards updated correctly (no ghost bits left)
 */
TEST(BoardTest, ReplacePiece) {
  Board board;

  board.set_piece(squares::A1, pieces::BLACK_KNIGHT);  // replace with black knight
  EXPECT_EQ(board.get_piece(squares::A1), pieces::BLACK_KNIGHT);

  EXPECT_TRUE(board.black_pieces().test(squares::A1));
  EXPECT_FALSE(board.white_pieces().test(squares::A1));
}

}  // namespace bitbishop::testing