#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/zobrist.hpp>

namespace bitbishop::testing {

using namespace squares;
using namespace pieces;

/**
 * @test Stored Zobrist hash matches full recomputation.
 * @brief Confirms Board keeps its internal hash consistent on construction.
 */
TEST(BoardZobristTest, StoredHashMatchesFullRecompute) {
  const Board empty = Board::Empty();
  EXPECT_EQ(empty.get_zobrist_hash(), zobrist::Hash::compute(empty));

  const Board start = Board::StartingPosition();
  EXPECT_EQ(start.get_zobrist_hash(), zobrist::Hash::compute(start));

  const Board fen("rnbqkbnr/pppp1ppp/8/3Pp3/8/8/PPP1PPPP/RNBQKBNR w KQkq e6 0 1");
  EXPECT_EQ(fen.get_zobrist_hash(), zobrist::Hash::compute(fen));
}

/**
 * @test set_piece updates the hash.
 * @brief Confirms placing a piece is reflected in the internal Zobrist hash.
 */
TEST(BoardZobristTest, SetPieceUpdatesHash) {
  Board board = Board::Empty();
  const zobrist::Hash reference_hash = board.get_zobrist_hash();

  board.set_piece(E4, WHITE_PAWN);
  zobrist::Hash expected = reference_hash;
  expected.toggle_piece(E4, WHITE_PAWN);
  EXPECT_EQ(board.get_zobrist_hash(), expected);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

/**
 * @test remove_piece updates the hash.
 * @brief Confirms removing a piece is reflected in the internal Zobrist hash.
 */
TEST(BoardZobristTest, RemovePieceUpdatesHash) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_PAWN);

  const zobrist::Hash reference_hash = board.get_zobrist_hash();

  board.remove_piece(E4);
  zobrist::Hash expected = reference_hash;
  expected.toggle_piece(E4, WHITE_PAWN);
  EXPECT_EQ(board.get_zobrist_hash(), expected);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

/**
 * @test remove_piece is a no-op on empty squares.
 * @brief Confirms removing a non-existent piece does not change the hash.
 */
TEST(BoardZobristTest, RemovePieceNoopDoesNotChangeHash) {
  Board board = Board::Empty();
  const zobrist::Hash reference_hash = board.get_zobrist_hash();

  board.remove_piece(E4);
  EXPECT_EQ(board.get_zobrist_hash(), reference_hash);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));

  // No-op removal should not change the hash.
  board.remove_piece(E4);
  EXPECT_EQ(board.get_zobrist_hash(), reference_hash);
}

/**
 * @test Replacing a piece updates the hash.
 * @brief Confirms overwriting a square toggles out the previous piece and toggles in the new piece.
 */
TEST(BoardZobristTest, ReplacePieceUpdatesHash) {
  Board board = Board::Empty();
  const zobrist::Hash reference_hash = board.get_zobrist_hash();

  board.set_piece(E4, WHITE_PAWN);
  board.set_piece(E4, BLACK_QUEEN);

  zobrist::Hash expected = reference_hash;
  expected.toggle_piece(E4, BLACK_QUEEN);
  EXPECT_EQ(board.get_zobrist_hash(), expected);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

/**
 * @test move_piece updates the hash.
 * @brief Confirms moving a piece to an empty square updates the internal Zobrist hash.
 */
TEST(BoardZobristTest, MovePieceToEmptySquareUpdatesHash) {
  Board board = Board::Empty();
  board.set_piece(E2, WHITE_PAWN);
  const zobrist::Hash reference_hash = board.get_zobrist_hash();

  board.move_piece(E2, E4);

  zobrist::Hash expected = reference_hash;
  expected.toggle_piece(E2, WHITE_PAWN).toggle_piece(E4, WHITE_PAWN);
  EXPECT_EQ(board.get_zobrist_hash(), expected);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

/**
 * @test move_piece updates the hash on capture.
 * @brief Confirms capturing a piece updates the internal Zobrist hash.
 */
TEST(BoardZobristTest, MovePieceCaptureUpdatesHash) {
  Board board = Board::Empty();
  board.set_piece(E4, WHITE_PAWN);
  board.set_piece(D5, BLACK_PAWN);

  const zobrist::Hash reference_hash = board.get_zobrist_hash();

  // e4xd5
  board.move_piece(E4, D5);

  zobrist::Hash expected = reference_hash;
  expected
      .toggle_piece(D5, BLACK_PAWN)   // captured
      .toggle_piece(E4, WHITE_PAWN)   // moved-from
      .toggle_piece(D5, WHITE_PAWN);  // moved-to
  EXPECT_EQ(board.get_zobrist_hash(), expected);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

/**
 * @test set_state updates the hash for castling rights changes.
 * @brief Confirms castling rights are reflected in the internal Zobrist hash.
 */
TEST(BoardZobristTest, SetStateCastlingRightsUpdatesHash) {
  Board board = Board::StartingPosition();
  const zobrist::Hash reference_hash = board.get_zobrist_hash();
  const BoardState prev = board.get_state();

  BoardState next = prev;
  next.set_castling_right(CastlingRight::WHITE_KINGSIDE, false);

  zobrist::Hash expected = reference_hash;
  expected.toggle_castling_rights(prev).toggle_castling_rights(next);

  board.set_state(next);
  EXPECT_EQ(board.get_zobrist_hash(), expected);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

/**
 * @test set_state updates the hash for en-passant changes.
 * @brief Confirms en-passant square changes are reflected in the internal Zobrist hash.
 */
TEST(BoardZobristTest, SetStateEnPassantUpdatesHash) {
  Board board("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");
  const zobrist::Hash reference_hash = board.get_zobrist_hash();
  const BoardState prev = board.get_state();

  BoardState next = prev;
  next.set_en_passant_square(squares::NO_SQUARE);

  zobrist::Hash expected = reference_hash;
  expected.toggle_en_passant_square(prev.get_en_passant_square());

  board.set_state(next);
  EXPECT_EQ(board.get_zobrist_hash(), expected);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

/**
 * @test set_state updates the hash for side-to-move changes.
 * @brief Confirms side-to-move changes are reflected in the internal Zobrist hash.
 */
TEST(BoardZobristTest, SetStateSideToMoveUpdatesHash) {
  Board board = Board::StartingPosition();
  const zobrist::Hash reference_hash = board.get_zobrist_hash();
  const BoardState prev = board.get_state();

  BoardState next = prev;
  next.set_side_to_move(Color::BLACK);

  zobrist::Hash expected = reference_hash;
  expected.toggle_side_to_move();

  board.set_state(next);
  EXPECT_EQ(board.get_zobrist_hash(), expected);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

/**
 * @test set_state ignores history counters.
 * @brief Confirms halfmove/fullmove counters do not affect the Zobrist hash.
 */
TEST(BoardZobristTest, SetStateHistoryCountersDoNotAffectHash) {
  Board board = Board::StartingPosition();

  BoardState next = board.get_state();
  next.set_halfmove_clock(next.get_halfmove_clock() + 1);
  next.set_fullmove_number(next.get_fullmove_number() + 1);

  const zobrist::Hash reference_hash = board.get_zobrist_hash();

  board.set_state(next);
  EXPECT_EQ(board.get_zobrist_hash(), reference_hash);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

TEST(BoardZobristTest, SetSideToMoveTogglesHash) {
  Board board = Board::StartingPosition();
  const zobrist::Hash reference_hash = board.get_zobrist_hash();

  board.set_side_to_move(Color::BLACK);

  zobrist::Hash expected = reference_hash;
  expected.toggle_side_to_move();
  EXPECT_EQ(board.get_zobrist_hash(), expected);
  EXPECT_EQ(board.get_zobrist_hash(), zobrist::Hash::compute(board));
}

}  // namespace bitbishop::testing