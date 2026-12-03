#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/moves/move_effect.hpp>
#include <bitbishop/moves/move_execution.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace moves;
using namespace squares;
using namespace pieces;

TEST(MoveExecutionTest, ApplyPlaceEffect) {
  Board board;
  MoveExecution exec;

  exec.add(MoveEffect::place(E4, WHITE_PAWN));
  exec.apply(board);

  const auto piece = board.get_piece(E4);
  ASSERT_TRUE(piece.is_valid());
  EXPECT_EQ(piece, WHITE_PAWN);

  exec.revert(board);
  EXPECT_FALSE(board.get_piece(E4).is_valid());
}

TEST(MoveExecutionTest, ApplyRemoveEffect) {
  Board board;
  MoveExecution exec;

  // Place a piece manually (outside MoveExecution)
  board.set_piece(E4, WHITE_PAWN);

  exec.add(MoveEffect::remove(E4, WHITE_PAWN));
  exec.apply(board);

  // Board should now have empty square
  EXPECT_FALSE(board.get_piece(E4).is_valid());

  exec.revert(board);

  // Board should restore pawn
  const auto piece = board.get_piece(E4);
  ASSERT_TRUE(piece.is_valid());
  EXPECT_EQ(piece, WHITE_PAWN);
}

TEST(MoveExecutionTest, RevertHappensInReverseOrder) {
  Board board;
  MoveExecution exec;

  exec.add(MoveEffect::place(A1, WHITE_ROOK));
  exec.add(MoveEffect::place(B1, WHITE_KNIGHT));
  exec.add(MoveEffect::place(C1, WHITE_BISHOP));

  exec.apply(board);

  EXPECT_TRUE(board.get_piece(A1).is_valid());
  EXPECT_TRUE(board.get_piece(B1).is_valid());
  EXPECT_TRUE(board.get_piece(C1).is_valid());

  exec.revert(board);

  EXPECT_FALSE(board.get_piece(A1).is_valid());
  EXPECT_FALSE(board.get_piece(B1).is_valid());
  EXPECT_FALSE(board.get_piece(C1).is_valid());
}

TEST(MoveExecutionTest, ApplyAndRevertBoardState) {
  Board board;
  MoveExecution exec;

  const BoardState prev = board.get_state();
  BoardState next = prev;
  next.m_is_white_turn = !prev.m_is_white_turn;

  exec.add(MoveEffect::state_change(prev, next));
  exec.apply(board);

  EXPECT_EQ(board.get_state(), next);

  exec.revert(board);

  EXPECT_EQ(board.get_state(), prev);
}

TEST(MoveExecutionTest, ApplyAndRevertZeroEffects) {
  Board board;
  const MoveExecution exec{};

  const Board copy = board;

  exec.apply(board);
  exec.revert(board);

  EXPECT_EQ(board, copy);
}

TEST(MoveExecutionTest, DoubleApplyDoubleRevertRestoresBoard) {
  Board board;
  const Board original = board;

  MoveExecution exec;
  exec.add(MoveEffect::place(C3, WHITE_BISHOP));

  exec.apply(board);
  exec.apply(board);

  ASSERT_TRUE(board.get_piece(C3).is_valid());

  exec.revert(board);
  exec.revert(board);

  EXPECT_EQ(board, original);
}

}  // namespace bitbishop::testing