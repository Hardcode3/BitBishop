#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/helpers/moves.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace movegen;
using namespace squares;
using namespace pieces;

TEST(GenerateLegalCaptureMovesTest, StartingPositionHasNoCaptures) {
  Board board = Board::StartingPosition();

  BoardState state = board.get_state();
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  MoveList moves;
  generate_legal_capture_moves(moves, board);

  EXPECT_TRUE(moves.empty());
}

TEST(GenerateLegalCaptureMovesTest, ExcludesQuietMovesAndCastling) {
  const Board board("r3k2r/8/8/8/r7/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  generate_legal_capture_moves(moves, board);

  EXPECT_GT(moves.size(), 0);
  EXPECT_TRUE(contains_move(moves, Move::make_capture(A1, A4)));
  EXPECT_TRUE(contains_move(moves, Move::make_capture(H1, H8)));

  EXPECT_FALSE(contains_move(moves, Move::make_castling(E1, G1)));
  EXPECT_FALSE(contains_move(moves, Move::make_castling(E1, C1)));
  EXPECT_FALSE(contains_move(moves, Move::make_quiet(A1, A2)));

  for (const Move& move : moves) {
    EXPECT_TRUE(move.is_capture());
  }
}

TEST(GenerateLegalCaptureMovesTest, IncludesEnPassantCapture) {
  const Board board("rnbqkbnr/pppp1ppp/8/3Pp3/8/8/PPP1PPPP/RNBQKBNR w KQkq e6 0 1");

  MoveList moves;
  generate_legal_capture_moves(moves, board);

  EXPECT_TRUE(contains_move(moves, Move::make_en_passant(D5, E6)));
  EXPECT_EQ(count_en_passant(moves), 1);
  for (const Move& move : moves) {
    EXPECT_TRUE(move.is_capture());
  }
}

TEST(GenerateLegalCaptureMovesTest, IncludesCapturePromotionsOnly) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(A8, BLACK_KING);
  board.set_piece(G7, WHITE_PAWN);
  board.set_piece(H8, BLACK_ROOK);

  BoardState state = board.get_state();
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  MoveList moves;
  generate_legal_capture_moves(moves, board);

  EXPECT_EQ(moves.size(), 4);
  EXPECT_TRUE(contains_move(moves, Move::make_promotion_capture(G7, H8, Piece::QUEEN)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion_capture(G7, H8, Piece::ROOK)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion_capture(G7, H8, Piece::BISHOP)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion_capture(G7, H8, Piece::KNIGHT)));

  EXPECT_FALSE(contains_move(moves, Move::make_promotion(G7, G8, Piece::QUEEN)));
  EXPECT_FALSE(contains_move(moves, Move::make_promotion(G7, G8, Piece::ROOK)));
  EXPECT_FALSE(contains_move(moves, Move::make_promotion(G7, G8, Piece::BISHOP)));
  EXPECT_FALSE(contains_move(moves, Move::make_promotion(G7, G8, Piece::KNIGHT)));
}

TEST(GenerateLegalCaptureMovesTest, InCheckOnlyLegalCaptureResponses) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(B5, WHITE_BISHOP);
  board.set_piece(E8, BLACK_ROOK);
  board.set_piece(H8, BLACK_KING);
  board.set_piece(A6, BLACK_PAWN);

  BoardState state = board.get_state();
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  MoveList moves;
  generate_legal_capture_moves(moves, board);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, Move::make_capture(B5, E8)));
  EXPECT_FALSE(contains_move(moves, Move::make_capture(B5, A6)));
}

TEST(GenerateLegalCaptureMovesTest, MoveListIsAppendedNotCleared) {
  const Board board = Board::StartingPosition();
  MoveList moves;
  moves.push_back(Move::make_quiet(A1, A2));

  generate_legal_capture_moves(moves, board);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(A1, A2)));
}

}  // namespace bitbishop::testing