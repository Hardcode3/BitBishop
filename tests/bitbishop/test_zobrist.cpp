#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/zobrist.hpp>
#include <sstream>
#include <string>

namespace bitbishop::testing {

using namespace zobrist;

namespace {

/// Applies every toggle twice to a fresh hash: each second toggle cancels the first.
CX_FN Hash toggle_everything_twice() noexcept {
  CX_CONST BoardState state{.m_en_passant_sq = squares::E6, .m_white_castle_kingside = true};
  Hash hash;
  for (int pass = 0; pass < 2; ++pass) {
    hash.toggle_piece(squares::E4, pieces::WHITE_KNIGHT)
        .toggle_side_to_move()
        .toggle_castling_rights(state)
        .toggle_en_passant_square(state.m_en_passant_sq);
  }
  return hash;
}

/// Applies the state change from `start` to `end`, then back from `end` to `start`, to a fresh hash.
CX_FN Hash state_change_round_trip(const BoardState& start, const BoardState& end) noexcept {
  Hash hash;
  hash.apply_state_change(start, end).apply_state_change(end, start);
  return hash;
}

}  // namespace

TEST(ZobristTest, DefaultHashIsZero) {
  VALIDATE_CX(Hash{}.value() == 0ULL);
  EXPECT_EQ(Hash{}.value(), 0ULL);
}

TEST(ZobristTest, HashesAreEqualWhenTheirValuesAreEqual) {
  Hash knight_e4;
  knight_e4.toggle_piece(squares::E4, pieces::WHITE_KNIGHT);
  Hash knight_e4_again;
  knight_e4_again.toggle_piece(squares::E4, pieces::WHITE_KNIGHT);
  Hash knight_e5;
  knight_e5.toggle_piece(squares::E5, pieces::WHITE_KNIGHT);

  EXPECT_EQ(knight_e4, knight_e4_again);
  EXPECT_EQ(knight_e4.value(), knight_e4_again.value());
  EXPECT_NE(knight_e4, knight_e5);
  EXPECT_NE(knight_e4.value(), knight_e5.value());
}

TEST(ZobristTest, TogglesMatchTheirTableValues) {
  CX_CONST BoardState state{.m_white_castle_queenside = true};

  EXPECT_EQ(Hash{}.toggle_piece(squares::E4, pieces::BLACK_QUEEN).value(),
            tables.pieces[piece_index(pieces::BLACK_QUEEN)][squares::E4.flat_index()]);
  EXPECT_EQ(Hash{}.toggle_side_to_move().value(), tables.side);
  EXPECT_EQ(Hash{}.toggle_castling_rights(state).value(), tables.castling[castling_rights_index(state)]);
  EXPECT_EQ(Hash{}.toggle_en_passant_square(squares::C6).value(), tables.en_passant[squares::C6.file()]);
}

TEST(ZobristTest, TogglesReturnTheHashItself) {
  Hash hash;
  const BoardState state{};

  EXPECT_EQ(&hash.toggle_piece(squares::E4, pieces::WHITE_KNIGHT), &hash);
  EXPECT_EQ(&hash.toggle_side_to_move(), &hash);
  EXPECT_EQ(&hash.toggle_castling_rights(state), &hash);
  EXPECT_EQ(&hash.toggle_en_passant_square(squares::E6), &hash);
  EXPECT_EQ(&hash.apply_state_change(state, state), &hash);
}

TEST(ZobristTest, ChainedTogglesMatchSeparateToggles) {
  Hash chained;
  chained.toggle_piece(squares::E2, pieces::WHITE_PAWN).toggle_piece(squares::E4, pieces::WHITE_PAWN);

  Hash separate;
  separate.toggle_piece(squares::E2, pieces::WHITE_PAWN);
  separate.toggle_piece(squares::E4, pieces::WHITE_PAWN);

  EXPECT_EQ(chained, separate);
}

TEST(ZobristTest, StreamOperatorWritesValueInDecimal) {
  Hash hash;
  hash.toggle_side_to_move();

  std::ostringstream out;
  out << hash;

  EXPECT_EQ(out.str(), std::to_string(hash.value()));
}

TEST(ZobristTest, TogglesAreConstexprAndReversible) {
  VALIDATE_CX(toggle_everything_twice() == Hash{});
  EXPECT_EQ(toggle_everything_twice(), Hash{});
}

TEST(ZobristTest, StateChangeIsConstexprAndReversible) {
  CX_CONST BoardState prev{.m_white_castle_kingside = true, .m_black_castle_queenside = true};
  CX_CONST BoardState next{.m_is_white_turn = false, .m_en_passant_sq = squares::E3};

  VALIDATE_CX(state_change_round_trip(prev, next) == Hash{});
  EXPECT_EQ(state_change_round_trip(prev, next), Hash{});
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

TEST(ZobristTest, TogglePieceIsReversible) {
  Hash hash;
  hash.toggle_piece(squares::E4, pieces::WHITE_KNIGHT);
  EXPECT_NE(hash, Hash{});

  hash.toggle_piece(squares::E4, pieces::WHITE_KNIGHT);
  EXPECT_EQ(hash, Hash{});
}

TEST(ZobristTest, ToggleSideToMoveIsReversible) {
  Hash hash;
  hash.toggle_side_to_move();
  EXPECT_NE(hash, Hash{});

  hash.toggle_side_to_move();
  EXPECT_EQ(hash, Hash{});
}

TEST(ZobristTest, ToggleEnPassantSquareIsReversible) {
  Hash hash;
  hash.toggle_en_passant_square(squares::E6);
  EXPECT_NE(hash, Hash{});

  hash.toggle_en_passant_square(squares::E6);
  EXPECT_EQ(hash, Hash{});
}

TEST(ZobristTest, ToggleCastlingRightsIsReversible) {
  BoardState state{};
  state.m_white_castle_kingside = true;
  state.m_white_castle_queenside = true;
  state.m_black_castle_kingside = false;
  state.m_black_castle_queenside = true;

  Hash hash;
  hash.toggle_castling_rights(state);
  EXPECT_NE(hash, Hash{});

  hash.toggle_castling_rights(state);
  EXPECT_EQ(hash, Hash{});
}

TEST(ZobristTest, StateChangeSideToMove) {
  BoardState prev{};
  BoardState next{};
  prev.m_is_white_turn = true;
  next.m_is_white_turn = false;

  Hash hash;
  hash.apply_state_change(prev, next);

  Hash expected;
  expected.toggle_side_to_move();

  EXPECT_EQ(hash, expected);
}

TEST(ZobristTest, StateChangeCastlingRights) {
  BoardState prev{};
  BoardState next{};
  prev.m_white_castle_kingside = true;
  next.m_white_castle_kingside = false;

  Hash hash;
  hash.apply_state_change(prev, next);

  Hash expected;
  expected.toggle_castling_rights(prev).toggle_castling_rights(next);

  EXPECT_EQ(hash, expected);
}

TEST(ZobristTest, StateChangeEnPassant) {
  BoardState prev{};
  BoardState next{};
  prev.m_en_passant_sq = squares::E6;
  next.m_en_passant_sq = squares::D6;

  Hash hash;
  hash.apply_state_change(prev, next);

  Hash expected;
  expected.toggle_en_passant_square(prev.m_en_passant_sq).toggle_en_passant_square(next.m_en_passant_sq);

  EXPECT_EQ(hash, expected);
}

TEST(ZobristTest, StateChangeIgnoresHistoryCounters) {
  const BoardState prev{};
  BoardState next{};
  next.m_halfmove_clock = prev.m_halfmove_clock + 1;
  next.m_fullmove_number = prev.m_fullmove_number + 1;

  Hash hash;
  hash.apply_state_change(prev, next);

  EXPECT_EQ(hash, Hash{});
}

TEST(ZobristTest, ComputeMatchesIncrementalPlacement) {
  Board board = Board::Empty();

  board.set_piece(squares::E2, pieces::WHITE_PAWN);
  board.set_piece(squares::E7, pieces::BLACK_PAWN);
  board.set_side_to_move(Color::WHITE);

  Hash incremental;
  incremental.toggle_piece(squares::E2, pieces::WHITE_PAWN)
      .toggle_piece(squares::E7, pieces::BLACK_PAWN)
      .toggle_castling_rights(board.get_state());

  EXPECT_EQ(Hash::compute(board), incremental);
}

TEST(ZobristTest, ComputeIncludesSideToMove) {
  Board board = Board::Empty();

  board.set_piece(squares::E4, pieces::WHITE_KNIGHT);
  board.set_side_to_move(Color::BLACK);

  Hash incremental;
  incremental.toggle_piece(squares::E4, pieces::WHITE_KNIGHT)
      .toggle_side_to_move()
      .toggle_castling_rights(board.get_state());

  EXPECT_EQ(Hash::compute(board), incremental);
}

TEST(ZobristTest, ComputeIncludesCastlingRights) {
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

  Hash incremental;
  incremental.toggle_piece(squares::E1, pieces::WHITE_KING)
      .toggle_piece(squares::H1, pieces::WHITE_ROOK)
      .toggle_castling_rights(board.get_state());

  EXPECT_EQ(Hash::compute(board), incremental);
}

TEST(ZobristTest, ComputeIncludesEnPassant) {
  Board board = Board::Empty();

  board.set_piece(squares::E5, pieces::WHITE_PAWN);
  board.set_piece(squares::D5, pieces::BLACK_PAWN);
  board.set_side_to_move(Color::WHITE);

  BoardState state = board.get_state();
  state.m_en_passant_sq = squares::E6;
  board.set_state(state);

  Hash incremental;
  incremental.toggle_piece(squares::E5, pieces::WHITE_PAWN)
      .toggle_piece(squares::D5, pieces::BLACK_PAWN)
      .toggle_castling_rights(board.get_state())
      .toggle_en_passant_square(board.en_passant_square());

  EXPECT_EQ(Hash::compute(board), incremental);
}

TEST(ZobristTest, ComputeDifferentCastlingStatesProduceDifferentHashes) {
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

  EXPECT_NE(Hash::compute(board1), Hash::compute(board2));
}

TEST(ZobristTest, IncrementalMoveMatchesRecomputedHash) {
  Board board = Board::Empty();

  board.set_piece(squares::E2, pieces::WHITE_PAWN);

  Hash incremental = Hash::compute(board);
  incremental.toggle_piece(squares::E2, pieces::WHITE_PAWN).toggle_piece(squares::E4, pieces::WHITE_PAWN);

  board.move_piece(squares::E2, squares::E4);

  EXPECT_EQ(incremental, Hash::compute(board));
}

TEST(ZobristTest, ComputeDifferentPositionsProduceDifferentHashes) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  board1.set_piece(squares::E4, pieces::WHITE_KNIGHT);
  board2.set_piece(squares::E5, pieces::WHITE_KNIGHT);

  EXPECT_NE(Hash::compute(board1), Hash::compute(board2));
}

TEST(ZobristTest, ComputeSideToMoveMatters) {
  Board board = Board::StartingPosition();

  const Hash white_hash = Hash::compute(board);

  board.set_side_to_move(Color::BLACK);

  const Hash black_hash = Hash::compute(board);

  EXPECT_NE(white_hash, black_hash);
}

TEST(ZobristTest, IncrementalHashMatchesFullRecompute) {
  Board board = Board::StartingPosition();

  const Hash full = Hash::compute(board);
  Hash incremental = full;

  const Square from = squares::E2;
  const Square to = squares::E4;
  const Piece pawn = pieces::WHITE_PAWN;

  incremental.toggle_piece(from, pawn).toggle_piece(to, pawn);

  board.move_piece(from, to);

  EXPECT_EQ(incremental, Hash::compute(board));
}

}  // namespace bitbishop::testing
