#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace squares;
using namespace pieces;

/**
 * @test King square on starting position.
 * @brief Confirms king_square() returns correct squares for a normal starting board.
 */
TEST(BoardKingSquareTest, StartingPosition) {
  const Board board = Board::StartingPosition();

  const auto white_king_sq = board.king_square(Color::WHITE);
  const auto black_king_sq = board.king_square(Color::BLACK);

  ASSERT_TRUE(white_king_sq.is_valid());
  ASSERT_TRUE(black_king_sq.is_valid());

  EXPECT_EQ(white_king_sq, E1);
  EXPECT_EQ(black_king_sq, E8);
}

/**
 * @test King square on empty board.
 * @brief Confirms king_square() returns squares::NO_SQUARE when no kings are present.
 */
TEST(BoardKingSquareTest, EmptyBoard) {
  const Board board = Board::Empty();

  const auto white_king_sq = board.king_square(Color::WHITE);
  const auto black_king_sq = board.king_square(Color::BLACK);

  EXPECT_FALSE(white_king_sq.is_valid());
  EXPECT_FALSE(black_king_sq.is_valid());
}

/**
 * @test King square with only white king present.
 * @brief Confirms king_square() returns squares::NO_SQUARE for missing black king.
 */
TEST(BoardKingSquareTest, OnlyWhiteKing) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);

  const auto white_king_sq = board.king_square(Color::WHITE);
  const auto black_king_sq = board.king_square(Color::BLACK);

  ASSERT_TRUE(white_king_sq.is_valid());
  EXPECT_EQ(white_king_sq, E1);
  EXPECT_FALSE(black_king_sq.is_valid());
}

/**
 * @test King square with only black king present.
 * @brief Confirms king_square() returns squares::NO_SQUARE for missing white king.
 */
TEST(BoardKingSquareTest, OnlyBlackKing) {
  Board board = Board::Empty();
  board.set_piece(E8, BLACK_KING);

  const auto white_king_sq = board.king_square(Color::WHITE);
  const auto black_king_sq = board.king_square(Color::BLACK);

  EXPECT_FALSE(white_king_sq.is_valid());
  ASSERT_TRUE(black_king_sq.is_valid());
  EXPECT_EQ(black_king_sq, E8);
}

/**
 * @test King square after moving the king.
 * @brief Confirms king_square() updates correctly when a king is moved.
 */
TEST(BoardKingSquareTest, KingMoved) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);

  board.move_piece(E1, G1);  // Simulate castling move

  const auto white_king_sq = board.king_square(Color::WHITE);
  EXPECT_TRUE(white_king_sq.is_valid());
  EXPECT_EQ(white_king_sq, G1);
}

}  // namespace bitbishop::testing