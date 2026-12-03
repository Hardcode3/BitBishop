#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/engine/evaluation.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace engine;
using namespace squares;
using namespace pieces;

TEST(MaterialEvaluationTest, WhitesHavePositiveMaterialScore) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_KING);
  board.set_piece(E5, WHITE_PAWN);

  const int score = evaluate_material(board, Color::WHITE);

  EXPECT_GT(score, 0);
}

TEST(MaterialEvaluationTest, BlacksHavePositiveMaterialScore) {
  Board board = Board::Empty();
  board.set_piece(E4, BLACK_KING);
  board.set_piece(E5, BLACK_PAWN);

  const int score = evaluate_material(board, Color::BLACK);

  EXPECT_GT(score, 0);
}

TEST(MaterialEvaluationTest, NoPieceButKingEvaluatesToZero) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_KING);

  const int score = evaluate_material(board, Color::WHITE);

  EXPECT_EQ(score, 0);
}

TEST(MaterialEvaluationTest, NoPieceEvaluatesToZeroMaterial) {
  const Board board = Board::Empty();

  const int score = evaluate_material(board, Color::WHITE);

  EXPECT_EQ(score, 0);
}

TEST(MaterialEvaluationTest, NoPieceButKingAndPawn) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_KING);
  board.set_piece(E5, WHITE_PAWN);

  const int score = evaluate_material(board, Color::WHITE);

  EXPECT_EQ(score, MaterialValue::PAWN);
}

TEST(MaterialEvaluationTest, NoPieceButKingAndKnight) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_KING);
  board.set_piece(E5, WHITE_KNIGHT);

  const int score = evaluate_material(board, Color::WHITE);

  EXPECT_EQ(score, MaterialValue::KNIGHT);
}

TEST(MaterialEvaluationTest, NoPieceButKingAndBishop) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_KING);
  board.set_piece(E5, WHITE_BISHOP);

  const int score = evaluate_material(board, Color::WHITE);

  EXPECT_EQ(score, MaterialValue::BISHOP);
}
TEST(MaterialEvaluationTest, NoPieceButKingAndRook) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_KING);
  board.set_piece(E5, WHITE_ROOK);

  const int score = evaluate_material(board, Color::WHITE);

  EXPECT_EQ(score, MaterialValue::ROOK);
}

TEST(MaterialEvaluationTest, NoPieceButKingAndQueen) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_KING);
  board.set_piece(E5, WHITE_QUEEN);

  const int score = evaluate_material(board, Color::WHITE);

  EXPECT_EQ(score, MaterialValue::QUEEN);
}

TEST(MaterialEvaluationTest, MixedMaterialCorrectlyAccumulates) {
  const Board board("8/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

  const int nb_queens = 1;
  const int nb_rooks = 2;
  const int nb_bishops = 2;
  const int nb_knights = 2;
  const int nb_pawns = 8;

  const int score = evaluate_material(board, Color::WHITE);

  const int expected_score = (nb_queens * MaterialValue::QUEEN) + (nb_rooks * MaterialValue::ROOK) +
                             (nb_bishops * MaterialValue::BISHOP) + (nb_knights * MaterialValue::KNIGHT) +
                             (nb_pawns * MaterialValue::PAWN);

  EXPECT_EQ(score, expected_score);
}

TEST(MaterialEvaluationTest, MixedMaterialColorAreIsolated) {
  const Board board("nbrkqnbr/pppppppp/8/8/8/2KQRBNP/PPPPPPPP/NBRKQNBR b - - 0 1");

  const int score_white = evaluate_material(board, Color::WHITE);
  const int score_black = evaluate_material(board, Color::BLACK);

  EXPECT_GT(score_white, score_black);
}

TEST(MaterialEvaluationTest, SymmetricColorSetupProvidesSameScore) {
  const Board board = Board::StartingPosition();

  const int score_white = evaluate_material(board, Color::WHITE);
  const int score_black = evaluate_material(board, Color::BLACK);

  EXPECT_EQ(score_white, score_black);
}

}  // namespace bitbishop::testing