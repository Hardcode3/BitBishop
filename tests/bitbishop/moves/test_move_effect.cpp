#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/moves/move_effect.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace moves;
using namespace squares;
using namespace pieces;

/**
 * @test Place effect factory creates correct effect.
 * @brief Confirms MoveEffect::place() creates effect with correct type and data.
 */
TEST(MoveEffectTest, PlaceEffectFactory) {
  const MoveEffect effect = MoveEffect::place(E4, WHITE_PAWN);

  EXPECT_EQ(effect.type, MoveEffect::Type::Place);
  EXPECT_EQ(effect.square, E4);
  EXPECT_EQ(effect.piece, WHITE_PAWN);
}

/**
 * @test Remove effect factory creates correct effect.
 * @brief Confirms MoveEffect::remove() creates effect with correct type and data.
 */
TEST(MoveEffectTest, RemoveEffectFactory) {
  const MoveEffect effect = MoveEffect::remove(E4, BLACK_KNIGHT);

  EXPECT_EQ(effect.type, MoveEffect::Type::Remove);
  EXPECT_EQ(effect.square, E4);
  EXPECT_EQ(effect.piece, BLACK_KNIGHT);
}

/**
 * @test State change effect factory creates correct effect.
 * @brief Confirms MoveEffect::state_change() creates effect with correct type and states.
 */
TEST(MoveEffectTest, StateChangeEffectFactory) {
  const Board board1 = Board::StartingPosition();
  const Board board2 = Board::Empty();

  const BoardState prev = board1.get_state();
  const BoardState next = board2.get_state();

  const MoveEffect effect = MoveEffect::state_change(prev, next);

  EXPECT_EQ(effect.type, MoveEffect::Type::BoardState);
  EXPECT_EQ(effect.prev_state, prev);
  EXPECT_EQ(effect.next_state, next);
  EXPECT_FALSE(effect.square.is_valid());
  EXPECT_FALSE(effect.piece.is_valid());
}

/**
 * @test Apply place effect adds piece to board.
 * @brief Confirms MoveEffect::apply() places piece on board for Place type.
 */
TEST(MoveEffectTest, ApplyPlaceEffect) {
  Board board = Board::Empty();
  const MoveEffect effect = MoveEffect::place(E4, WHITE_PAWN);

  effect.apply(board);

  EXPECT_EQ(board.get_piece(E4), WHITE_PAWN);
}

/**
 * @test Apply remove effect removes piece from board.
 * @brief Confirms MoveEffect::apply() removes piece from board for Remove type.
 */
TEST(MoveEffectTest, ApplyRemoveEffect) {
  Board board = Board::Empty();
  board.set_piece(E4, BLACK_ROOK);

  const MoveEffect effect = MoveEffect::remove(E4, BLACK_ROOK);
  effect.apply(board);

  EXPECT_FALSE(board.get_piece(E4).is_valid());
}

/**
 * @test Apply state change effect updates board state.
 * @brief Confirms MoveEffect::apply() updates board state for BoardState type.
 */
TEST(MoveEffectTest, ApplyStateChangeEffect) {
  Board board = Board::Empty();
  const Board target = Board::StartingPosition();

  const BoardState prev = board.get_state();
  const BoardState next = target.get_state();

  const MoveEffect effect = MoveEffect::state_change(prev, next);
  effect.apply(board);

  EXPECT_EQ(board.get_state(), next);
}

/**
 * @test Revert place effect removes piece.
 * @brief Confirms MoveEffect::revert() removes placed piece.
 */
TEST(MoveEffectTest, RevertPlaceEffect) {
  Board board = Board::Empty();
  const MoveEffect effect = MoveEffect::place(E4, WHITE_PAWN);

  effect.apply(board);
  EXPECT_EQ(board.get_piece(E4), WHITE_PAWN);

  effect.revert(board);
  EXPECT_FALSE(board.get_piece(E4).is_valid());
}

/**
 * @test Revert remove effect restores piece.
 * @brief Confirms MoveEffect::revert() restores removed piece.
 */
TEST(MoveEffectTest, RevertRemoveEffect) {
  Board board = Board::Empty();
  board.set_piece(E4, BLACK_ROOK);

  const MoveEffect effect = MoveEffect::remove(E4, BLACK_ROOK);

  effect.apply(board);
  EXPECT_FALSE(board.get_piece(E4).is_valid());

  effect.revert(board);
  EXPECT_EQ(board.get_piece(E4), BLACK_ROOK);
}

/**
 * @test Revert state change effect restores previous state.
 * @brief Confirms MoveEffect::revert() restores previous board state.
 */
TEST(MoveEffectTest, RevertStateChangeEffect) {
  Board board = Board::Empty();
  const Board target = Board::StartingPosition();

  const BoardState prev = board.get_state();
  const BoardState next = target.get_state();

  const MoveEffect effect = MoveEffect::state_change(prev, next);

  effect.apply(board);
  EXPECT_EQ(board.get_state(), next);

  effect.revert(board);
  EXPECT_EQ(board.get_state(), prev);
}

/**
 * @test Apply then revert place effect is identity.
 * @brief Confirms apply followed by revert returns board to original state
 *        for place effect.
 */
TEST(MoveEffectTest, ApplyRevertPlaceIsIdentity) {
  Board board = Board::Empty();
  const Board original = board;

  const MoveEffect effect = MoveEffect::place(E4, WHITE_PAWN);

  effect.apply(board);
  effect.revert(board);

  EXPECT_EQ(board, original);
}

/**
 * @test Apply then revert remove effect is identity.
 * @brief Confirms apply followed by revert returns board to original state
 *        for remove effect.
 */
TEST(MoveEffectTest, ApplyRevertRemoveIsIdentity) {
  Board board = Board::Empty();
  board.set_piece(E4, BLACK_ROOK);
  const Board original = board;

  const MoveEffect effect = MoveEffect::remove(E4, BLACK_ROOK);

  effect.apply(board);
  effect.revert(board);

  EXPECT_EQ(board, original);
}

/**
 * @test Apply then revert state change is identity.
 * @brief Confirms apply followed by revert returns board to original state
 *        for state change effect.
 */
TEST(MoveEffectTest, ApplyRevertStateChangeIsIdentity) {
  Board board = Board::Empty();
  const Board target = Board::StartingPosition();

  const BoardState prev = board.get_state();
  const BoardState next = target.get_state();

  const Board original = board;

  const MoveEffect effect = MoveEffect::state_change(prev, next);

  effect.apply(board);
  effect.revert(board);

  EXPECT_EQ(board, original);
}

/**
 * @test Multiple place effects can be applied.
 * @brief Confirms multiple place effects can be applied sequentially.
 */
TEST(MoveEffectTest, MultiplePlaceEffects) {
  Board board = Board::Empty();

  const MoveEffect effect1 = MoveEffect::place(E4, WHITE_PAWN);
  const MoveEffect effect2 = MoveEffect::place(D4, BLACK_PAWN);
  const MoveEffect effect3 = MoveEffect::place(E5, WHITE_KNIGHT);

  effect1.apply(board);
  effect2.apply(board);
  effect3.apply(board);

  EXPECT_EQ(board.get_piece(E4), WHITE_PAWN);
  EXPECT_EQ(board.get_piece(D4), BLACK_PAWN);
  EXPECT_EQ(board.get_piece(E5), WHITE_KNIGHT);
}

/**
 * @test Multiple effects can be reverted in reverse order.
 * @brief Confirms multiple effects can be reverted in LIFO order.
 */
TEST(MoveEffectTest, MultipleEffectsRevertedInReverse) {
  Board board = Board::Empty();
  const Board original = board;

  const MoveEffect effect1 = MoveEffect::place(E4, WHITE_PAWN);
  const MoveEffect effect2 = MoveEffect::place(D4, BLACK_PAWN);
  const MoveEffect effect3 = MoveEffect::place(E5, WHITE_KNIGHT);

  effect1.apply(board);
  effect2.apply(board);
  effect3.apply(board);

  effect3.revert(board);
  effect2.revert(board);
  effect1.revert(board);

  EXPECT_EQ(board, original);
}

/**
 * @test Place effect on occupied square.
 * @brief Confirms place effect overwrites existing piece.
 */
TEST(MoveEffectTest, PlaceEffectOnOccupiedSquare) {
  Board board = Board::Empty();
  board.set_piece(E4, BLACK_PAWN);

  const MoveEffect effect = MoveEffect::place(E4, WHITE_QUEEN);
  effect.apply(board);

  EXPECT_EQ(board.get_piece(E4), WHITE_QUEEN);
}

/**
 * @test Remove effect on empty square.
 * @brief Confirms remove effect on empty square is handled gracefully.
 */
TEST(MoveEffectTest, RemoveEffectOnEmptySquare) {
  Board board = Board::Empty();

  const MoveEffect effect = MoveEffect::remove(E4, BLACK_PAWN);
  effect.apply(board);

  EXPECT_FALSE(board.get_piece(E4).is_valid());
}

/**
 * @test Place different piece types.
 * @brief Confirms place effect works for all piece types.
 */
TEST(MoveEffectTest, PlaceDifferentPieceTypes) {
  Board board = Board::Empty();

  const MoveEffect pawn = MoveEffect::place(A2, WHITE_PAWN);
  const MoveEffect knight = MoveEffect::place(B1, WHITE_KNIGHT);
  const MoveEffect bishop = MoveEffect::place(C1, WHITE_BISHOP);
  const MoveEffect rook = MoveEffect::place(A1, WHITE_ROOK);
  const MoveEffect queen = MoveEffect::place(D1, WHITE_QUEEN);
  const MoveEffect king = MoveEffect::place(E1, WHITE_KING);

  pawn.apply(board);
  knight.apply(board);
  bishop.apply(board);
  rook.apply(board);
  queen.apply(board);
  king.apply(board);

  EXPECT_EQ(board.get_piece(A2), WHITE_PAWN);
  EXPECT_EQ(board.get_piece(B1), WHITE_KNIGHT);
  EXPECT_EQ(board.get_piece(C1), WHITE_BISHOP);
  EXPECT_EQ(board.get_piece(A1), WHITE_ROOK);
  EXPECT_EQ(board.get_piece(D1), WHITE_QUEEN);
  EXPECT_EQ(board.get_piece(E1), WHITE_KING);
}

/**
 * @test Remove different piece types.
 * @brief Confirms remove effect works for all piece types.
 */
TEST(MoveEffectTest, RemoveDifferentPieceTypes) {
  Board board = Board::StartingPosition();

  const MoveEffect pawn = MoveEffect::remove(E2, WHITE_PAWN);
  const MoveEffect knight = MoveEffect::remove(B1, WHITE_KNIGHT);
  const MoveEffect bishop = MoveEffect::remove(C1, WHITE_BISHOP);
  const MoveEffect rook = MoveEffect::remove(A1, WHITE_ROOK);
  const MoveEffect queen = MoveEffect::remove(D1, WHITE_QUEEN);

  pawn.apply(board);
  knight.apply(board);
  bishop.apply(board);
  rook.apply(board);
  queen.apply(board);

  EXPECT_FALSE(board.get_piece(E2).is_valid());
  EXPECT_FALSE(board.get_piece(B1).is_valid());
  EXPECT_FALSE(board.get_piece(C1).is_valid());
  EXPECT_FALSE(board.get_piece(A1).is_valid());
  EXPECT_FALSE(board.get_piece(D1).is_valid());
}

/**
 * @test Place effect on all board squares.
 * @brief Confirms place effect works on corner and edge squares.
 */
TEST(MoveEffectTest, PlaceEffectOnAllBoardSquares) {
  Board board = Board::Empty();

  // Test corners
  const MoveEffect corner1 = MoveEffect::place(A1, WHITE_ROOK);
  const MoveEffect corner2 = MoveEffect::place(H1, WHITE_ROOK);
  const MoveEffect corner3 = MoveEffect::place(A8, BLACK_ROOK);
  const MoveEffect corner4 = MoveEffect::place(H8, BLACK_ROOK);

  corner1.apply(board);
  corner2.apply(board);
  corner3.apply(board);
  corner4.apply(board);

  EXPECT_EQ(board.get_piece(A1), WHITE_ROOK);
  EXPECT_EQ(board.get_piece(H1), WHITE_ROOK);
  EXPECT_EQ(board.get_piece(A8), BLACK_ROOK);
  EXPECT_EQ(board.get_piece(H8), BLACK_ROOK);
}

/**
 * @test Both colors of same piece type.
 * @brief Confirms effects work for both white and black pieces.
 */
TEST(MoveEffectTest, BothColorsOfSamePieceType) {
  Board board = Board::Empty();

  const MoveEffect white_pawn = MoveEffect::place(E4, WHITE_PAWN);
  const MoveEffect black_pawn = MoveEffect::place(E5, BLACK_PAWN);

  white_pawn.apply(board);
  black_pawn.apply(board);

  EXPECT_EQ(board.get_piece(E4), WHITE_PAWN);
  EXPECT_EQ(board.get_piece(E5), BLACK_PAWN);
}

/**
 * @test Revert place effect doesn't affect other pieces.
 * @brief Confirms reverting place effect only affects the specific square.
 */
TEST(MoveEffectTest, RevertPlaceDoesNotAffectOtherPieces) {
  Board board = Board::Empty();
  board.set_piece(D4, WHITE_KNIGHT);
  board.set_piece(F4, WHITE_BISHOP);

  const MoveEffect effect = MoveEffect::place(E4, WHITE_PAWN);

  effect.apply(board);
  effect.revert(board);

  EXPECT_EQ(board.get_piece(D4), WHITE_KNIGHT);
  EXPECT_EQ(board.get_piece(F4), WHITE_BISHOP);
  EXPECT_FALSE(board.get_piece(E4).is_valid());
}

/**
 * @test Revert remove effect doesn't affect other pieces.
 * @brief Confirms reverting remove effect only affects the specific square.
 */
TEST(MoveEffectTest, RevertRemoveDoesNotAffectOtherPieces) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_PAWN);
  board.set_piece(D4, WHITE_KNIGHT);
  board.set_piece(F4, WHITE_BISHOP);

  const MoveEffect effect = MoveEffect::remove(E4, WHITE_PAWN);

  effect.apply(board);
  effect.revert(board);

  EXPECT_EQ(board.get_piece(E4), WHITE_PAWN);
  EXPECT_EQ(board.get_piece(D4), WHITE_KNIGHT);
  EXPECT_EQ(board.get_piece(F4), WHITE_BISHOP);
}

/**
 * @test Effect of an unknown type.
 * @brief Confirms applying or reverting an effect whose type is none of the Type values leaves the board untouched.
 */
TEST(MoveEffectTest, UnknownEffectTypeLeavesBoardUntouched) {
  Board board = Board::StartingPosition();
  MoveEffect effect = MoveEffect::place(E4, WHITE_PAWN);
  // The out-of-range value is the point of this test
  const auto unknown_type = static_cast<MoveEffect::Type>(42);  // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
  effect.type = unknown_type;

  effect.apply(board);
  EXPECT_EQ(board, Board::StartingPosition());

  effect.revert(board);
  EXPECT_EQ(board, Board::StartingPosition());
}

}  // namespace bitbishop::testing