#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/helpers/assertions.hpp>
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

/**
 * @test BoardTest.AddPieceOnAnEmptySquareMatchesSetPiece
 * @brief Verifies that add_piece() updates the board exactly as set_piece() does, on an empty square: piece
 * bitboards, mailbox, side occupancy and Zobrist hash.
 */
TEST(BoardTest, AddPieceOnAnEmptySquareMatchesSetPiece) {
  Board added = Board::StartingPosition();
  Board set = Board::StartingPosition();

  added.add_piece(squares::E4, pieces::WHITE_KNIGHT);
  set.set_piece(squares::E4, pieces::WHITE_KNIGHT);

  EXPECT_EQ(added.get_piece(squares::E4), pieces::WHITE_KNIGHT);
  EXPECT_TRUE(added.knights(Color::WHITE).test(squares::E4));
  EXPECT_TRUE(added.white_pieces().test(squares::E4));
  EXPECT_EQ(added.get_zobrist_hash(), set.get_zobrist_hash());
  EXPECT_EQ(added, set);
}

TEST(BoardDeathTest, AddPieceOnAnOccupiedSquareAsserts) {
  Board board = Board::StartingPosition();

  EXPECT_ASSERTION_FAILURE(board.add_piece(squares::E2, pieces::WHITE_QUEEN), "Assertion.*!get_piece.square.");
}

}  // namespace bitbishop::testing
