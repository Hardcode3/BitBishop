#include <gtest/gtest.h>

#include <array>
#include <bitbishop/constants.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>

namespace bitbishop::testing {

using namespace squares;
using namespace pieces;

namespace {
bool is_uci_move(const std::string& move) {
  // Function-local static: built on first use, where a std::regex exception could be caught
  static const std::regex uci_move_regex("^[a-z1-8]{4,5}$");
  return std::regex_match(move, uci_move_regex);
}
}  // namespace

TEST(MoveTest, DefaultConstructedMoveHasNoSquaresAndNoFlags) {
  const Move move{};

  EXPECT_FALSE(move.from.is_valid());
  EXPECT_FALSE(move.to.is_valid());
  EXPECT_FALSE(move.promotion.is_valid());
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, NormalMoveWithoutCapture) {
  const Square from = E2;
  const Square to = E4;

  const Move move = Move::make(from, to);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  EXPECT_FALSE(move.promotion.is_valid());
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, NormalMoveWithCapture) {
  const Square from = D4;
  const Square to = E5;

  const Move move = Move::make(from, to, true);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  EXPECT_FALSE(move.promotion.is_valid());
  EXPECT_TRUE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, PromotionMoveWithoutCapture) {
  const Square from = E7;
  const Square to = E8;

  const Move move = Move::make_promotion(from, to, WHITE_QUEEN);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  ASSERT_TRUE(move.promotion.is_valid());
  EXPECT_EQ(move.promotion, WHITE_QUEEN);
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, PromotionMoveWithCapture) {
  const Square from = D7;
  const Square to = E8;

  const Move move = Move::make_promotion(from, to, BLACK_KNIGHT, true);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  ASSERT_TRUE(move.promotion.is_valid());
  EXPECT_EQ(move.promotion, BLACK_KNIGHT);
  EXPECT_TRUE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, EnPassantMove) {
  const Square from = E5;
  const Square to = D6;

  const Move move = Move::make_en_passant(from, to);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  EXPECT_FALSE(move.promotion.is_valid());
  EXPECT_TRUE(move.is_capture);
  EXPECT_TRUE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, CastlingMove) {
  const Square from = E1;
  const Square to = G1;  // kingside castling

  const Move move = Move::make_castling(from, to);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  EXPECT_FALSE(move.promotion.is_valid());
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_TRUE(move.is_castling);
}

TEST(MoveTest, ToUciStringRegularMove) {
  const Move move = Move::make(D4, E5);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "d4e5");
}

TEST(MoveTest, ToUciStringQueenPromotion) {
  const Move move = Move::make_promotion(E7, E8, WHITE_QUEEN, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "e7e8q");
}

TEST(MoveTest, ToUciStringRookPromotion) {
  const Move move = Move::make_promotion(E7, E8, WHITE_ROOK, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "e7e8r");
}

TEST(MoveTest, ToUciStringBishopPromotion) {
  const Move move = Move::make_promotion(E7, E8, WHITE_BISHOP, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "e7e8b");
}

TEST(MoveTest, ToUciStringKnightPromotion) {
  const Move move = Move::make_promotion(E7, E8, WHITE_KNIGHT, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "e7e8n");
}

TEST(MoveTest, ToUciStringInvalidPromotionPieceDiscardsPromotionChar) {
  // Invalid promotion, cannot promote to a pawn
  const Move move = Move::make_promotion(E7, E8, WHITE_PAWN, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(is_uci_move(res));
  EXPECT_EQ(res, "e7e8");
}

TEST(MoveTest, FromUciRegularMove) {
  const Move move = Move::from_uci("e2e4");

  EXPECT_EQ(move.from, E2);
  EXPECT_EQ(move.to, E4);
  EXPECT_FALSE(move.promotion.is_valid());
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, FromUciWhiteKingsideCastlingMove) {
  const std::array<Move, 4> castling_moves = {
      Move::from_uci("e1g1"),
      Move::from_uci("e1c1"),
      Move::from_uci("e8g8"),
      Move::from_uci("e8c8"),
  };

  for (const Move& move : castling_moves) {
    EXPECT_EQ(move.from.file(), FILE_E_IND);
    EXPECT_TRUE((move.to.file() == FILE_C_IND) || (move.to.file() == FILE_G_IND));
    EXPECT_FALSE(move.promotion.is_valid());
    EXPECT_FALSE(move.is_capture);
    EXPECT_FALSE(move.is_en_passant);
    EXPECT_TRUE(move.is_castling);
  }
}

TEST(MoveTest, FromUciKingMoveFromCastlingSquareIsNotCastling) {
  for (const char* uci : {"e1e2", "e1f1", "e8e7", "e8d8"}) {
    const Move move = Move::from_uci(uci);
    EXPECT_FALSE(move.is_castling) << uci;
  }
}

TEST(MoveTest, FromUciCastlingMoveWithPromotionThrows) {
  EXPECT_THROW(std::ignore = Move::from_uci("e8g8p"), std::runtime_error);
}

TEST(MoveTest, FromUciPromotionWhite) {
  const Move move = Move::from_uci("e7e8q");

  EXPECT_EQ(move.from, E7);
  EXPECT_EQ(move.to, E8);
  ASSERT_TRUE(move.promotion.is_valid());
  EXPECT_EQ(move.promotion.type(), Piece::Type::QUEEN);
  EXPECT_TRUE(move.promotion.is_white());
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, FromUciPromotionBlack) {
  const Move move = Move::from_uci("a2a1n");

  EXPECT_EQ(move.from, A2);
  EXPECT_EQ(move.to, A1);
  ASSERT_TRUE(move.promotion.is_valid());
  EXPECT_EQ(move.promotion.type(), Piece::Type::KNIGHT);
  EXPECT_TRUE(move.promotion.is_black());
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, FromUciInvalidLengthThrows) {
  EXPECT_THROW(std::ignore = Move::from_uci("e2e"), std::runtime_error);
  EXPECT_THROW(std::ignore = Move::from_uci("e2e4q1"), std::runtime_error);
}

TEST(MoveTest, FromUciInvalidPromotionPieceThrows) {
  EXPECT_THROW(std::ignore = Move::from_uci("e7e8p"), std::runtime_error);
}

TEST(MoveTest, FromUciInvalidPromotionRankThrows) {
  EXPECT_THROW(std::ignore = Move::from_uci("e2e4q"), std::runtime_error);
}
TEST(MoveTest, EqualWhenEveryFieldIsEqual) {
  EXPECT_EQ(Move::make(E2, E4), Move::make(E2, E4));
  EXPECT_EQ(Move::make(D4, E5, true), Move::make(D4, E5, true));
  EXPECT_EQ(Move::make_promotion(E7, E8, WHITE_QUEEN, true), Move::make_promotion(E7, E8, WHITE_QUEEN, true));
  EXPECT_EQ(Move::make_en_passant(E5, D6), Move::make_en_passant(E5, D6));
  EXPECT_EQ(Move::make_castling(E1, G1), Move::make_castling(E1, G1));
}

TEST(MoveTest, DifferentWhenOneFieldDiffers) {
  const Move reference = Move::make(E2, E4);

  Move other_from = reference;
  other_from.from = D2;
  Move other_to = reference;
  other_to.to = E3;
  Move other_promotion = reference;
  other_promotion.promotion = WHITE_QUEEN;
  Move other_capture = reference;
  other_capture.is_capture = true;
  Move other_en_passant = reference;
  other_en_passant.is_en_passant = true;
  Move other_castling = reference;
  other_castling.is_castling = true;

  EXPECT_NE(reference, other_from);
  EXPECT_NE(reference, other_to);
  EXPECT_NE(reference, other_promotion);
  EXPECT_NE(reference, other_capture);
  EXPECT_NE(reference, other_en_passant);
  EXPECT_NE(reference, other_castling);
}

TEST(MoveTest, DifferentPromotionPiecesAreDifferentMoves) {
  EXPECT_NE(Move::make_promotion(E7, E8, WHITE_QUEEN, false), Move::make_promotion(E7, E8, WHITE_KNIGHT, false));
}

TEST(MoveTest, SameSquaresWithDifferentFlagsAreDifferentMoves) {
  // A capture and a quiet move between the same squares, as Move::from_uci() builds them without a position
  EXPECT_NE(Move::make(E4, D5, true), Move::from_uci("e4d5"));
}

TEST(MoveTest, StreamOperatorWritesUciNotation) {
  std::ostringstream out;
  out << Move::make(E2, E4) << " " << Move::make_promotion(E7, E8, WHITE_QUEEN, false) << " "
      << Move::make_castling(E8, C8);

  EXPECT_EQ(out.str(), "e2e4 e7e8q e8c8");
}
}  // namespace bitbishop::testing