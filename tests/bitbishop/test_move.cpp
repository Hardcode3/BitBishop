#include <gtest/gtest.h>

#include <array>
#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <regex>
#include <sstream>
#include <string>
#include <tuple>

namespace bitbishop::testing {

using namespace squares;
using namespace pieces;
using Flag = Move::Flag;

namespace {
bool is_uci_move(const std::string& move) {
  // Function-local static: built on first use, where a std::regex exception could be caught
  static const std::regex uci_move_regex("^[a-z1-8]{4,5}$");
  return std::regex_match(move, uci_move_regex);
}

/// Every flag a move can hold (6 and 7 are unused)
CX_INLINE std::array<Flag, 14> ALL_FLAGS = {
    Flag::QUIET,
    Flag::DOUBLE_PAWN_PUSH,
    Flag::KING_CASTLE,
    Flag::QUEEN_CASTLE,
    Flag::CAPTURE,
    Flag::EN_PASSANT,
    Flag::KNIGHT_PROMOTION,
    Flag::BISHOP_PROMOTION,
    Flag::ROOK_PROMOTION,
    Flag::QUEEN_PROMOTION,
    Flag::KNIGHT_PROMOTION_CAPTURE,
    Flag::BISHOP_PROMOTION_CAPTURE,
    Flag::ROOK_PROMOTION_CAPTURE,
    Flag::QUEEN_PROMOTION_CAPTURE,
};
}  // namespace

TEST(MoveTest, FitsIn16Bits) { EXPECT_EQ(sizeof(Move), 2U); }

TEST(MoveTest, PacksFromInLowBitsThenToThenFlag) {
  // E2 is square 12, E4 square 28, E7 square 52, F8 square 61
  VALIDATE_CX(Move::make_quiet(E2, E4).raw() == (12U | (28U << 6U)));
  VALIDATE_CX(Move::make_double_pawn_push(E2, E4).raw() == (12U | (28U << 6U) | (1U << 12U)));
  VALIDATE_CX(Move::make_promotion_capture(E7, F8, Piece::QUEEN).raw() == (52U | (61U << 6U) | (15U << 12U)));
  VALIDATE_CX(Move::make_capture(H8, H8).raw() == (63U | (63U << 6U) | (4U << 12U)));
}

TEST(MoveTest, EverySquarePairAndFlagRoundTrips) {
  for (int from = 0; from < BOARD_SIZE; ++from) {
    for (int to = 0; to < BOARD_SIZE; ++to) {
      for (const Flag flag : ALL_FLAGS) {
        const Move move(Square(from), Square(to), flag);

        ASSERT_EQ(move.from(), Square(from));
        ASSERT_EQ(move.to(), Square(to));
        ASSERT_EQ(move.flag(), flag);
        ASSERT_EQ(Move::from_raw(move.raw()), move);
      }
    }
  }
}

TEST(MoveTest, PredicatesFollowTheFlagBits) {
  for (const Flag flag : ALL_FLAGS) {
    const Move move(E4, E5, flag);
    const auto bits = static_cast<unsigned>(flag);

    EXPECT_EQ(move.is_capture(), (bits & 0x4U) != 0) << bits;
    EXPECT_EQ(move.is_promotion(), (bits & 0x8U) != 0) << bits;
    EXPECT_EQ(move.is_en_passant(), flag == Flag::EN_PASSANT) << bits;
    EXPECT_EQ(move.is_double_pawn_push(), flag == Flag::DOUBLE_PAWN_PUSH) << bits;
    EXPECT_EQ(move.is_castling(), flag == Flag::KING_CASTLE || flag == Flag::QUEEN_CASTLE) << bits;
  }
}

TEST(MoveTest, ValueInitializedMoveIsTheNullMove) {
  const Move move{};

  EXPECT_EQ(move, Move::null());
  EXPECT_TRUE(move.is_null());
  EXPECT_EQ(move.raw(), 0U);
  EXPECT_EQ(move.from(), A1);
  EXPECT_EQ(move.to(), A1);
  EXPECT_EQ(move.flag(), Flag::QUIET);
  EXPECT_FALSE(move.promotion().is_valid());
  EXPECT_FALSE(move.is_capture());
  EXPECT_FALSE(move.is_en_passant());
  EXPECT_FALSE(move.is_castling());
}

TEST(MoveTest, OnlyTheNullMoveIsNull) {
  EXPECT_FALSE(Move::make_quiet(A1, A2).is_null());
  EXPECT_FALSE(Move::make_quiet(A2, A1).is_null());
  EXPECT_FALSE(Move::make_capture(A1, A1).is_null());
}

TEST(MoveTest, NullMoveIsWritten0000) { EXPECT_EQ(Move::null().to_uci(), "0000"); }

TEST(MoveTest, NormalMoveWithoutCapture) {
  const Move move = Move::make_quiet(E3, E4);

  EXPECT_EQ(move.from(), E3);
  EXPECT_EQ(move.to(), E4);
  EXPECT_EQ(move.flag(), Flag::QUIET);
  EXPECT_FALSE(move.promotion().is_valid());
  EXPECT_FALSE(move.is_capture());
  EXPECT_FALSE(move.is_en_passant());
  EXPECT_FALSE(move.is_castling());
  EXPECT_FALSE(move.is_double_pawn_push());
}

TEST(MoveTest, NormalMoveWithCapture) {
  const Move move = Move::make_capture(D4, E5);

  EXPECT_EQ(move.from(), D4);
  EXPECT_EQ(move.to(), E5);
  EXPECT_EQ(move.flag(), Flag::CAPTURE);
  EXPECT_FALSE(move.promotion().is_valid());
  EXPECT_TRUE(move.is_capture());
  EXPECT_FALSE(move.is_en_passant());
  EXPECT_FALSE(move.is_castling());
}

TEST(MoveTest, DoublePawnPush) {
  const Move move = Move::make_double_pawn_push(E2, E4);

  EXPECT_EQ(move.from(), E2);
  EXPECT_EQ(move.to(), E4);
  EXPECT_EQ(move.flag(), Flag::DOUBLE_PAWN_PUSH);
  EXPECT_TRUE(move.is_double_pawn_push());
  EXPECT_FALSE(move.is_capture());
  EXPECT_FALSE(move.promotion().is_valid());
}

TEST(MoveTest, PromotionMoveWithoutCapture) {
  const Move move = Move::make_promotion(E7, E8, Piece::QUEEN);

  EXPECT_EQ(move.from(), E7);
  EXPECT_EQ(move.to(), E8);
  EXPECT_EQ(move.flag(), Flag::QUEEN_PROMOTION);
  EXPECT_TRUE(move.is_promotion());
  EXPECT_EQ(move.promotion_type(), Piece::QUEEN);
  EXPECT_EQ(move.promotion(), WHITE_QUEEN);
  EXPECT_FALSE(move.is_capture());
  EXPECT_FALSE(move.is_en_passant());
  EXPECT_FALSE(move.is_castling());
}

TEST(MoveTest, PromotionMoveWithCapture) {
  const Move move = Move::make_promotion_capture(D2, E1, Piece::KNIGHT);

  EXPECT_EQ(move.from(), D2);
  EXPECT_EQ(move.to(), E1);
  EXPECT_EQ(move.flag(), Flag::KNIGHT_PROMOTION_CAPTURE);
  EXPECT_TRUE(move.is_promotion());
  EXPECT_EQ(move.promotion(), BLACK_KNIGHT);
  EXPECT_TRUE(move.is_capture());
  EXPECT_FALSE(move.is_en_passant());
  EXPECT_FALSE(move.is_castling());
}

TEST(MoveTest, EveryPromotionTypeHasItsFlag) {
  const std::array<std::tuple<Piece::Type, Flag, Flag>, 4> expected = {
      {
          {Piece::KNIGHT, Flag::KNIGHT_PROMOTION, Flag::KNIGHT_PROMOTION_CAPTURE},
          {Piece::BISHOP, Flag::BISHOP_PROMOTION, Flag::BISHOP_PROMOTION_CAPTURE},
          {Piece::ROOK, Flag::ROOK_PROMOTION, Flag::ROOK_PROMOTION_CAPTURE},
          {Piece::QUEEN, Flag::QUEEN_PROMOTION, Flag::QUEEN_PROMOTION_CAPTURE},
      },
  };

  for (const auto& [type, quiet_flag, capture_flag] : expected) {
    const Move quiet = Move::make_promotion(B7, B8, type);
    const Move capture = Move::make_promotion_capture(B7, A8, type);

    EXPECT_EQ(quiet.flag(), quiet_flag) << Piece::name(type);
    EXPECT_EQ(capture.flag(), capture_flag) << Piece::name(type);
    EXPECT_EQ(quiet.promotion_type(), type) << Piece::name(type);
    EXPECT_EQ(capture.promotion_type(), type) << Piece::name(type);
  }
}

TEST(MoveTest, PromotionColorFollowsTheDestinationRank) {
  EXPECT_EQ(Move::make_promotion(A7, A8, Piece::ROOK).promotion(), WHITE_ROOK);
  EXPECT_EQ(Move::make_promotion(A2, A1, Piece::ROOK).promotion(), BLACK_ROOK);
  EXPECT_EQ(Move::make_promotion_capture(G7, H8, Piece::BISHOP).promotion(), WHITE_BISHOP);
  EXPECT_EQ(Move::make_promotion_capture(G2, H1, Piece::BISHOP).promotion(), BLACK_BISHOP);
}

TEST(MoveTest, NonPromotionHasNoPromotionPiece) {
  for (const Flag flag :
       {Flag::QUIET, Flag::DOUBLE_PAWN_PUSH, Flag::KING_CASTLE, Flag::QUEEN_CASTLE, Flag::CAPTURE, Flag::EN_PASSANT}) {
    const Move move(E7, E8, flag);

    EXPECT_FALSE(move.is_promotion());
    EXPECT_EQ(move.promotion_type(), Piece::NO_TYPE);
    EXPECT_EQ(move.promotion(), NO_PIECE);
  }
}

TEST(MoveTest, EnPassantMove) {
  const Move move = Move::make_en_passant(E5, D6);

  EXPECT_EQ(move.from(), E5);
  EXPECT_EQ(move.to(), D6);
  EXPECT_EQ(move.flag(), Flag::EN_PASSANT);
  EXPECT_FALSE(move.promotion().is_valid());
  EXPECT_TRUE(move.is_capture());
  EXPECT_TRUE(move.is_en_passant());
  EXPECT_FALSE(move.is_castling());
}

TEST(MoveTest, CastlingMove) {
  const Move move = Move::make_castling(E1, G1);

  EXPECT_EQ(move.from(), E1);
  EXPECT_EQ(move.to(), G1);
  EXPECT_FALSE(move.promotion().is_valid());
  EXPECT_FALSE(move.is_capture());
  EXPECT_FALSE(move.is_en_passant());
  EXPECT_TRUE(move.is_castling());
}

TEST(MoveTest, CastlingSideIsInTheFlag) {
  EXPECT_EQ(Move::make_castling(E1, G1).flag(), Flag::KING_CASTLE);
  EXPECT_EQ(Move::make_castling(E8, G8).flag(), Flag::KING_CASTLE);
  EXPECT_EQ(Move::make_castling(E1, C1).flag(), Flag::QUEEN_CASTLE);
  EXPECT_EQ(Move::make_castling(E8, C8).flag(), Flag::QUEEN_CASTLE);
}

TEST(MoveTest, FactoriesAreConstantExpressions) {
  VALIDATE_CX(Move::make_quiet(E2, E4).to() == E4);
  VALIDATE_CX(Move::make_capture(D4, E5).is_capture());
  VALIDATE_CX(Move::make_double_pawn_push(D7, D5).is_double_pawn_push());
  VALIDATE_CX(Move::make_promotion(E2, E1, Piece::QUEEN).promotion() == BLACK_QUEEN);
  VALIDATE_CX(Move::make_en_passant(E4, D3).is_en_passant());
  VALIDATE_CX(Move::make_castling(E8, C8).is_castling());
  VALIDATE_CX(Move::null().is_null());
}

TEST(MoveTest, ToUciStringRegularMove) {
  const Move move = Move::make_quiet(D4, E5);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "d4e5");
}

TEST(MoveTest, ToUciStringQueenPromotion) {
  const Move move = Move::make_promotion(E7, E8, Piece::QUEEN);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "e7e8q");
}

TEST(MoveTest, ToUciStringRookPromotion) {
  const Move move = Move::make_promotion(E7, E8, Piece::ROOK);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "e7e8r");
}

TEST(MoveTest, ToUciStringBishopPromotion) {
  const Move move = Move::make_promotion(E7, E8, Piece::BISHOP);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "e7e8b");
}

TEST(MoveTest, ToUciStringKnightPromotion) {
  const Move move = Move::make_promotion(E7, E8, Piece::KNIGHT);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "e7e8n");
}

TEST(MoveTest, ToUciStringBlackPromotionIsLowercaseToo) {
  EXPECT_EQ(Move::make_promotion_capture(B2, A1, Piece::QUEEN).to_uci(), "b2a1q");
}

TEST(MoveTest, EqualWhenEveryFieldIsEqual) {
  EXPECT_EQ(Move::make_quiet(E2, E4), Move::make_quiet(E2, E4));
  EXPECT_EQ(Move::make_capture(D4, E5), Move::make_capture(D4, E5));
  EXPECT_EQ(Move::make_promotion_capture(E7, E8, Piece::QUEEN), Move::make_promotion_capture(E7, E8, Piece::QUEEN));
  EXPECT_EQ(Move::make_en_passant(E5, D6), Move::make_en_passant(E5, D6));
  EXPECT_EQ(Move::make_castling(E1, G1), Move::make_castling(E1, G1));
}

TEST(MoveTest, DifferentWhenOneFieldDiffers) {
  const Move reference = Move::make_quiet(E2, E4);

  EXPECT_NE(reference, Move::make_quiet(D2, E4));                   // from
  EXPECT_NE(reference, Move::make_quiet(E2, E3));                   // to
  EXPECT_NE(reference, Move::make_capture(E2, E4));                 // capture
  EXPECT_NE(reference, Move::make_double_pawn_push(E2, E4));        // double pawn push
  EXPECT_NE(reference, Move(E2, E4, Flag::EN_PASSANT));             // en passant
  EXPECT_NE(reference, Move(E2, E4, Flag::KING_CASTLE));            // castling
  EXPECT_NE(reference, Move::make_promotion(E2, E4, Piece::ROOK));  // promotion
}

TEST(MoveTest, DifferentPromotionPiecesAreDifferentMoves) {
  EXPECT_NE(Move::make_promotion(E7, E8, Piece::QUEEN), Move::make_promotion(E7, E8, Piece::KNIGHT));
}

TEST(MoveTest, SameSquaresWithDifferentFlagsAreDifferentMoves) {
  EXPECT_NE(Move::make_capture(E4, D5), Move::make_quiet(E4, D5));
}

TEST(MoveTest, StreamOperatorWritesUciNotation) {
  std::ostringstream out;
  out << Move::make_quiet(E2, E4) << " " << Move::make_promotion(E7, E8, Piece::QUEEN) << " "
      << Move::make_castling(E8, C8);

  EXPECT_EQ(out.str(), "e2e4 e7e8q e8c8");
}

TEST(MoveDeathTest, NoSquareAsOriginAsserts) {
  EXPECT_ASSERTION_FAILURE(std::ignore = Move::make_quiet(NO_SQUARE, E4), "Assertion.*from.is_valid");
}

TEST(MoveDeathTest, NoSquareAsDestinationAsserts) {
  EXPECT_ASSERTION_FAILURE(std::ignore = Move::make_quiet(E2, NO_SQUARE), "Assertion.*from.is_valid");
}

TEST(MoveDeathTest, PromotionToAKingAsserts) {
  EXPECT_ASSERTION_FAILURE(std::ignore = Move::make_promotion(E7, E8, Piece::KING), "Assertion.*is_promotion");
}

}  // namespace bitbishop::testing
