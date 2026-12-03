#include <gtest/gtest.h>

#include <array>
#include <bitbishop/piece.hpp>

namespace bitbishop::testing {

TEST(PieceTest, NameFromTypeHasCorrectName) {
  struct TestCase {
    Piece::Type type;
    const char* expected;
  };
  const std::array<TestCase, 7> cases = {
      TestCase{.type = Piece::PAWN, .expected = "pawn"},     TestCase{.type = Piece::KNIGHT, .expected = "knight"},
      TestCase{.type = Piece::BISHOP, .expected = "bishop"}, TestCase{.type = Piece::ROOK, .expected = "rook"},
      TestCase{.type = Piece::QUEEN, .expected = "queen"},   TestCase{.type = Piece::KING, .expected = "king"},
      TestCase{.type = Piece::NO_TYPE, .expected = "none"},
  };

  for (const auto& [type, expected] : cases) {
    EXPECT_STREQ(Piece::name(type), expected);
  }
}

TEST(PieceTest, NameFromTypeHasUnknownType) {
  // The out-of-range value is the point of this test
  const auto invalid_type = static_cast<Piece::Type>(155);  // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
  EXPECT_STREQ(Piece::name(invalid_type), "unknown");
}

}  // namespace bitbishop::testing