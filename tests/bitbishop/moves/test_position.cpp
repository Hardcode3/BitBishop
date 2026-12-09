#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/helpers/repetition.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/moves/position.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace moves;
using namespace squares;
using namespace pieces;

TEST(PositionTest, ApplyMoveUpdatesBoard) {
  Board board = Board::Empty();
  board.set_piece(E2, WHITE_PAWN);

  Position pos(board);

  const Move move = Move::make_double_pawn_push(E2, E4);

  pos.apply_move(move);

  // The pawn should now be on E4
  EXPECT_EQ(pos.get_board().get_piece(E4), WHITE_PAWN);

  // The original square should be empty
  EXPECT_FALSE(pos.get_board().get_piece(E2).is_valid());
}

TEST(PositionTest, ApplyMovesKeepsFenCountersInSync) {
  Board board = Board::StartingPosition();
  Position pos(board);

  pos.apply_move(Move::make_double_pawn_push(E2, E4));
  EXPECT_EQ(pos.get_board().get_fen(), "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");

  pos.apply_move(Move::make_double_pawn_push(E7, E5));
  EXPECT_EQ(pos.get_board().get_fen(), "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2");

  pos.apply_move(Move::make_quiet(G1, F3));
  EXPECT_EQ(pos.get_board().get_fen(), "rnbqkbnr/pppp1ppp/8/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2");
}

TEST(PositionTest, IsInCheckDetectsAttackedKingOfTheSideToMove) {
  Board board("4k3/8/8/8/8/8/8/4K2r w - - 0 1");
  const Position pos(board);

  EXPECT_TRUE(pos.is_in_check());
}

TEST(PositionTest, IsInCheckIsFalseWhenOnlyTheOpponentIsInCheck) {
  // The black king is attacked by the rook, but it is White's turn.
  Board board("4k3/8/8/8/8/8/8/K3R3 w - - 0 1");
  const Position pos(board);

  EXPECT_FALSE(pos.is_in_check());
}

TEST(PositionTest, IsInCheckIsFalseInTheStartingPosition) {
  Board board = Board::StartingPosition();
  const Position pos(board);

  EXPECT_FALSE(pos.is_in_check());
}

TEST(PositionTest, IsInCheckIsFalseWithoutKing) {
  Board board("4k3/8/8/8/8/8/8/7r w - - 0 1");
  const Position pos(board);

  EXPECT_FALSE(pos.is_in_check());
}

TEST(PositionTest, RevertMoveRestoresBoard) {
  Board board = Board::Empty();
  board.set_piece(E2, WHITE_PAWN);

  Position pos(board);

  const Move move = Move::make_double_pawn_push(E2, E4);

  pos.apply_move(move);

  // Apply move changed board
  EXPECT_EQ(pos.get_board().get_piece(E4), WHITE_PAWN);
  EXPECT_FALSE(pos.get_board().get_piece(E2).is_valid());

  pos.revert_move();

  // Revert should restore original board
  EXPECT_EQ(pos.get_board().get_piece(E2), WHITE_PAWN);
  EXPECT_FALSE(pos.get_board().get_piece(E4).is_valid());
}

TEST(PositionTest, RevertMoveWithoutMoveDoesNothing) {
  Board board = Board::StartingPosition();
  Position pos(board);

  pos.revert_move();

  EXPECT_EQ(board, Board::StartingPosition());
  EXPECT_FALSE(pos.can_unmake());
  EXPECT_EQ(pos.repetition_count(), 1);
}

TEST(PositionTest, CanUnmakeReflectsMoveHistory) {
  Board board = Board::Empty();
  board.set_piece(E2, WHITE_PAWN);

  Position pos(board);

  // No moves yet
  EXPECT_FALSE(pos.can_unmake());

  const Move move = Move::make_double_pawn_push(E2, E4);
  pos.apply_move(move);

  // After one move, can_unmake should be true
  EXPECT_TRUE(pos.can_unmake());

  pos.revert_move();

  // After revert, history is empty
  EXPECT_FALSE(pos.can_unmake());
}

TEST(PositionTest, RepetitionCountDetectsThreefoldAndFivefold) {
  Board board = Board::StartingPosition();
  Position pos(board);

  EXPECT_EQ(pos.repetition_count(), 1);

  apply_knight_repetition_cycle(pos);
  EXPECT_EQ(pos.repetition_count(), 2);
  EXPECT_FALSE(pos.is_threefold_repetition());

  apply_knight_repetition_cycle(pos);
  EXPECT_EQ(pos.repetition_count(), 3);
  EXPECT_TRUE(pos.is_threefold_repetition());
  EXPECT_FALSE(pos.is_fivefold_repetition());

  apply_knight_repetition_cycle(pos);
  EXPECT_EQ(pos.repetition_count(), 4);
  EXPECT_TRUE(pos.is_threefold_repetition());
  EXPECT_FALSE(pos.is_fivefold_repetition());

  apply_knight_repetition_cycle(pos);
  EXPECT_EQ(pos.repetition_count(), 5);
  EXPECT_TRUE(pos.is_fivefold_repetition());
}

TEST(PositionTest, RepetitionCountRollsBackOnRevert) {
  Board board = Board::StartingPosition();
  Position pos(board);

  apply_knight_repetition_cycle(pos);
  apply_knight_repetition_cycle(pos);
  EXPECT_EQ(pos.repetition_count(), 3);
  EXPECT_TRUE(pos.is_threefold_repetition());

  for (int i = 0; i < 4; ++i) {
    pos.revert_move();
  }

  EXPECT_EQ(pos.repetition_count(), 2);
  EXPECT_FALSE(pos.is_threefold_repetition());
}

// The position holds a reference to a board it does not own: reverting a move of a board modified behind its back
// is caught by an assertion, as the board no longer matches the history of the position.

TEST(PositionDeathTest, RevertMoveAssertsWhenBoardWasModifiedAfterTheMove) {
  Board board = Board::StartingPosition();
  Position pos(board);
  pos.apply_move(Move::make_double_pawn_push(E2, E4));

  board.remove_piece(A2);

  EXPECT_ASSERTION_FAILURE(pos.revert_move(), "Assertion.*get_zobrist_hash");
}

TEST(PositionDeathTest, RevertMoveAssertsWhenBoardWasModifiedBeforeTheMove) {
  Board board = Board::StartingPosition();
  Position pos(board);

  board.remove_piece(A2);  // reset() would re-sync the position with the board
  pos.apply_move(Move::make_double_pawn_push(E2, E4));

  EXPECT_ASSERTION_FAILURE(pos.revert_move(), "Assertion.*get_zobrist_hash");
}

}  // namespace bitbishop::testing