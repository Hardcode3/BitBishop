#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/moves/move_execution.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <tuple>

namespace bitbishop::testing {

using namespace moves;
using namespace squares;
using namespace pieces;

// The first tests check how MoveExecution applies and reverts a move, on a capture: its steps are not independent, the
// captured knight and the capturing bishop both stand on E5, so applying or reverting them out of order loses a piece.
// The next ones check each kind of move, then the game state, then the assertions that catch a misuse.

namespace {
/// Board with a white bishop on C3 that can capture a black knight on E5, White to move.
Board capture_board() {
  Board board = Board::Empty();
  board.set_piece(C3, WHITE_BISHOP);
  board.set_piece(E5, BLACK_KNIGHT);

  BoardState state = board.get_state();
  state.set_side_to_move(Color::WHITE);  // Board::Empty() has Black to move
  board.set_state(state);

  return board;
}

const Move CAPTURE = Move::make(C3, E5, true);
}  // namespace

TEST(MoveExecutionTest, ApplyPlaysTheMove) {
  Board board = capture_board();
  const MoveExecution exec(board, CAPTURE);

  exec.apply(board);

  EXPECT_FALSE(board.get_piece(C3).is_valid());
  EXPECT_EQ(board.get_piece(E5), WHITE_BISHOP);
  EXPECT_FALSE(board.get_state().is_white_to_move());
}

TEST(MoveExecutionTest, BuildingLeavesTheBoardUntouched) {
  const Board board = capture_board();
  const Board original = board;

  const MoveExecution exec(board, CAPTURE);

  EXPECT_EQ(board, original);
}

TEST(MoveExecutionTest, RevertRestoresTheBoard) {
  Board board = capture_board();
  const Board original = board;
  const MoveExecution exec(board, CAPTURE);

  exec.apply(board);
  exec.revert(board);

  // Reverted in the order of application, the knight would come back on E5 and then be removed with the bishop.
  EXPECT_EQ(board.get_piece(E5), BLACK_KNIGHT);
  EXPECT_EQ(board, original);
}

TEST(MoveExecutionTest, ApplyAfterRevertReplaysTheMove) {
  Board board = capture_board();
  const MoveExecution exec(board, CAPTURE);

  exec.apply(board);
  const Board after_move = board;

  exec.revert(board);
  exec.apply(board);

  EXPECT_EQ(board, after_move);
}

// Halfmove clock and fullmove number of the position before a move: any value but the ones of a new game, so that a
// reset or an increment by the move shows
constexpr int HALFMOVE_CLOCK_BEFORE = 7;
constexpr int FULLMOVE_NUMBER_BEFORE = 10;

TEST(MoveExecutionTest, QuietMove) {
  Board board = Board::Empty();
  board.set_piece(E2, WHITE_PAWN);

  const Move move = Move::make_double_pawn_push(E2, E4);

  const Board before = board;
  const MoveExecution exec(board, move);

  // Apply effects and check board change
  exec.apply(board);

  const auto p_from = board.get_piece(E2);
  const auto p_to = board.get_piece(E4);

  EXPECT_FALSE(p_from.is_valid());
  ASSERT_TRUE(p_to.is_valid());
  EXPECT_EQ(p_to, WHITE_PAWN);

  // Revert and check restoration
  exec.revert(board);
  const auto restored = board.get_piece(E2);
  EXPECT_TRUE(restored.is_valid());
  EXPECT_TRUE(restored == WHITE_PAWN);
  EXPECT_FALSE(board.get_piece(E4).is_valid());
  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, Capture) {
  Board board = Board::Empty();
  board.set_piece(E5, BLACK_KNIGHT);
  board.set_piece(C3, WHITE_BISHOP);

  const Move move = Move::make(C3, E5, true);

  const Board before = board;
  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_FALSE(board.get_piece(C3).is_valid());
  ASSERT_TRUE(board.get_piece(E5).is_valid());
  EXPECT_EQ(board.get_piece(E5), WHITE_BISHOP);

  exec.revert(board);

  EXPECT_TRUE(board.get_piece(C3).is_valid());
  EXPECT_TRUE(board.get_piece(C3) == WHITE_BISHOP);
  EXPECT_TRUE(board.get_piece(E5).is_valid());
  EXPECT_TRUE(board.get_piece(E5) == BLACK_KNIGHT);
  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, EnPassantCapture) {
  Board board = Board::Empty();

  board.set_piece(E5, WHITE_PAWN);
  // Black pawn moved from D7 -> D5 to allow en passant at D6
  board.set_piece(D5, BLACK_PAWN);

  BoardState state = board.get_state();
  state.set_en_passant_square(D6);
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  const Move move = Move::make_en_passant(E5, D6);

  const Board before = board;
  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_FALSE(board.get_piece(E5).is_valid());
  EXPECT_FALSE(board.get_piece(D5).is_valid());  // captured
  ASSERT_TRUE(board.get_piece(D6).is_valid());
  EXPECT_EQ(board.get_piece(D6), WHITE_PAWN);

  exec.revert(board);

  EXPECT_TRUE(board.get_piece(E5).is_valid());
  EXPECT_TRUE(board.get_piece(E5) == WHITE_PAWN);
  EXPECT_TRUE(board.get_piece(D5).is_valid());
  EXPECT_TRUE(board.get_piece(D5) == BLACK_PAWN);
  EXPECT_FALSE(board.get_piece(D6).is_valid());
  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, EnPassantIsResetIfNotUsed) {
  Board board = Board::Empty();

  board.set_piece(E5, WHITE_PAWN);
  // Black pawn moved from D7 -> D5 to allow en passant at D6
  board.set_piece(D5, BLACK_PAWN);
  board.set_piece(G1, WHITE_KNIGHT);

  BoardState state = board.get_state();
  state.set_en_passant_square(D6);
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  const Move move = Move::make(G1, F3);

  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_FALSE(board.get_state().get_en_passant_square().is_valid());

  exec.revert(board);

  EXPECT_TRUE(board.get_state().get_en_passant_square().is_valid());
  EXPECT_EQ(board.get_state().get_en_passant_square(), D6);
}

TEST(MoveExecutionTest, Promotion) {
  Board board = Board::Empty();
  board.set_piece(E7, WHITE_PAWN);

  const Move move = Move::make_promotion(E7, E8, Piece::QUEEN);

  const Board before = board;
  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_FALSE(board.get_piece(E7).is_valid());
  ASSERT_TRUE(board.get_piece(E8).is_valid());
  EXPECT_EQ(board.get_piece(E8), WHITE_QUEEN);

  exec.revert(board);

  EXPECT_TRUE(board.get_piece(E7).is_valid());
  EXPECT_TRUE(board.get_piece(E7) == WHITE_PAWN);
  EXPECT_FALSE(board.get_piece(E8).is_valid());
  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, PromotionWithCapture) {
  Board board = Board::Empty();
  board.set_piece(E7, WHITE_PAWN);
  board.set_piece(F8, BLACK_QUEEN);

  const Move move = Move::make_promotion(E7, F8, Piece::QUEEN, true);

  const Board before = board;
  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_FALSE(board.get_piece(E7).is_valid());
  ASSERT_TRUE(board.get_piece(F8).is_valid());
  EXPECT_EQ(board.get_piece(F8), WHITE_QUEEN);

  exec.revert(board);

  EXPECT_TRUE(board.get_piece(E7).is_valid());
  EXPECT_TRUE(board.get_piece(E7) == WHITE_PAWN);
  EXPECT_TRUE(board.get_piece(F8).is_valid());
  EXPECT_TRUE(board.get_piece(F8) == BLACK_QUEEN);
  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, BlackPromotionPlacesAPieceOfThePawnColor) {
  Board board = Board::Empty();
  board.set_piece(B2, BLACK_PAWN);
  board.set_piece(A1, WHITE_ROOK);

  BoardState state = board.get_state();
  state.set_side_to_move(Color::BLACK);
  board.set_state(state);

  // The move stores the promotion type only: the piece takes the color of the pawn
  const Move move = Move::make_promotion(B2, A1, Piece::KNIGHT, true);

  const Board before = board;
  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_FALSE(board.get_piece(B2).is_valid());
  EXPECT_EQ(board.get_piece(A1), BLACK_KNIGHT);

  exec.revert(board);

  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, WhiteKingsideCastlingMovesTheRook) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(H1, WHITE_ROOK);

  BoardState state = board.get_state();
  state.set_castling_right(CastlingRight::WHITE_KINGSIDE);
  state.set_castling_right(CastlingRight::WHITE_QUEENSIDE);
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  const Move move = Move::make_castling(E1, G1);

  const Board before = board;
  const MoveExecution exec(board, move);

  exec.apply(board);

  // King moved
  EXPECT_EQ(board.get_piece(G1), WHITE_KING);
  EXPECT_FALSE(board.get_piece(E1).is_valid());

  // Rook moved
  EXPECT_EQ(board.get_piece(F1), WHITE_ROOK);
  EXPECT_FALSE(board.get_piece(H1).is_valid());

  exec.revert(board);

  EXPECT_EQ(board.get_piece(E1), WHITE_KING);
  EXPECT_EQ(board.get_piece(H1), WHITE_ROOK);
  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, WhiteQueensideCastlingMovesTheRook) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(A1, WHITE_ROOK);

  BoardState state = board.get_state();
  state.set_castling_right(CastlingRight::WHITE_KINGSIDE);
  state.set_castling_right(CastlingRight::WHITE_QUEENSIDE);
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  const Move move = Move::make_castling(E1, C1);

  const Board before = board;
  const MoveExecution exec(board, move);

  exec.apply(board);

  // King moved
  EXPECT_EQ(board.get_piece(C1), WHITE_KING);
  EXPECT_FALSE(board.get_piece(E1).is_valid());

  // Rook moved
  EXPECT_EQ(board.get_piece(D1), WHITE_ROOK);
  EXPECT_FALSE(board.get_piece(A1).is_valid());

  exec.revert(board);

  EXPECT_EQ(board.get_piece(E1), WHITE_KING);
  EXPECT_EQ(board.get_piece(A1), WHITE_ROOK);
  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, BlackKingsideCastlingMovesTheRook) {
  Board board = Board::Empty();
  board.set_piece(E8, BLACK_KING);
  board.set_piece(H8, BLACK_ROOK);

  BoardState state = board.get_state();
  state.set_castling_right(CastlingRight::BLACK_KINGSIDE);
  state.set_castling_right(CastlingRight::BLACK_QUEENSIDE);
  state.set_side_to_move(Color::BLACK);
  board.set_state(state);

  const Move move = Move::make_castling(E8, G8);

  const Board before = board;
  const MoveExecution exec(board, move);

  exec.apply(board);

  // King moved
  EXPECT_EQ(board.get_piece(G8), BLACK_KING);
  EXPECT_FALSE(board.get_piece(E8).is_valid());

  // Rook moved
  EXPECT_EQ(board.get_piece(F8), BLACK_ROOK);
  EXPECT_FALSE(board.get_piece(H8).is_valid());

  exec.revert(board);

  EXPECT_EQ(board.get_piece(E8), BLACK_KING);
  EXPECT_EQ(board.get_piece(H8), BLACK_ROOK);
  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, BlackQueensideCastlingMovesTheRook) {
  Board board = Board::Empty();
  board.set_piece(E8, BLACK_KING);
  board.set_piece(A8, BLACK_ROOK);

  BoardState state = board.get_state();
  state.set_castling_right(CastlingRight::BLACK_KINGSIDE);
  state.set_castling_right(CastlingRight::BLACK_QUEENSIDE);
  state.set_side_to_move(Color::BLACK);
  board.set_state(state);

  const Move move = Move::make_castling(E8, C8);

  const Board before = board;
  const MoveExecution exec(board, move);

  exec.apply(board);

  // King moved
  EXPECT_EQ(board.get_piece(C8), BLACK_KING);
  EXPECT_FALSE(board.get_piece(E8).is_valid());

  // Rook moved
  EXPECT_EQ(board.get_piece(D8), BLACK_ROOK);
  EXPECT_FALSE(board.get_piece(A8).is_valid());

  exec.revert(board);

  EXPECT_EQ(board.get_piece(E8), BLACK_KING);
  EXPECT_EQ(board.get_piece(A8), BLACK_ROOK);
  EXPECT_EQ(board, before);
}

TEST(MoveExecutionTest, DoublePawnPushSetsEnPassantSquare) {
  Board board = Board::Empty();
  board.set_piece(E2, WHITE_PAWN);

  const Move move = Move::make_double_pawn_push(E2, E4);

  const MoveExecution exec(board, move);

  exec.apply(board);

  const BoardState state = board.get_state();
  ASSERT_TRUE(state.get_en_passant_square().is_valid());
  EXPECT_EQ(state.get_en_passant_square(), E3);

  exec.revert(board);

  EXPECT_TRUE(board.get_piece(E2).is_valid());
  EXPECT_EQ(board.get_piece(E2), WHITE_PAWN);
  EXPECT_FALSE(board.get_state().get_en_passant_square().is_valid());
}

TEST(MoveExecutionTest, KingMoveRevokesCastlingRights) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);

  BoardState state = board.get_state();
  state.set_castling_right(CastlingRight::WHITE_KINGSIDE);
  state.set_castling_right(CastlingRight::WHITE_QUEENSIDE);
  board.set_state(state);

  const Move move = Move::make(E1, E2);

  const MoveExecution exec(board, move);

  exec.apply(board);

  const BoardState final_state = board.get_state();

  EXPECT_TRUE(board.get_piece(E2).is_valid());
  EXPECT_EQ(board.get_piece(E2), WHITE_KING);
  EXPECT_FALSE(board.get_piece(E1).is_valid());
  EXPECT_FALSE(final_state.has_castling_right(CastlingRight::WHITE_KINGSIDE));
  EXPECT_FALSE(final_state.has_castling_right(CastlingRight::WHITE_QUEENSIDE));

  exec.revert(board);

  const BoardState reverted = board.get_state();

  EXPECT_TRUE(board.get_piece(E1).is_valid());
  EXPECT_EQ(board.get_piece(E1), WHITE_KING);
  EXPECT_FALSE(board.get_piece(E2).is_valid());
  EXPECT_TRUE(reverted.has_castling_right(CastlingRight::WHITE_KINGSIDE));
  EXPECT_TRUE(reverted.has_castling_right(CastlingRight::WHITE_QUEENSIDE));
}

TEST(MoveExecutionTest, RookMoveRevokesCastlingRights) {
  Board board = Board::Empty();
  board.set_piece(A1, WHITE_ROOK);

  BoardState state = board.get_state();
  state.set_castling_right(CastlingRight::WHITE_QUEENSIDE);
  board.set_state(state);

  const Move move = Move::make(A1, A2);

  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_TRUE(board.get_piece(A2).is_valid());
  EXPECT_EQ(board.get_piece(A2), WHITE_ROOK);
  EXPECT_FALSE(board.get_piece(A1).is_valid());
  EXPECT_FALSE(board.get_state().has_castling_right(CastlingRight::WHITE_QUEENSIDE));

  exec.revert(board);

  EXPECT_TRUE(board.get_piece(A1).is_valid());
  EXPECT_EQ(board.get_piece(A1), WHITE_ROOK);
  EXPECT_FALSE(board.get_piece(A2).is_valid());
  EXPECT_TRUE(board.get_state().has_castling_right(CastlingRight::WHITE_QUEENSIDE));
}

TEST(MoveExecutionTest, RookCaptureRevokesTheCastlingRightOfThatRook) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(A1, WHITE_ROOK);
  board.set_piece(H1, WHITE_ROOK);
  board.set_piece(B2, BLACK_BISHOP);

  BoardState state = board.get_state();
  state.set_castling_right(CastlingRight::WHITE_KINGSIDE);
  state.set_castling_right(CastlingRight::WHITE_QUEENSIDE);
  state.set_side_to_move(Color::BLACK);
  board.set_state(state);

  const Move move = Move::make(B2, A1, true);
  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_FALSE(board.get_state().has_castling_right(CastlingRight::WHITE_QUEENSIDE));
  EXPECT_TRUE(board.get_state().has_castling_right(CastlingRight::WHITE_KINGSIDE));

  exec.revert(board);

  EXPECT_TRUE(board.get_state().has_castling_right(CastlingRight::WHITE_QUEENSIDE));
  EXPECT_EQ(board.get_piece(A1), WHITE_ROOK);
}

TEST(MoveExecutionTest, HalfMoveClockResetsOnPawnMove) {
  Board board = Board::Empty();
  BoardState state = board.get_state();
  state.set_halfmove_clock(HALFMOVE_CLOCK_BEFORE);
  board.set_state(state);

  board.set_piece(E2, WHITE_PAWN);

  const Move move = Move::make(E2, E3);

  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_EQ(board.get_state().get_halfmove_clock(), 0);
}

TEST(MoveExecutionTest, HalfMoveClockResetsOnCapture) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_ROOK);
  board.set_piece(C4, BLACK_BISHOP);

  BoardState state = board.get_state();
  state.set_halfmove_clock(HALFMOVE_CLOCK_BEFORE);
  board.set_state(state);

  const Move move = Move::make(E4, C4, true);

  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_EQ(board.get_state().get_halfmove_clock(), 0);
}

TEST(MoveExecutionTest, HalfMoveClockResetsOnCaptureWithoutTheCaptureFlag) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_ROOK);
  board.set_piece(C4, BLACK_BISHOP);

  BoardState state = board.get_state();
  state.set_halfmove_clock(HALFMOVE_CLOCK_BEFORE);
  board.set_state(state);

  // As Move::from_uci() builds it: the capture is only known from the board
  const Move move = Move::make(E4, C4, false);

  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_EQ(board.get_piece(C4), WHITE_ROOK);
  EXPECT_EQ(board.get_state().get_halfmove_clock(), 0);
}

TEST(MoveExecutionTest, HalfMoveClockIncrementsOnQuietMove) {
  Board board = Board::Empty();
  board.set_piece(G1, WHITE_KNIGHT);

  BoardState state = board.get_state();
  state.set_halfmove_clock(HALFMOVE_CLOCK_BEFORE);
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  const Move move = Move::make(G1, F3, false);  // quiet knight move

  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_EQ(board.get_state().get_halfmove_clock(), state.get_halfmove_clock() + 1);
}

TEST(MoveExecutionTest, HalfMoveClockIncrementsOverTwoQuietMoves) {
  Board board = Board::Empty();
  board.set_piece(G1, WHITE_KNIGHT);
  board.set_piece(G8, BLACK_KNIGHT);

  BoardState state = board.get_state();
  state.set_halfmove_clock(2);
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  // White quiet move
  const Move wmove = Move::make(G1, F3, false);
  const MoveExecution wexec(board, wmove);
  wexec.apply(board);

  EXPECT_EQ(board.get_state().get_halfmove_clock(), state.get_halfmove_clock() + 1);

  // Black quiet move
  const Move bmove = Move::make(G8, F6, false);
  const MoveExecution bexec(board, bmove);
  bexec.apply(board);

  EXPECT_EQ(board.get_state().get_halfmove_clock(), state.get_halfmove_clock() + 2);
}

TEST(MoveExecutionTest, HalfMoveClockRestoredOnRevert) {
  Board board = Board::Empty();
  board.set_piece(G1, WHITE_KNIGHT);

  BoardState before = board.get_state();
  before.set_halfmove_clock(HALFMOVE_CLOCK_BEFORE);
  before.set_side_to_move(Color::WHITE);
  board.set_state(before);

  const Move move = Move::make(G1, F3, false);
  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_EQ(board.get_state().get_halfmove_clock(), before.get_halfmove_clock() + 1);

  exec.revert(board);

  const BoardState after = board.get_state();
  EXPECT_EQ(after.get_halfmove_clock(), before.get_halfmove_clock());
  EXPECT_EQ(after.is_white_to_move(), before.is_white_to_move());
}

TEST(MoveExecutionTest, HalfMoveClockIncrementThenResetOnCapture) {
  Board board = Board::Empty();
  board.set_piece(G1, WHITE_KNIGHT);
  board.set_piece(E5, BLACK_BISHOP);

  BoardState state = board.get_state();
  state.set_halfmove_clock(0);
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  // Quiet knight move
  {
    const Move move1 = Move::make(G1, F3, false);
    const MoveExecution exec1(board, move1);
    exec1.apply(board);

    EXPECT_EQ(board.get_state().get_halfmove_clock(), state.get_halfmove_clock() + 1);
  }

  // Capture bishop
  {
    const Move move2 = Move::make(F3, E5, true);
    const MoveExecution exec2(board, move2);
    exec2.apply(board);

    EXPECT_EQ(board.get_piece(E5), WHITE_KNIGHT);
    EXPECT_EQ(board.get_state().get_halfmove_clock(), 0);
  }
}

TEST(MoveExecutionTest, SideToMoveFlipsCorrectly) {
  Board board = Board::Empty();
  board.set_piece(E2, WHITE_PAWN);

  BoardState prev_state = board.get_state();
  prev_state.set_side_to_move(Color::WHITE);
  board.set_state(prev_state);

  const Move move = Move::make(E2, E3);

  const MoveExecution exec(board, move);

  EXPECT_TRUE(board.get_state().is_white_to_move());

  exec.apply(board);

  EXPECT_FALSE(board.get_state().is_white_to_move());
}

TEST(MoveExecutionTest, FullMoveDoesNotIncrementOnWhiteMove) {
  Board board = Board::Empty();
  board.set_piece(E2, WHITE_PAWN);

  BoardState state = board.get_state();
  state.set_fullmove_number(FULLMOVE_NUMBER_BEFORE);
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  const Move move = Move::make_double_pawn_push(E2, E4);
  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_EQ(board.get_state().get_fullmove_number(), state.get_fullmove_number());
}

TEST(MoveExecutionTest, FullMoveIncrementsOnBlackMove) {
  Board board = Board::Empty();
  board.set_piece(E7, BLACK_PAWN);

  BoardState state = board.get_state();
  state.set_fullmove_number(FULLMOVE_NUMBER_BEFORE);
  state.set_side_to_move(Color::BLACK);
  board.set_state(state);

  const Move move = Move::make_double_pawn_push(E7, E5);
  const MoveExecution exec(board, move);

  exec.apply(board);

  EXPECT_EQ(board.get_state().get_fullmove_number(), state.get_fullmove_number() + 1);
}

TEST(MoveExecutionTest, FullMoveNumberSequentialTurns) {
  Board board = Board::Empty();
  board.set_piece(E2, WHITE_PAWN);
  board.set_piece(E7, BLACK_PAWN);

  BoardState state = board.get_state();
  state.set_fullmove_number(4);
  state.set_side_to_move(Color::WHITE);
  board.set_state(state);

  // White moves -> no increment
  const Move wmove = Move::make_double_pawn_push(E2, E4);
  const MoveExecution wexec(board, wmove);
  wexec.apply(board);
  EXPECT_EQ(board.get_state().get_fullmove_number(), state.get_fullmove_number());

  // Black moves -> should increment to 5
  const Move bmove = Move::make_double_pawn_push(E7, E5);
  const MoveExecution bexec(board, bmove);
  bexec.apply(board);
  EXPECT_EQ(board.get_state().get_fullmove_number(), state.get_fullmove_number() + 1);
}

TEST(MoveExecutionTest, FullMoveNumberRestoredOnRevert) {
  Board board = Board::Empty();
  board.set_piece(E7, BLACK_PAWN);

  BoardState before = board.get_state();
  before.set_fullmove_number(FULLMOVE_NUMBER_BEFORE);
  before.set_side_to_move(Color::BLACK);
  board.set_state(before);

  // A black move increments the fullmove number, so the revert has something to restore.
  const Move move = Move::make_double_pawn_push(E7, E5);
  const MoveExecution exec(board, move);

  exec.apply(board);
  ASSERT_EQ(board.get_state().get_fullmove_number(), before.get_fullmove_number() + 1);

  exec.revert(board);

  EXPECT_EQ(board.get_state().get_fullmove_number(), before.get_fullmove_number());
  EXPECT_EQ(board.get_state().is_white_to_move(), before.is_white_to_move());
}

TEST(MoveExecutionDeathTest, BuildingAssertsWithoutAPieceOnTheOriginSquare) {
  const Board board = Board::Empty();

  EXPECT_ASSERTION_FAILURE(std::ignore = MoveExecution(board, Move::make(E2, E4)), "Assertion.*moving.is_valid");
}

TEST(MoveExecutionDeathTest, ApplyingTwiceAsserts) {
  Board board = capture_board();
  const MoveExecution exec(board, CAPTURE);
  exec.apply(board);

  EXPECT_ASSERTION_FAILURE(exec.apply(board), "Assertion.*prev_state");
}

TEST(MoveExecutionDeathTest, ApplyingAfterTheMovingPieceWasReplacedAsserts) {
  Board board = capture_board();
  const MoveExecution exec(board, CAPTURE);
  // Same state as when the execution was built, but another piece on the origin square
  board.set_piece(C3, WHITE_QUEEN);

  EXPECT_ASSERTION_FAILURE(exec.apply(board), "Assertion.*prev_state");
}

TEST(MoveExecutionDeathTest, RevertingBeforeApplyingAsserts) {
  Board board = capture_board();
  const MoveExecution exec(board, CAPTURE);

  EXPECT_ASSERTION_FAILURE(exec.revert(board), "Assertion.*next_state");
}

TEST(MoveExecutionDeathTest, RevertingTwiceAsserts) {
  Board board = capture_board();
  const MoveExecution exec(board, CAPTURE);
  exec.apply(board);
  exec.revert(board);

  EXPECT_ASSERTION_FAILURE(exec.revert(board), "Assertion.*next_state");
}

TEST(MoveExecutionDeathTest, RevertingAfterThePlacedPieceWasReplacedAsserts) {
  Board board = capture_board();
  const MoveExecution exec(board, CAPTURE);
  exec.apply(board);
  // Same state as apply() left, but another piece on the destination square
  board.set_piece(E5, WHITE_QUEEN);

  EXPECT_ASSERTION_FAILURE(exec.revert(board), "Assertion.*next_state");
}

TEST(MoveExecutionTest, CountersStopAtTheirLargestValue) {
  Board board("4k3/8/8/8/8/8/8/4K3 b - - 255 4095");

  const MoveExecution exec(board, Move::make(E8, D8));
  exec.apply(board);

  EXPECT_EQ(board.get_state().get_halfmove_clock(), BoardState::MAX_HALFMOVE_CLOCK);
  EXPECT_EQ(board.get_state().get_fullmove_number(), BoardState::MAX_FULLMOVE_NUMBER);
}

}  // namespace bitbishop::testing
