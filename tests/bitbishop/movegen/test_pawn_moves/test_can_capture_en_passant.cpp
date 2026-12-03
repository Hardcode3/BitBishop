#include <gtest/gtest.h>

#include <bitbishop/color.hpp>
#include <bitbishop/movegen/pawn_moves.hpp>
#include <bitbishop/square.hpp>
#include <vector>

namespace bitbishop::testing {
namespace {

using namespace movegen;
/**
 * @brief Test case structure for en passant validation.
 */
struct EnPassantCase {
  Square from;
  Square en_passant;
  Color color;
  bool expected;
};

/**
 * @test Verifies can_capture_en_passant returns true for all valid White en passant captures.
 *
 * White pawns on rank 5 can capture en passant to rank 6 if the target square is
 * diagonally adjacent (one file away).
 */
TEST(PawnMoveGeneratorTest, WhiteCanCaptureEnPassant) {
  const std::vector<EnPassantCase> cases{
      {.from = squares::A5, .en_passant = squares::B6, .color = Color::WHITE, .expected = true},
      {.from = squares::B5, .en_passant = squares::A6, .color = Color::WHITE, .expected = true},
      {.from = squares::B5, .en_passant = squares::C6, .color = Color::WHITE, .expected = true},
      {.from = squares::C5, .en_passant = squares::B6, .color = Color::WHITE, .expected = true},
      {.from = squares::C5, .en_passant = squares::D6, .color = Color::WHITE, .expected = true},
      {.from = squares::D5, .en_passant = squares::C6, .color = Color::WHITE, .expected = true},
      {.from = squares::D5, .en_passant = squares::E6, .color = Color::WHITE, .expected = true},
      {.from = squares::E5, .en_passant = squares::D6, .color = Color::WHITE, .expected = true},
      {.from = squares::E5, .en_passant = squares::F6, .color = Color::WHITE, .expected = true},
      {.from = squares::F5, .en_passant = squares::E6, .color = Color::WHITE, .expected = true},
      {.from = squares::F5, .en_passant = squares::G6, .color = Color::WHITE, .expected = true},
      {.from = squares::G5, .en_passant = squares::F6, .color = Color::WHITE, .expected = true},
      {.from = squares::G5, .en_passant = squares::H6, .color = Color::WHITE, .expected = true},
      {.from = squares::H5, .en_passant = squares::G6, .color = Color::WHITE, .expected = true},
  };

  for (const EnPassantCase& test_case : cases) {
    ASSERT_EQ(can_capture_en_passant(test_case.from, test_case.en_passant, test_case.color), test_case.expected)
        << "from=" << test_case.from.to_string() << " en_passant=" << test_case.en_passant.to_string()
        << " color=WHITE";
  }
}

/**
 * @test Verifies can_capture_en_passant returns true for all valid Black en passant captures.
 *
 * Black pawns on rank 4 can capture en passant to rank 3 if the target square is
 * diagonally adjacent (one file away).
 */
TEST(PawnMoveGeneratorTest, BlackCanCaptureEnPassant) {
  const std::vector<EnPassantCase> cases{
      {.from = squares::A4, .en_passant = squares::B3, .color = Color::BLACK, .expected = true},
      {.from = squares::B4, .en_passant = squares::A3, .color = Color::BLACK, .expected = true},
      {.from = squares::B4, .en_passant = squares::C3, .color = Color::BLACK, .expected = true},
      {.from = squares::C4, .en_passant = squares::B3, .color = Color::BLACK, .expected = true},
      {.from = squares::C4, .en_passant = squares::D3, .color = Color::BLACK, .expected = true},
      {.from = squares::D4, .en_passant = squares::C3, .color = Color::BLACK, .expected = true},
      {.from = squares::D4, .en_passant = squares::E3, .color = Color::BLACK, .expected = true},
      {.from = squares::E4, .en_passant = squares::D3, .color = Color::BLACK, .expected = true},
      {.from = squares::E4, .en_passant = squares::F3, .color = Color::BLACK, .expected = true},
      {.from = squares::F4, .en_passant = squares::E3, .color = Color::BLACK, .expected = true},
      {.from = squares::F4, .en_passant = squares::G3, .color = Color::BLACK, .expected = true},
      {.from = squares::G4, .en_passant = squares::F3, .color = Color::BLACK, .expected = true},
      {.from = squares::G4, .en_passant = squares::H3, .color = Color::BLACK, .expected = true},
      {.from = squares::H4, .en_passant = squares::G3, .color = Color::BLACK, .expected = true},
  };

  for (const EnPassantCase& test_case : cases) {
    ASSERT_EQ(can_capture_en_passant(test_case.from, test_case.en_passant, test_case.color), test_case.expected)
        << "from=" << test_case.from.to_string() << " en_passant=" << test_case.en_passant.to_string()
        << " color=BLACK";
  }
}

/**
 * @test Verifies can_capture_en_passant returns false when a White pawn on rank 5 targets a square out of rank 6.
 */
TEST(PawnMoveGeneratorTest, WhiteCannotCaptureEnPassantWhenTargetIsNotOnRank6) {
  const std::vector<EnPassantCase> cases{
      {.from = squares::E5, .en_passant = squares::D4, .color = Color::WHITE, .expected = false},
      {.from = squares::E5, .en_passant = squares::F3, .color = Color::WHITE, .expected = false},
      {.from = squares::E5, .en_passant = squares::D7, .color = Color::WHITE, .expected = false},
  };

  for (const EnPassantCase& test_case : cases) {
    ASSERT_EQ(can_capture_en_passant(test_case.from, test_case.en_passant, test_case.color), test_case.expected)
        << "from=" << test_case.from.to_string() << " en_passant=" << test_case.en_passant.to_string()
        << " color=WHITE";
  }
}

/**
 * @test Verifies can_capture_en_passant returns false for invalid Black en passant scenarios.
 *
 * Tests edge cases: wrong ranks, same file (non-diagonal), too far away,
 * wrong direction, and board edges.
 */
TEST(PawnMoveGeneratorTest, BlackCannotCaptureEnPassantWithInvalidCombinations) {
  const std::vector<EnPassantCase> cases{
      // Wrong rank (must be rank 4 for Black)
      {.from = squares::E5, .en_passant = squares::D4, .color = Color::BLACK, .expected = false},
      {.from = squares::E3, .en_passant = squares::D2, .color = Color::BLACK, .expected = false},
      {.from = squares::E2, .en_passant = squares::F1, .color = Color::BLACK, .expected = false},
      {.from = squares::D6, .en_passant = squares::C5, .color = Color::BLACK, .expected = false},

      // Same file (not diagonal)
      {.from = squares::E4, .en_passant = squares::E3, .color = Color::BLACK, .expected = false},
      {.from = squares::C4, .en_passant = squares::C3, .color = Color::BLACK, .expected = false},

      // Too far away (more than one file)
      {.from = squares::E4, .en_passant = squares::C3, .color = Color::BLACK, .expected = false},
      {.from = squares::E4, .en_passant = squares::G3, .color = Color::BLACK, .expected = false},

      // Board edges (no adjacent file)
      {.from = squares::A4, .en_passant = squares::A3, .color = Color::BLACK, .expected = false},
      {.from = squares::H4, .en_passant = squares::H3, .color = Color::BLACK, .expected = false},
      {.from = squares::A4, .en_passant = squares::H3, .color = Color::BLACK, .expected = false},

      // Wrong direction (backward move)
      {.from = squares::E4, .en_passant = squares::D5, .color = Color::BLACK, .expected = false},
      {.from = squares::E4, .en_passant = squares::F5, .color = Color::BLACK, .expected = false},

      // Wrong color's rank (White positions)
      {.from = squares::E5, .en_passant = squares::F6, .color = Color::BLACK, .expected = false},
      {.from = squares::C5, .en_passant = squares::B6, .color = Color::BLACK, .expected = false},
  };

  for (const EnPassantCase& test_case : cases) {
    ASSERT_EQ(can_capture_en_passant(test_case.from, test_case.en_passant, test_case.color), test_case.expected)
        << "from=" << test_case.from.to_string() << " en_passant=" << test_case.en_passant.to_string()
        << " color=BLACK";
  }
}

}  // namespace
}  // namespace bitbishop::testing