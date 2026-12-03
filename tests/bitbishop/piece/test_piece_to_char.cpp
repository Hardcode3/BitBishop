#include <gtest/gtest.h>

#include <array>
#include <bitbishop/piece.hpp>

namespace bitbishop::testing {

/**
 * @test Verifies to_char() round-trips correctly.
 */
TEST(PieceTest, ToCharRoundTrips) {
  const std::array<char, 12> pieces = {'P', 'N', 'B', 'R', 'Q', 'K', 'p', 'n', 'b', 'r', 'q', 'k'};

  for (const char symbol : pieces) {
    const Piece piece(symbol);
    EXPECT_EQ(piece.to_char(), symbol);
  }
}

}  // namespace bitbishop::testing
