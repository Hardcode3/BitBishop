#include <gtest/gtest.h>

#include <bitbishop/move.hpp>
#include <regex>

namespace bitbishop::testing {

using namespace squares;
using namespace pieces;

namespace {
const std::regex uci_move_regex("^[a-z1-8]{4,5}$");
}

TEST(MoveTest, DefaultConstructedMoveIsA1A1WithoutFlags) {
  const Move move{};

  EXPECT_EQ(move.from, A1);
  EXPECT_EQ(move.to, A1);
  EXPECT_FALSE(move.promotion.has_value());
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, NormalMove_NoCapture) {
  Square from = E2;
  Square to = E4;

  Move move = Move::make(from, to);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  EXPECT_FALSE(move.promotion.has_value());
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, NormalMove_WithCapture) {
  Square from = D4;
  Square to = E5;

  Move move = Move::make(from, to, true);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  EXPECT_FALSE(move.promotion.has_value());
  EXPECT_TRUE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, PromotionMove_NoCapture) {
  Square from = E7;
  Square to = E8;

  Move move = Move::make_promotion(from, to, WHITE_QUEEN);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  ASSERT_TRUE(move.promotion.has_value());
  EXPECT_EQ(move.promotion.value(), WHITE_QUEEN);
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, PromotionMove_WithCapture) {
  Square from = D7;
  Square to = E8;

  Move move = Move::make_promotion(from, to, BLACK_KNIGHT, true);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  ASSERT_TRUE(move.promotion.has_value());
  EXPECT_EQ(move.promotion.value(), BLACK_KNIGHT);
  EXPECT_TRUE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, EnPassantMove) {
  Square from = E5;
  Square to = D6;

  Move move = Move::make_en_passant(from, to);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  EXPECT_FALSE(move.promotion.has_value());
  EXPECT_TRUE(move.is_capture);
  EXPECT_TRUE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, CastlingMove) {
  Square from = E1;
  Square to = G1;  // kingside castling

  Move move = Move::make_castling(from, to);

  EXPECT_EQ(move.from, from);
  EXPECT_EQ(move.to, to);
  EXPECT_FALSE(move.promotion.has_value());
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_TRUE(move.is_castling);
}

TEST(MoveTest, ToUciStringRegularMove) {
  Move move = Move::make(D4, E5);

  const std::string res = move.to_uci();

  EXPECT_TRUE(std::regex_match(res, uci_move_regex));
  EXPECT_EQ(res, "d4e5");
}

TEST(MoveTest, ToUciStringQueenPromotion) {
  Move move = Move::make_promotion(E7, E8, WHITE_QUEEN, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(std::regex_match(res, uci_move_regex));
  EXPECT_EQ(res, "e7e8q");
}

TEST(MoveTest, ToUciStringRookPromotion) {
  Move move = Move::make_promotion(E7, E8, WHITE_ROOK, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(std::regex_match(res, uci_move_regex));
  EXPECT_EQ(res, "e7e8r");
}

TEST(MoveTest, ToUciStringBishopPromotion) {
  Move move = Move::make_promotion(E7, E8, WHITE_BISHOP, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(std::regex_match(res, uci_move_regex));
  EXPECT_EQ(res, "e7e8b");
}

TEST(MoveTest, ToUciStringKnightPromotion) {
  Move move = Move::make_promotion(E7, E8, WHITE_KNIGHT, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(std::regex_match(res, uci_move_regex));
  EXPECT_EQ(res, "e7e8n");
}

TEST(MoveTest, ToUciStringInvalidPromotionPieceDiscardsPromotionChar) {
  // Invalid promotion, cannot promote to a pawn
  Move move = Move::make_promotion(E7, E8, WHITE_PAWN, false);

  const std::string res = move.to_uci();

  EXPECT_TRUE(std::regex_match(res, uci_move_regex));
  EXPECT_EQ(res, "e7e8");
}

TEST(MoveTest, FromUciRegularMove) {
  Move move = Move::from_uci("e2e4");

  EXPECT_EQ(move.from, E2);
  EXPECT_EQ(move.to, E4);
  EXPECT_FALSE(move.promotion.has_value());
  EXPECT_FALSE(move.is_capture);
  EXPECT_FALSE(move.is_en_passant);
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, FromUciWhiteKingsideCastlingMove) {
  std::array<Move, 4> castling_moves = {
      Move::from_uci("e1g1"),
      Move::from_uci("e1c1"),
      Move::from_uci("e8g8"),
      Move::from_uci("e8c8"),
  };

  for (const Move& move : castling_moves) {
    EXPECT_EQ(move.from.file(), FILE_E_IND);
    EXPECT_TRUE((move.to.file() == FILE_C_IND) || (move.to.file() == FILE_G_IND));
    EXPECT_FALSE(move.promotion.has_value());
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
  Move move = Move::from_uci("e7e8q");

  EXPECT_EQ(move.from, E7);
  EXPECT_EQ(move.to, E8);
  ASSERT_TRUE(move.promotion.has_value());
  EXPECT_EQ(move.promotion->type(), Piece::Type::QUEEN);
  EXPECT_TRUE(move.promotion->is_white());
  EXPECT_FALSE(move.is_castling);
}

TEST(MoveTest, FromUciPromotionBlack) {
  Move move = Move::from_uci("a2a1n");

  EXPECT_EQ(move.from, A2);
  EXPECT_EQ(move.to, A1);
  ASSERT_TRUE(move.promotion.has_value());
  EXPECT_EQ(move.promotion->type(), Piece::Type::KNIGHT);
  EXPECT_TRUE(move.promotion->is_black());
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

}  // namespace bitbishop::testing