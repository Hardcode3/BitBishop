#include <gtest/gtest.h>

#include <array>
#include <bitbishop/board_state.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/square.hpp>
#include <cstdint>
#include <utility>

namespace bitbishop::testing {

using namespace squares;

namespace {

CX_INLINE std::array<CastlingRight, 4> ALL_RIGHTS = {
    CastlingRight::WHITE_KINGSIDE,
    CastlingRight::WHITE_QUEENSIDE,
    CastlingRight::BLACK_KINGSIDE,
    CastlingRight::BLACK_QUEENSIDE,
};

CX_INLINE int HALFMOVE_CLOCK = 42;     ///< Halfmove clock of full_state()
CX_INLINE int FULLMOVE_NUMBER = 1234;  ///< Fullmove number of full_state()
CX_INLINE unsigned ALL_RIGHTS_MASK = to_mask(CastlingRight::WHITE_KINGSIDE) | to_mask(CastlingRight::WHITE_QUEENSIDE) |
                                     to_mask(CastlingRight::BLACK_KINGSIDE) | to_mask(CastlingRight::BLACK_QUEENSIDE);

/// A state where every field differs from its default value
CX_FN BoardState full_state() noexcept {
  BoardState state;
  state.set_side_to_move(Color::BLACK);
  for (const CastlingRight right : ALL_RIGHTS) {
    state.set_castling_right(right);
  }
  state.set_en_passant_square(E3);
  state.set_halfmove_clock(HALFMOVE_CLOCK);
  state.set_fullmove_number(FULLMOVE_NUMBER);
  return state;
}

}  // namespace

TEST(CastlingRightTest, ToMaskGivesOneBitPerRightInFenOrder) {
  VALIDATE_CX(to_mask(CastlingRight::WHITE_KINGSIDE) == 1U);
  VALIDATE_CX(to_mask(CastlingRight::WHITE_QUEENSIDE) == 2U);
  VALIDATE_CX(to_mask(CastlingRight::BLACK_KINGSIDE) == 4U);
  VALIDATE_CX(to_mask(CastlingRight::BLACK_QUEENSIDE) == 8U);
}

TEST(BoardStateTest, FitsIn32Bits) { EXPECT_EQ(sizeof(BoardState), 4U); }

TEST(BoardStateTest, DefaultStateIsWhiteToMoveWithoutRightsAtMoveOne) {
  const BoardState state;

  EXPECT_EQ(state.get_side_to_move(), Color::WHITE);
  EXPECT_TRUE(state.is_white_to_move());
  EXPECT_EQ(state.get_castling_rights(), 0U);
  EXPECT_EQ(state.get_en_passant_square(), NO_SQUARE);
  EXPECT_EQ(state.get_halfmove_clock(), 0);
  EXPECT_EQ(state.get_fullmove_number(), 1);
}

TEST(BoardStateTest, PacksCastlingThenSideThenEnPassantThenCounters) {
  // Castling rights in bits 0-3, White to move in bit 4 (clear: Black), the en passant square in bits 5-11, the
  // halfmove clock in bits 12-19 and the fullmove number in bits 20-31. E3 is square 20, NO_SQUARE is 64.
  VALIDATE_CX(full_state().get_data() ==
              (ALL_RIGHTS_MASK | (20U << 5U) | (static_cast<unsigned>(HALFMOVE_CLOCK) << 12U) |
               (static_cast<unsigned>(FULLMOVE_NUMBER) << 20U)));
  VALIDATE_CX(BoardState{}.get_data() == ((1U << 4U) | (64U << 5U) | (1U << 20U)));
}

TEST(BoardStateTest, EachFieldIsReadBackWithoutTouchingTheOthers) {
  const BoardState state = full_state();

  EXPECT_EQ(state.get_side_to_move(), Color::BLACK);
  EXPECT_EQ(state.get_castling_rights(), ALL_RIGHTS_MASK);
  EXPECT_EQ(state.get_en_passant_square(), E3);
  EXPECT_EQ(state.get_halfmove_clock(), HALFMOVE_CLOCK);
  EXPECT_EQ(state.get_fullmove_number(), FULLMOVE_NUMBER);
}

TEST(BoardStateTest, SideToMoveCanBeSetAndFlipped) {
  BoardState state;

  state.set_side_to_move(Color::BLACK);
  EXPECT_EQ(state.get_side_to_move(), Color::BLACK);
  EXPECT_FALSE(state.is_white_to_move());

  state.toggle_side_to_move();
  EXPECT_EQ(state.get_side_to_move(), Color::WHITE);

  state.toggle_side_to_move();
  EXPECT_EQ(state.get_side_to_move(), Color::BLACK);
}

TEST(BoardStateTest, CastlingRightsAreOneBitEachInFenOrder) {
  for (const CastlingRight right : ALL_RIGHTS) {
    BoardState state;
    state.set_castling_right(right);

    EXPECT_TRUE(state.has_castling_right(right));
    EXPECT_EQ(state.get_castling_rights(), to_mask(right));

    state.unset_castling_right(right);
    EXPECT_FALSE(state.has_castling_right(right));
    EXPECT_EQ(state.get_castling_rights(), 0U);
  }
}

TEST(BoardStateTest, KeepCastlingRightsRemovesOnlyTheRightsMissingFromTheMask) {
  BoardState state = full_state();
  const auto kept =
      static_cast<std::uint8_t>(to_mask(CastlingRight::WHITE_QUEENSIDE) | to_mask(CastlingRight::BLACK_KINGSIDE));

  state.keep_castling_rights(kept);

  EXPECT_EQ(state.get_castling_rights(), kept);
  EXPECT_EQ(state.get_en_passant_square(), E3);  // The other fields are untouched
  EXPECT_EQ(state.get_halfmove_clock(), HALFMOVE_CLOCK);
}

TEST(BoardStateTest, KeepCastlingRightsNeverGrantsARight) {
  BoardState state;
  state.set_castling_right(CastlingRight::WHITE_KINGSIDE);

  state.keep_castling_rights(ALL_RIGHTS_MASK);

  EXPECT_EQ(state.get_castling_rights(), to_mask(CastlingRight::WHITE_KINGSIDE));
}

TEST(BoardStateTest, EveryEnPassantSquareRoundTrips) {
  BoardState state = full_state();
  for (int index = 0; index <= BOARD_SIZE; ++index) {  // BOARD_SIZE is NO_SQUARE
    const Square square(index, std::in_place);
    state.set_en_passant_square(square);

    ASSERT_EQ(state.get_en_passant_square(), square);
    ASSERT_EQ(state.get_halfmove_clock(), HALFMOVE_CLOCK);
  }
}

TEST(BoardStateTest, CountersHoldTheirWholeRange) {
  BoardState state = full_state();

  state.set_halfmove_clock(BoardState::MAX_HALFMOVE_CLOCK);
  state.set_fullmove_number(BoardState::MAX_FULLMOVE_NUMBER);

  EXPECT_EQ(state.get_halfmove_clock(), 255);
  EXPECT_EQ(state.get_fullmove_number(), 4095);
  EXPECT_EQ(state.get_en_passant_square(), E3);
  EXPECT_EQ(state.get_castling_rights(), ALL_RIGHTS_MASK);
}

TEST(BoardStateTest, AccessorsAreConstantExpressions) {
  VALIDATE_CX(full_state().get_side_to_move() == Color::BLACK);
  VALIDATE_CX(full_state().has_castling_right(CastlingRight::BLACK_QUEENSIDE));
  VALIDATE_CX(full_state().get_en_passant_square() == E3);
  VALIDATE_CX(full_state().get_halfmove_clock() == HALFMOVE_CLOCK);
  VALIDATE_CX(full_state().get_fullmove_number() == FULLMOVE_NUMBER);
  VALIDATE_CX(full_state() == full_state());
  VALIDATE_CX(full_state().is_same_position(full_state()));
  VALIDATE_CX(!BoardState{}.is_same_position(full_state()));
}

TEST(BoardStateTest, IdenticalStatesEqual) {
  EXPECT_TRUE(full_state() == full_state());
  EXPECT_FALSE(full_state() != full_state());
}

TEST(BoardStateTest, DifferentInAnyFieldUnequal) {
  const BoardState reference = full_state();

  BoardState side = reference;
  side.toggle_side_to_move();
  BoardState castling = reference;
  castling.unset_castling_right(CastlingRight::BLACK_KINGSIDE);
  BoardState en_passant = reference;
  en_passant.set_en_passant_square(NO_SQUARE);
  BoardState halfmove = reference;
  halfmove.set_halfmove_clock(reference.get_halfmove_clock() + 1);
  BoardState fullmove = reference;
  fullmove.set_fullmove_number(reference.get_fullmove_number() + 1);

  for (const BoardState& other : {side, castling, en_passant, halfmove, fullmove}) {
    EXPECT_NE(reference, other);
    EXPECT_NE(other, reference);
  }
}

TEST(BoardStateTest, SamePositionIgnoresOnlyTheMoveCounters) {
  const BoardState reference = full_state();

  BoardState counters = reference;
  counters.set_halfmove_clock(0);
  counters.set_fullmove_number(1);
  EXPECT_TRUE(reference.is_same_position(counters));
  EXPECT_NE(reference, counters);

  BoardState side = reference;
  side.toggle_side_to_move();
  BoardState castling = reference;
  castling.unset_castling_right(CastlingRight::WHITE_KINGSIDE);
  BoardState en_passant = reference;
  en_passant.set_en_passant_square(E6);
  EXPECT_FALSE(reference.is_same_position(side));
  EXPECT_FALSE(reference.is_same_position(castling));
  EXPECT_FALSE(reference.is_same_position(en_passant));
}

TEST(BoardStateDeathTest, SettingNoColorToMoveAsserts) {
  BoardState state;

  EXPECT_ASSERTION_FAILURE(state.set_side_to_move(Color::NO_COLOR), "Assertion.*is_valid.side.");
}

TEST(BoardStateDeathTest, NegativeHalfmoveClockAsserts) {
  BoardState state;

  EXPECT_ASSERTION_FAILURE(state.set_halfmove_clock(-1), "Assertion.*clock >= 0");
}

TEST(BoardStateDeathTest, HalfmoveClockAboveItsMaximumAsserts) {
  BoardState state;

  EXPECT_ASSERTION_FAILURE(state.set_halfmove_clock(BoardState::MAX_HALFMOVE_CLOCK + 1), "Assertion.*clock >= 0");
}

TEST(BoardStateDeathTest, FullmoveNumberZeroAsserts) {
  BoardState state;

  EXPECT_ASSERTION_FAILURE(state.set_fullmove_number(0), "Assertion.*number >= 1");
}

TEST(BoardStateDeathTest, FullmoveNumberAboveItsMaximumAsserts) {
  BoardState state;

  EXPECT_ASSERTION_FAILURE(state.set_fullmove_number(BoardState::MAX_FULLMOVE_NUMBER + 1), "Assertion.*number >= 1");
}

TEST(BoardStateDeathTest, EnPassantSquareTooLargeForItsFieldAsserts) {
  BoardState state;
  // The std::in_place constructor does not check the index: 128 does not fit the 7 bits of the en passant field
  const Square out_of_range(128, std::in_place);

  EXPECT_ASSERTION_FAILURE(state.set_en_passant_square(out_of_range), "Assertion.*value & ~mask");
}

}  // namespace bitbishop::testing
