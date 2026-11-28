#include <gtest/gtest.h>

#include <bitbishop/movegen/pawn_moves.hpp>

namespace bitbishop::testing {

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
  std::vector<EnPassantCase> cases{
      {squares::A5, squares::B6, Color::WHITE, true}, {squares::B5, squares::A6, Color::WHITE, true},
      {squares::B5, squares::C6, Color::WHITE, true}, {squares::C5, squares::B6, Color::WHITE, true},
      {squares::C5, squares::D6, Color::WHITE, true}, {squares::D5, squares::C6, Color::WHITE, true},
      {squares::D5, squares::E6, Color::WHITE, true}, {squares::E5, squares::D6, Color::WHITE, true},
      {squares::E5, squares::F6, Color::WHITE, true}, {squares::F5, squares::E6, Color::WHITE, true},
      {squares::F5, squares::G6, Color::WHITE, true}, {squares::G5, squares::F6, Color::WHITE, true},
      {squares::G5, squares::H6, Color::WHITE, true}, {squares::H5, squares::G6, Color::WHITE, true},
  };

  for (const EnPassantCase& test_case : cases) {
    ASSERT_EQ(can_capture_en_passant(test_case.from, test_case.en_passant, test_case.color), test_case.expected)
        << "from=" << test_case.from.to_string() << " en_passant=" << test_case.en_passant.to_string() << " color=WHITE";
  }
}

/**
 * @test Verifies can_capture_en_passant returns true for all valid Black en passant captures.
 *
 * Black pawns on rank 4 can capture en passant to rank 3 if the target square is
 * diagonally adjacent (one file away).
 */
TEST(PawnMoveGeneratorTest, BlackCanCaptureEnPassant) {
  std::vector<EnPassantCase> cases{
      {squares::A4, squares::B3, Color::BLACK, true}, {squares::B4, squares::A3, Color::BLACK, true},
      {squares::B4, squares::C3, Color::BLACK, true}, {squares::C4, squares::B3, Color::BLACK, true},
      {squares::C4, squares::D3, Color::BLACK, true}, {squares::D4, squares::C3, Color::BLACK, true},
      {squares::D4, squares::E3, Color::BLACK, true}, {squares::E4, squares::D3, Color::BLACK, true},
      {squares::E4, squares::F3, Color::BLACK, true}, {squares::F4, squares::E3, Color::BLACK, true},
      {squares::F4, squares::G3, Color::BLACK, true}, {squares::G4, squares::F3, Color::BLACK, true},
      {squares::G4, squares::H3, Color::BLACK, true}, {squares::H4, squares::G3, Color::BLACK, true},
  };

  for (const EnPassantCase& test_case : cases) {
    ASSERT_EQ(can_capture_en_passant(test_case.from, test_case.en_passant, test_case.color), test_case.expected)
        << "from=" << test_case.from.to_string() << " en_passant=" << test_case.en_passant.to_string() << " color=BLACK";
  }
}

/**
 * @test Verifies can_capture_en_passant returns false for invalid Black en passant scenarios.
 *
 * Tests edge cases: wrong ranks, same file (non-diagonal), too far away,
 * wrong direction, and board edges.
 */
TEST(PawnMoveGeneratorTest, BlackCannotCaptureEnPassant_InvalidCombinations) {
  std::vector<EnPassantCase> cases{
      // Wrong rank (must be rank 4 for Black)
      {squares::E5, squares::D4, Color::BLACK, false},
      {squares::E3, squares::D2, Color::BLACK, false},
      {squares::E2, squares::F1, Color::BLACK, false},
      {squares::D6, squares::C5, Color::BLACK, false},

      // Same file (not diagonal)
      {squares::E4, squares::E3, Color::BLACK, false},
      {squares::C4, squares::C3, Color::BLACK, false},

      // Too far away (more than one file)
      {squares::E4, squares::C3, Color::BLACK, false},
      {squares::E4, squares::G3, Color::BLACK, false},

      // Board edges (no adjacent file)
      {squares::A4, squares::A3, Color::BLACK, false},
      {squares::H4, squares::H3, Color::BLACK, false},
      {squares::A4, squares::H3, Color::BLACK, false},

      // Wrong direction (backward move)
      {squares::E4, squares::D5, Color::BLACK, false},
      {squares::E4, squares::F5, Color::BLACK, false},

      // Wrong color's rank (White positions)
      {squares::E5, squares::F6, Color::BLACK, false},
      {squares::C5, squares::B6, Color::BLACK, false},
  };

  for (const EnPassantCase& test_case : cases) {
    ASSERT_EQ(can_capture_en_passant(test_case.from, test_case.en_passant, test_case.color), test_case.expected)
        << "from=" << test_case.from.to_string() << " en_passant=" << test_case.en_passant.to_string() << " color=BLACK";
  }
}

}  // namespace bitbishop::testing