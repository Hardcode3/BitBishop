#include <gtest/gtest.h>

#include <bitbishop/color.hpp>
#include <bitbishop/helpers/moves.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/pawn_moves.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cstddef>
#include <utility>
#include <vector>

namespace bitbishop::testing {
namespace {

using namespace movegen;
/**
 * @brief Test fixture for pawn promotion move generation.
 *
 * Provides a clean move list for each test case.
 */
class PawnPromotionTest : public ::testing::Test {
 protected:
  // The TEST_F bodies, subclasses of the fixture, use it (misc- and cppcoreguidelines- checks)
  // NOLINTNEXTLINE(*-non-private-member-variables-in-classes)
  MoveList moves;

  void SetUp() override { moves.clear(); }

  void TearDown() override { moves.clear(); }
};

/**
 * @test Verifies White promotion generates exactly 4 moves (Q, R, B, N).
 */
TEST_F(PawnPromotionTest, WhitePromotionAdds4Moves) {
  const Square from = squares::E7;
  const Square to = squares::E8;

  add_pawn_promotions(moves, from, to, Color::WHITE, false);

  EXPECT_EQ(moves.size(), 4);
}

/**
 * @test Verifies White promotion includes all four piece types.
 */
TEST_F(PawnPromotionTest, WhitePromotionContainsAllPieces) {
  const Square from = squares::E7;
  const Square to = squares::E8;

  add_pawn_promotions(moves, from, to, Color::WHITE, false);

  ASSERT_EQ(moves.size(), 4);

  EXPECT_EQ(count_promotions_to(moves, pieces::WHITE_QUEEN), 1);
  EXPECT_EQ(count_promotions_to(moves, pieces::WHITE_ROOK), 1);
  EXPECT_EQ(count_promotions_to(moves, pieces::WHITE_BISHOP), 1);
  EXPECT_EQ(count_promotions_to(moves, pieces::WHITE_KNIGHT), 1);
}

/**
 * @test Verifies White promotion generates correct move objects for each piece type.
 */
TEST_F(PawnPromotionTest, WhitePromotionContainsSpecificMoves) {
  const Square from = squares::E7;
  const Square to = squares::E8;

  add_pawn_promotions(moves, from, to, Color::WHITE, false);

  const Move queen_promo = {.from = from, .to = to, .promotion = pieces::WHITE_QUEEN};
  const Move rook_promo = {.from = from, .to = to, .promotion = pieces::WHITE_ROOK};
  const Move bishop_promo = {.from = from, .to = to, .promotion = pieces::WHITE_BISHOP};
  const Move knight_promo = {.from = from, .to = to, .promotion = pieces::WHITE_KNIGHT};

  EXPECT_TRUE(contains_move(moves, queen_promo));
  EXPECT_TRUE(contains_move(moves, rook_promo));
  EXPECT_TRUE(contains_move(moves, bishop_promo));
  EXPECT_TRUE(contains_move(moves, knight_promo));
}

/**
 * @test Verifies all White promotion moves have correct source and destination squares.
 */
TEST_F(PawnPromotionTest, WhitePromotionHasCorrectSquares) {
  const Square from = squares::A7;
  const Square to = squares::A8;

  add_pawn_promotions(moves, from, to, Color::WHITE, false);

  ASSERT_EQ(moves.size(), 4);

  for (const auto& move : moves) {
    EXPECT_EQ(move.from, from);
    EXPECT_EQ(move.to, to);
  }
}

/**
 * @test Verifies White non-capture promotions have correct flags.
 */
TEST_F(PawnPromotionTest, WhitePromotionNonCaptureFlags) {
  const Square from = squares::E7;
  const Square to = squares::E8;

  add_pawn_promotions(moves, from, to, Color::WHITE, false);

  ASSERT_EQ(moves.size(), 4);

  for (const auto& move : moves) {
    EXPECT_FALSE(move.is_capture);
    EXPECT_FALSE(move.is_en_passant);
    EXPECT_FALSE(move.is_castling);
    EXPECT_TRUE(move.promotion.is_valid());
  }
}

/**
 * @test Verifies White capture promotions have is_capture flag set.
 */
TEST_F(PawnPromotionTest, WhitePromotionCaptureFlags) {
  const Square from = squares::E7;
  const Square to = squares::F8;

  add_pawn_promotions(moves, from, to, Color::WHITE, true);

  ASSERT_EQ(moves.size(), 4);

  for (const auto& move : moves) {
    EXPECT_TRUE(move.is_capture);
    EXPECT_FALSE(move.is_en_passant);
    EXPECT_FALSE(move.is_castling);
    EXPECT_TRUE(move.promotion.is_valid());
  }
}

/**
 * @test Verifies White capture promotions generate correct move objects.
 */
TEST_F(PawnPromotionTest, WhitePromotionCaptureContainsSpecificMoves) {
  const Square from = squares::E7;
  const Square to = squares::F8;

  add_pawn_promotions(moves, from, to, Color::WHITE, true);

  const Move queen_promo = {.from = from, .to = to, .promotion = pieces::WHITE_QUEEN, .is_capture = true};
  const Move rook_promo = {.from = from, .to = to, .promotion = pieces::WHITE_ROOK, .is_capture = true};
  const Move bishop_promo = {.from = from, .to = to, .promotion = pieces::WHITE_BISHOP, .is_capture = true};
  const Move knight_promo = {.from = from, .to = to, .promotion = pieces::WHITE_KNIGHT, .is_capture = true};

  EXPECT_TRUE(contains_move(moves, queen_promo));
  EXPECT_TRUE(contains_move(moves, rook_promo));
  EXPECT_TRUE(contains_move(moves, bishop_promo));
  EXPECT_TRUE(contains_move(moves, knight_promo));
}

/**
 * @test Verifies Black promotion generates exactly 4 moves (q, r, b, n).
 */
TEST_F(PawnPromotionTest, BlackPromotionAdds4Moves) {
  const Square from = squares::A2;
  const Square to = squares::A1;

  add_pawn_promotions(moves, from, to, Color::BLACK, false);

  EXPECT_EQ(moves.size(), 4);
}

/**
 * @test Verifies Black promotion includes all four piece types.
 */
TEST_F(PawnPromotionTest, BlackPromotionContainsAllPieces) {
  const Square from = squares::A2;
  const Square to = squares::A1;

  add_pawn_promotions(moves, from, to, Color::BLACK, false);

  ASSERT_EQ(moves.size(), 4);

  EXPECT_EQ(count_promotions_to(moves, pieces::BLACK_QUEEN), 1);
  EXPECT_EQ(count_promotions_to(moves, pieces::BLACK_ROOK), 1);
  EXPECT_EQ(count_promotions_to(moves, pieces::BLACK_BISHOP), 1);
  EXPECT_EQ(count_promotions_to(moves, pieces::BLACK_KNIGHT), 1);
}

/**
 * @test Verifies Black promotion generates correct move objects for each piece type.
 */
TEST_F(PawnPromotionTest, BlackPromotionContainsSpecificMoves) {
  const Square from = squares::E2;
  const Square to = squares::E1;

  add_pawn_promotions(moves, from, to, Color::BLACK, false);

  const Move queen_promo = {.from = from, .to = to, .promotion = pieces::BLACK_QUEEN};
  const Move rook_promo = {.from = from, .to = to, .promotion = pieces::BLACK_ROOK};
  const Move bishop_promo = {.from = from, .to = to, .promotion = pieces::BLACK_BISHOP};
  const Move knight_promo = {.from = from, .to = to, .promotion = pieces::BLACK_KNIGHT};

  EXPECT_TRUE(contains_move(moves, queen_promo));
  EXPECT_TRUE(contains_move(moves, rook_promo));
  EXPECT_TRUE(contains_move(moves, bishop_promo));
  EXPECT_TRUE(contains_move(moves, knight_promo));
}

/**
 * @test Verifies all Black promotion moves have correct source and destination squares.
 */
TEST_F(PawnPromotionTest, BlackPromotionHasCorrectSquares) {
  const Square from = squares::H2;
  const Square to = squares::H1;

  add_pawn_promotions(moves, from, to, Color::BLACK, false);

  ASSERT_EQ(moves.size(), 4);

  for (const auto& move : moves) {
    EXPECT_EQ(move.from, from);
    EXPECT_EQ(move.to, to);
  }
}

/**
 * @test Verifies Black non-capture promotions have correct flags.
 */
TEST_F(PawnPromotionTest, BlackPromotionNonCaptureFlags) {
  const Square from = squares::E2;
  const Square to = squares::E1;

  add_pawn_promotions(moves, from, to, Color::BLACK, false);

  ASSERT_EQ(moves.size(), 4);

  for (const auto& move : moves) {
    EXPECT_FALSE(move.is_capture);
    EXPECT_FALSE(move.is_en_passant);
    EXPECT_FALSE(move.is_castling);
    EXPECT_TRUE(move.promotion.is_valid());
  }
}

/**
 * @test Verifies Black capture promotions have is_capture flag set.
 */
TEST_F(PawnPromotionTest, BlackPromotionCaptureFlags) {
  const Square from = squares::E2;
  const Square to = squares::D1;

  add_pawn_promotions(moves, from, to, Color::BLACK, true);

  ASSERT_EQ(moves.size(), 4);

  for (const auto& move : moves) {
    EXPECT_TRUE(move.is_capture);
    EXPECT_FALSE(move.is_en_passant);
    EXPECT_FALSE(move.is_castling);
    EXPECT_TRUE(move.promotion.is_valid());
  }
}

/**
 * @test Verifies Black capture promotions generate correct move objects.
 */
TEST_F(PawnPromotionTest, BlackPromotionCaptureContainsSpecificMoves) {
  const Square from = squares::E2;
  const Square to = squares::D1;

  add_pawn_promotions(moves, from, to, Color::BLACK, true);

  const Move queen_promo = {.from = from, .to = to, .promotion = pieces::BLACK_QUEEN, .is_capture = true};
  const Move rook_promo = {.from = from, .to = to, .promotion = pieces::BLACK_ROOK, .is_capture = true};
  const Move bishop_promo = {.from = from, .to = to, .promotion = pieces::BLACK_BISHOP, .is_capture = true};
  const Move knight_promo = {.from = from, .to = to, .promotion = pieces::BLACK_KNIGHT, .is_capture = true};

  EXPECT_TRUE(contains_move(moves, queen_promo));
  EXPECT_TRUE(contains_move(moves, rook_promo));
  EXPECT_TRUE(contains_move(moves, bishop_promo));
  EXPECT_TRUE(contains_move(moves, knight_promo));
}

/**
 * @test Verifies promotions are appended to existing moves without clearing the list.
 */
TEST_F(PawnPromotionTest, PromotionAppendsToExistingMoves) {
  moves.push_back({.from = squares::E2, .to = squares::E4});
  moves.push_back({.from = squares::D2, .to = squares::D4});

  const size_t initial_size = moves.size();

  add_pawn_promotions(moves, squares::E7, squares::E8, Color::WHITE, false);

  EXPECT_EQ(moves.size(), initial_size + 4);
}

/**
 * @test Verifies multiple promotion calls accumulate correctly (3 × 4 = 12 moves).
 */
TEST_F(PawnPromotionTest, MultiplePromotionCalls) {
  add_pawn_promotions(moves, squares::E7, squares::E8, Color::WHITE, false);
  add_pawn_promotions(moves, squares::F7, squares::G8, Color::WHITE, true);
  add_pawn_promotions(moves, squares::E2, squares::E1, Color::BLACK, false);

  EXPECT_EQ(moves.size(), 12);
}

/**
 * @test Verifies promotions work correctly for various square combinations.
 */
TEST_F(PawnPromotionTest, PromotionWithDifferentSquareCombinations) {
  const std::vector<std::pair<Square, Square>> white_test_cases = {
      {squares::A7, squares::A8},
      {squares::B7, squares::B8},
      {squares::H7, squares::H8},
      {squares::D7, squares::E8},  // capture
  };

  for (const auto& [from, to] : white_test_cases) {
    MoveList temp_moves;
    add_pawn_promotions(temp_moves, from, to, Color::WHITE, false);
    EXPECT_EQ(temp_moves.size(), 4);
  }

  const std::vector<std::pair<Square, Square>> black_test_cases = {
      {squares::A2, squares::A1},
      {squares::E2, squares::E1},
      {squares::H2, squares::H1},
      {squares::F2, squares::E1},  // capture
  };

  for (const auto& [from, to] : black_test_cases) {
    MoveList temp_moves;
    add_pawn_promotions(temp_moves, from, to, Color::BLACK, false);
    EXPECT_EQ(temp_moves.size(), 4);
  }
}

/**
 * @test Verifies all four promotion moves share the same source square.
 */
TEST_F(PawnPromotionTest, AllPromotionMovesHaveSameFromSquare) {
  const Square from = squares::E7;
  const Square to = squares::E8;

  add_pawn_promotions(moves, from, to, Color::WHITE, false);

  for (const auto& move : moves) {
    EXPECT_EQ(move.from, from);
  }
}

/**
 * @test Verifies all four promotion moves share the same destination square.
 */
TEST_F(PawnPromotionTest, AllPromotionMovesHaveSameToSquare) {
  const Square from = squares::E7;
  const Square to = squares::E8;

  add_pawn_promotions(moves, from, to, Color::WHITE, false);

  for (const auto& move : moves) {
    EXPECT_EQ(move.to, to);
  }
}

/**
 * @test Verifies all four promotion moves share the same capture flag value.
 */
TEST_F(PawnPromotionTest, AllPromotionMovesHaveSameCaptureFlag) {
  const Square from = squares::E7;
  const Square to = squares::E8;

  add_pawn_promotions(moves, from, to, Color::WHITE, false);
  for (const auto& move : moves) {
    EXPECT_FALSE(move.is_capture);
  }

  moves.clear();

  const Square cap_from = squares::E7;
  const Square cap_to = squares::F8;
  add_pawn_promotions(moves, cap_from, cap_to, Color::WHITE, true);
  for (const auto& move : moves) {
    EXPECT_TRUE(move.is_capture);
  }
}

/**
 * @test Verifies promotion moves never have en passant flag set.
 */
TEST_F(PawnPromotionTest, NoPromotionMovesAreEnPassant) {
  add_pawn_promotions(moves, squares::E7, squares::E8, Color::WHITE, false);

  for (const auto& move : moves) {
    EXPECT_FALSE(move.is_en_passant);
  }
}

/**
 * @test Verifies promotion moves never have castling flag set.
 */
TEST_F(PawnPromotionTest, NoPromotionMovesAreCastles) {
  add_pawn_promotions(moves, squares::E7, squares::E8, Color::WHITE, false);

  for (const auto& move : moves) {
    EXPECT_FALSE(move.is_castling);
  }
}

/**
 * @test Verifies all promotion moves have a promotion piece specified.
 */
TEST_F(PawnPromotionTest, AllPromotionMovesHavePromotionPiece) {
  add_pawn_promotions(moves, squares::E7, squares::E8, Color::WHITE, false);

  for (const auto& move : moves) {
    EXPECT_TRUE(move.promotion.is_valid()) << "All promotion moves must have a promotion piece";
  }
}

}  // namespace
}  // namespace bitbishop::testing