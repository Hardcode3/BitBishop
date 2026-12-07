#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <string>

namespace bitbishop::testing {

using namespace squares;
using namespace pieces;

/**
 * @test BoardTest.DefaultStartingPosDefaultConstructor
 * @brief Verifies that a newly constructed board has the default FEN starting postion
 */
TEST(BoardTest, DefaultStartingPosDefaultConstructor) {
  const Board board;

  // Check major pieces
  EXPECT_EQ(board.get_piece(Square(0, 0)), WHITE_ROOK);
  EXPECT_EQ(board.get_piece(Square(4, 0)), WHITE_KING);
  EXPECT_EQ(board.get_piece(Square(0, 7)), BLACK_ROOK);
  EXPECT_EQ(board.get_piece(Square(4, 7)), BLACK_KING);

  // Pawns
  for (int file = 0; file < BOARD_WIDTH; ++file) {
    EXPECT_EQ(board.get_piece(Square(file, 1)), WHITE_PAWN);
    EXPECT_EQ(board.get_piece(Square(file, 6)), BLACK_PAWN);
  }

  EXPECT_EQ(board.white_pieces().value() & board.black_pieces().value(), 0ULL);  // no overlap
  EXPECT_EQ(board.occupied().value(), board.white_pieces().value() | board.black_pieces().value());
}

/**
 * @test BoardTest.FENWithoutClocksUsesDefaultCounters
 * @brief A FEN without halfmove clock and fullmove number (EPD style) gets the default counters.
 */
TEST(BoardTest, FENWithoutClocksUsesDefaultCounters) {
  const Board board("4k3/8/8/8/8/8/8/4K3 b - -");

  const BoardState state = board.get_state();
  EXPECT_FALSE(state.is_white_to_move());
  EXPECT_FALSE(state.get_en_passant_square().is_valid());
  EXPECT_EQ(state.get_halfmove_clock(), 0);
  EXPECT_EQ(state.get_fullmove_number(), 1);
}

/**
 * @test BoardTest.FENConstructor
 * @brief Verifies constructing a board from FEN string.
 *
 * Example FEN: standard starting position.
 */
TEST(BoardTest, FENConstructor) {
  const std::string start_fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
  const Board board(start_fen);

  // Check major pieces
  EXPECT_EQ(board.get_piece(Square(0, 0)), WHITE_ROOK);
  EXPECT_EQ(board.get_piece(Square(4, 0)), WHITE_KING);
  EXPECT_EQ(board.get_piece(Square(0, 7)), BLACK_ROOK);
  EXPECT_EQ(board.get_piece(Square(4, 7)), BLACK_KING);

  // Pawns
  for (int file = 0; file < BOARD_WIDTH; ++file) {
    EXPECT_EQ(board.get_piece(Square(file, 1)), WHITE_PAWN);
    EXPECT_EQ(board.get_piece(Square(file, 6)), BLACK_PAWN);
  }

  EXPECT_EQ(board.white_pieces().value() & board.black_pieces().value(), 0ULL);  // no overlap
  EXPECT_EQ(board.occupied().value(), board.white_pieces().value() | board.black_pieces().value());
}

/**
 * @test Copy constructor preserves board state.
 * @brief Confirms that copying a board with the copy constructor produces an identical board.
 */
TEST(BoardCopyTest, CopyConstructor) {
  Board original = Board::Empty();

  // Set up pieces and state
  original.set_piece(E1, WHITE_KING);
  original.set_piece(E8, BLACK_KING);
  original.set_piece(D4, WHITE_QUEEN);
  original.set_piece(A7, BLACK_PAWN);

  // Set castling rights manually (assuming setters exist)
  // original.set_white_castle_kingside(true);
  // original.set_black_castle_queenside(true);

  const Board copy(original);  // Copy constructor

  // Piece positions
  EXPECT_EQ(copy.get_piece(E1), WHITE_KING);
  EXPECT_EQ(copy.get_piece(E8), BLACK_KING);
  EXPECT_EQ(copy.get_piece(D4), WHITE_QUEEN);
  EXPECT_EQ(copy.get_piece(A7), BLACK_PAWN);

  // Empty squares
  EXPECT_FALSE(copy.get_piece(E2).is_valid());

  // Ensure equality operator confirms identical boards
  EXPECT_EQ(copy, original);
}

/**
 * @test Copy assignment preserves board state.
 * @brief Confirms that copying a board via assignment produces an identical board.
 */
TEST(BoardCopyTest, CopyAssignment) {
  Board original = Board::Empty();

  // Set up pieces and state
  original.set_piece(E1, WHITE_KING);
  original.set_piece(E8, BLACK_KING);
  original.set_piece(C3, WHITE_BISHOP);
  original.set_piece(H7, BLACK_PAWN);

  Board copy = Board::Empty();
  copy = original;  // Copy assignment

  // Piece positions
  EXPECT_EQ(copy.get_piece(E1), WHITE_KING);
  EXPECT_EQ(copy.get_piece(E8), BLACK_KING);
  EXPECT_EQ(copy.get_piece(C3), WHITE_BISHOP);
  EXPECT_EQ(copy.get_piece(H7), BLACK_PAWN);

  // Empty squares
  EXPECT_FALSE(copy.get_piece(D4).is_valid());

  // Ensure equality operator confirms identical boards
  EXPECT_EQ(copy, original);
}

/**
 * @test Copy produces independent boards.
 * @brief Modifying the copy does not affect the original board.
 */
TEST(BoardCopyTest, IndependenceAfterCopy) {
  Board original = Board::Empty();
  original.set_piece(E1, WHITE_KING);

  Board copy(original);
  copy.set_piece(E2, WHITE_PAWN);

  // Original should remain unchanged
  EXPECT_FALSE(original.get_piece(E2).is_valid());
  EXPECT_EQ(copy.get_piece(E2), WHITE_PAWN);
}

TEST(BoardTest, FENCountersAtTheirLargestValuesAreKept) {
  const std::string fen = "4k3/8/8/8/8/8/8/4K3 w - - 255 4095";
  const Board board(fen);

  EXPECT_EQ(board.get_state().get_halfmove_clock(), BoardState::MAX_HALFMOVE_CLOCK);
  EXPECT_EQ(board.get_state().get_fullmove_number(), BoardState::MAX_FULLMOVE_NUMBER);
  EXPECT_EQ(board.get_fen(), fen);
}

/**
 * @test BoardTest.FENCountersOutOfRangeKeepTheirDefaults
 * @brief An out-of-range or unreadable counter gets its default value (halfmove clock 0, fullmove number 1), without
 * changing the other counter.
 */
TEST(BoardTest, FENCountersOutOfRangeKeepTheirDefaults) {
  struct Case {
    const char* counters;
    int halfmove_clock;
    int fullmove_number;
  };
  for (const Case& test : {
           Case{.counters = "256 7", .halfmove_clock = 0, .fullmove_number = 7},          // Above MAX_HALFMOVE_CLOCK
           Case{.counters = "-1 7", .halfmove_clock = 0, .fullmove_number = 7},           // Negative halfmove clock
           Case{.counters = "12 4096", .halfmove_clock = 12, .fullmove_number = 1},       // Above MAX_FULLMOVE_NUMBER
           Case{.counters = "12 0", .halfmove_clock = 12, .fullmove_number = 1},          // Fullmove numbers start at 1
           Case{.counters = "12 -1", .halfmove_clock = 12, .fullmove_number = 1},         // Negative fullmove number
           Case{.counters = "12 x", .halfmove_clock = 12, .fullmove_number = 1},          // Unreadable fullmove number
           Case{.counters = "99999999999 0", .halfmove_clock = 0, .fullmove_number = 1},  // Overflows an int
       }) {
    const Board board(std::string("4k3/8/8/8/8/8/8/4K3 w - - ") + test.counters);

    EXPECT_EQ(board.get_state().get_halfmove_clock(), test.halfmove_clock) << test.counters;
    EXPECT_EQ(board.get_state().get_fullmove_number(), test.fullmove_number) << test.counters;
  }
}

}  // namespace bitbishop::testing