#include <gtest/gtest.h>

#include <array>
#include <bitbishop/piece.hpp>

namespace bitbishop::testing {

TEST(PieceTest, NameFromTypeHasCorrectName) {
  struct TestCase {
    Piece::Type type;
    const char* expected;
  };
  const std::array<TestCase, 6> cases = {{
      {.type = Piece::PAWN, .expected = "pawn"},
      {.type = Piece::KNIGHT, .expected = "knight"},
      {.type = Piece::BISHOP, .expected = "bishop"},
      {.type = Piece::ROOK, .expected = "rook"},
      {.type = Piece::QUEEN, .expected = "queen"},
      {.type = Piece::KING, .expected = "king"},
  }};

  for (const auto& [type, expected] : cases) {
    EXPECT_STREQ(Piece::name(type), expected);
  }
}

TEST(PieceTest, NameFromTypeHasUnknownType) {
  auto invalid_type = static_cast<Piece::Type>(155);
  EXPECT_STREQ(Piece::name(invalid_type), "unknown");
}

}  // namespace bitbishop::testing