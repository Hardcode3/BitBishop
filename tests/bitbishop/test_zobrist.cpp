#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/zobrist.hpp>

namespace bitbishop::testing {

using namespace zobrist;

namespace {

/// Applies every incremental mutator twice to a fresh key: each second mutation cancels the first.
CX_FN Key mutate_everything_twice() noexcept {
  CX_CONST BoardState state{.m_en_passant_sq = squares::E6, .m_white_castle_kingside = true};
  Key key = NULL_HASH;
  for (int pass = 0; pass < 2; ++pass) {
    mutate_piece(squares::E4, pieces::WHITE_KNIGHT, key);
    mutate_side_to_move(key);
    mutate_castling_rights(state, key);
    mutate_en_passant_square(*state.m_en_passant_sq, key);
  }
  return key;
}

/// Applies the state diff from `start` to `end`, then back from `end` to `start`, to a fresh key.
CX_FN Key state_diff_round_trip(const BoardState& start, const BoardState& end) noexcept {
  Key key = NULL_HASH;
  mutate_board_state_diff(start, end, key);
  mutate_board_state_diff(end, start, key);
  return key;
}

}  // namespace

TEST(ZobristTest, MutatorsAreConstexprAndReversible) {
  VALIDATE_CX(mutate_everything_twice() == NULL_HASH);
  EXPECT_EQ(mutate_everything_twice(), NULL_HASH);
}

TEST(ZobristTest, BoardStateDiffIsConstexprAndReversible) {
  CX_CONST BoardState prev{.m_white_castle_kingside = true, .m_black_castle_queenside = true};
  CX_CONST BoardState next{.m_is_white_turn = false, .m_en_passant_sq = squares::E3};

  VALIDATE_CX(state_diff_round_trip(prev, next) == NULL_HASH);
  EXPECT_EQ(state_diff_round_trip(prev, next), NULL_HASH);
}

TEST(ZobristTest, CastlingRightsIndexEncodesOneBitPerRight) {
  CX_CONST BoardState none{};
  CX_CONST BoardState white_kingside{.m_white_castle_kingside = true};
  CX_CONST BoardState white_queenside{.m_white_castle_queenside = true};
  CX_CONST BoardState black_kingside{.m_black_castle_kingside = true};
  CX_CONST BoardState black_queenside{.m_black_castle_queenside = true};
  CX_CONST BoardState all{
      .m_white_castle_kingside = true,
      .m_white_castle_queenside = true,
      .m_black_castle_kingside = true,
      .m_black_castle_queenside = true,
  };

  VALIDATE_CX(castling_rights_index(none) == 0U);
  VALIDATE_CX(castling_rights_index(white_kingside) == 1U);
  VALIDATE_CX(castling_rights_index(white_queenside) == 2U);
  VALIDATE_CX(castling_rights_index(black_kingside) == 4U);
  VALIDATE_CX(castling_rights_index(black_queenside) == 8U);
  VALIDATE_CX(castling_rights_index(all) == 15U);
}

TEST(ZobristTest, MutatePieceIsReversible) {
  Key key = NULL_HASH;

  Square sq = squares::E4;
  Piece piece = pieces::WHITE_KNIGHT;

  Key original = key;

  mutate_piece(sq, piece, key);
  mutate_piece(sq, piece, key);

  EXPECT_EQ(key, original);
}

TEST(ZobristTest, MutateSideToMoveIsReversible) {
  Key key = NULL_HASH;
  Key original = key;

  mutate_side_to_move(key);
  mutate_side_to_move(key);

  EXPECT_EQ(key, original);
}

TEST(ZobristTest, MutateEnPassantIsReversible) {
  Key key = NULL_HASH;

  Square sq = squares::E6;

  Key original = key;

  mutate_en_passant_square(sq, key);
  mutate_en_passant_square(sq, key);

  EXPECT_EQ(key, original);
}

TEST(ZobristTest, MutateCastlingRightsIsReversible) {
  BoardState state{};

  state.m_white_castle_kingside = true;
  state.m_white_castle_queenside = true;
  state.m_black_castle_kingside = false;
  state.m_black_castle_queenside = true;

  Key key = NULL_HASH;
  Key original = key;

  mutate_castling_rights(state, key);
  mutate_castling_rights(state, key);

  EXPECT_EQ(key, original);
}

TEST(ZobristTest, BoardStateDiffSideToMove) {
  BoardState prev{};
  BoardState next{};

  prev.m_is_white_turn = true;
  next.m_is_white_turn = false;

  Key key = NULL_HASH;

  mutate_board_state_diff(prev, next, key);

  Key expected = 0;
  mutate_side_to_move(expected);

  EXPECT_EQ(key, expected);
}

TEST(ZobristTest, BoardStateDiffCastlingRights) {
  BoardState prev{};
  BoardState next{};

  prev.m_white_castle_kingside = true;
  next.m_white_castle_kingside = false;

  Key key = NULL_HASH;

  mutate_board_state_diff(prev, next, key);

  Key expected = 0;
  mutate_castling_rights(prev, expected);
  mutate_castling_rights(next, expected);

  EXPECT_EQ(key, expected);
}

TEST(ZobristTest, BoardStateDiffEnPassant) {
  BoardState prev{};
  BoardState next{};

  prev.m_en_passant_sq = squares::E6;
  next.m_en_passant_sq = squares::D6;

  Key key = NULL_HASH;

  mutate_board_state_diff(prev, next, key);

  Key expected = 0;
  mutate_en_passant_square(*prev.m_en_passant_sq, expected);
  mutate_en_passant_square(*next.m_en_passant_sq, expected);

  EXPECT_EQ(key, expected);
}

TEST(ZobristTest, ComputeHashMatchesIncrementalPlacement) {
  Board board = Board::Empty();

  board.set_piece(squares::E2, pieces::WHITE_PAWN);
  board.set_piece(squares::E7, pieces::BLACK_PAWN);
  board.set_side_to_move(Color::WHITE);

  Key incremental = 0;

  mutate_piece(squares::E2, pieces::WHITE_PAWN, incremental);
  mutate_piece(squares::E7, pieces::BLACK_PAWN, incremental);
  mutate_castling_rights(board.get_state(), incremental);

  Key full = compute_hash(board);

  EXPECT_EQ(full, incremental);
}

TEST(ZobristTest, ComputeHashIncludesSideToMove) {
  Board board = Board::Empty();

  board.set_piece(squares::E4, pieces::WHITE_KNIGHT);
  board.set_side_to_move(Color::BLACK);

  Key incremental = 0;

  mutate_piece(squares::E4, pieces::WHITE_KNIGHT, incremental);
  mutate_side_to_move(incremental);
  mutate_castling_rights(board.get_state(), incremental);

  Key full = compute_hash(board);

  EXPECT_EQ(full, incremental);
}

TEST(ZobristTest, ComputeHashIncludesCastlingRights) {
  Board board = Board::Empty();

  board.set_piece(squares::E1, pieces::WHITE_KING);
  board.set_piece(squares::H1, pieces::WHITE_ROOK);
  board.set_side_to_move(Color::WHITE);

  BoardState state = board.get_state();
  state.m_white_castle_kingside = true;
  state.m_white_castle_queenside = false;
  state.m_black_castle_kingside = false;
  state.m_black_castle_queenside = false;
  board.set_state(state);

  Key incremental = 0;

  mutate_piece(squares::E1, pieces::WHITE_KING, incremental);
  mutate_piece(squares::H1, pieces::WHITE_ROOK, incremental);
  mutate_castling_rights(board.get_state(), incremental);

  Key full = compute_hash(board);

  EXPECT_EQ(full, incremental);
}

TEST(ZobristTest, ComputeHashIncludesEnPassant) {
  Board board = Board::Empty();

  board.set_piece(squares::E5, pieces::WHITE_PAWN);
  board.set_piece(squares::D5, pieces::BLACK_PAWN);
  board.set_side_to_move(Color::WHITE);

  BoardState state = board.get_state();
  state.m_en_passant_sq = squares::E6;
  board.set_state(state);

  Key incremental = 0;

  mutate_piece(squares::E5, pieces::WHITE_PAWN, incremental);
  mutate_piece(squares::D5, pieces::BLACK_PAWN, incremental);
  mutate_castling_rights(board.get_state(), incremental);
  mutate_en_passant_square(*board.en_passant_square(), incremental);

  Key full = compute_hash(board);

  EXPECT_EQ(full, incremental);
}

TEST(ZobristTest, ComputeHashDifferentCastlingStatesProduceDifferentHashes) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  board1.set_piece(squares::E1, pieces::WHITE_KING);
  board2.set_piece(squares::E1, pieces::WHITE_KING);

  BoardState state1 = board1.get_state();
  BoardState state2 = board2.get_state();

  state1.m_white_castle_kingside = true;
  state2.m_white_castle_kingside = false;

  board1.set_state(state1);
  board2.set_state(state2);

  Key hash1 = compute_hash(board1);
  Key hash2 = compute_hash(board2);

  EXPECT_NE(hash1, hash2);
}

TEST(ZobristTest, IncrementalMoveMatchesRecomputedHash) {
  Board board = Board::Empty();

  board.set_piece(squares::E2, pieces::WHITE_PAWN);

  Key incremental = compute_hash(board);

  mutate_piece(squares::E2, pieces::WHITE_PAWN, incremental);
  mutate_piece(squares::E4, pieces::WHITE_PAWN, incremental);

  board.move_piece(squares::E2, squares::E4);

  Key recomputed = compute_hash(board);

  EXPECT_EQ(incremental, recomputed);
}

TEST(ZobristTest, ComputeHashDifferentPositionsDifferentHashes) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  board1.set_piece(squares::E4, pieces::WHITE_KNIGHT);
  board2.set_piece(squares::E5, pieces::WHITE_KNIGHT);

  Key hash1 = compute_hash(board1);
  Key hash2 = compute_hash(board2);

  EXPECT_NE(hash1, hash2);
}

TEST(ZobristTest, ComputeHashSideToMoveMatters) {
  Board board = Board::StartingPosition();

  Key white_hash = compute_hash(board);

  board.set_side_to_move(Color::BLACK);

  Key black_hash = compute_hash(board);

  EXPECT_NE(white_hash, black_hash);
}

TEST(ZobristTest, IncrementalHashMatchesFullRecompute) {
  Board board = Board::StartingPosition();

  Key full = compute_hash(board);
  Key incremental = full;

  Square from = squares::E2;
  Square to = squares::E4;

  Piece pawn = pieces::WHITE_PAWN;

  mutate_piece(from, pawn, incremental);
  mutate_piece(to, pawn, incremental);

  board.move_piece(from, to);

  Key recomputed = compute_hash(board);

  EXPECT_EQ(incremental, recomputed);
}

}  // namespace bitbishop::testing