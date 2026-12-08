#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/zobrist.hpp>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace bitbishop::testing {

using namespace squares;
using namespace pieces;

namespace {

/**
 * @brief Builds two boards with different pieces but the same Zobrist hash: a real hash collision.
 *
 * Board::operator== compares the hashes first, and only compares the pieces when the hashes are equal. Testing that
 * second step needs two different boards with equal hashes.
 *
 * **Idea.** The hash of a board is the XOR of one key per piece on the board (plus the keys of its state, the same on
 * both boards here). If some keys XOR to zero, split them into two groups: both groups then XOR to the same value. Put
 * the pieces of one group on a board and the pieces of the other group on a second board, and both boards have the
 * same hash.
 *
 * **Such keys always exist.** Take 128 keys: a white knight on each square, and a black knight on each square. A key
 * has 64 bits, and among more than 64 numbers of 64 bits, some always XOR to zero (in linear algebra terms: more than
 * 64 vectors in a space of dimension 64 are linearly dependent). Gaussian elimination, where XOR plays the role of
 * addition, finds them.
 *
 * **The split.** The white knights of the group go on the first board, its black knights on the second. Each board
 * then has at most one piece per square.
 *
 * @return The two boards. If no keys XOR to zero, which cannot happen, two empty boards: they are equal, so the test
 * fails instead of passing by accident.
 */
std::pair<Board, Board> boards_with_colliding_hashes() {
  constexpr auto SQUARE_COUNT = static_cast<std::size_t>(BOARD_SIZE);
  // Keys are numbered 0 to 127: a white knight on squares 0 to 63, then a black knight on squares 0 to 63
  constexpr std::size_t KEY_COUNT = 2 * SQUARE_COUNT;
  constexpr int BITS = 64;
  const auto piece_of = [](std::size_t key) { return key < SQUARE_COUNT ? WHITE_KNIGHT : BLACK_KNIGHT; };
  const auto square_of = [](std::size_t key) { return Square(static_cast<int>(key % SQUARE_COUNT), std::in_place); };

  // The keys seen so far, reduced to at most one number per highest set bit:
  // - basis[bit] is 0, or a XOR of some keys whose highest set bit is `bit`;
  // - sources[bit] tells which keys were XOR-ed together to give basis[bit].
  std::array<std::uint64_t, BITS> basis{};
  std::array<std::bitset<KEY_COUNT>, BITS> sources{};

  for (std::size_t key = 0; key < KEY_COUNT; ++key) {
    // `value` is always the XOR of the keys marked in `used`: for now, this key alone
    std::uint64_t value = zobrist::tables.pieces[piece_of(key).index()][square_of(key).flat_index()];
    std::bitset<KEY_COUNT> used;
    used.set(key);

    // Cancel the highest set bit of the key with the basis number that has the same highest bit, and repeat. This
    // stops when the highest bit has no basis number yet (the key is new: store it), or when the key becomes 0.
    while (value != 0) {
      const auto bit = static_cast<std::size_t>(std::bit_width(value) - 1);
      if (basis.at(bit) == 0) {
        basis.at(bit) = value;
        sources.at(bit) = used;
        break;
      }
      value ^= basis.at(bit);
      used ^= sources.at(bit);
    }

    // `value` became 0, so the keys marked in `used` (this key and some earlier ones) XOR to zero
    if (value == 0) {
      Board white_knights = Board::Empty();
      Board black_knights = Board::Empty();
      for (std::size_t used_key = 0; used_key < KEY_COUNT; ++used_key) {
        if (used.test(used_key)) {
          (used_key < SQUARE_COUNT ? white_knights : black_knights).set_piece(square_of(used_key), piece_of(used_key));
        }
      }
      return {white_knights, black_knights};
    }
  }

  return {Board::Empty(), Board::Empty()};
}

}  // namespace

/**
 * @test Empty boards are equal.
 * @brief Confirms two empty boards compare as equal.
 */
TEST(BoardEqualityTest, EmptyBoardsEqual) {
  const Board board1 = Board::Empty();
  const Board board2 = Board::Empty();

  EXPECT_TRUE(board1 == board2);
  EXPECT_FALSE(board1 != board2);
}

/**
 * @test Starting positions are equal.
 * @brief Confirms two starting position boards compare as equal.
 */
TEST(BoardEqualityTest, StartingPositionsEqual) {
  const Board board1 = Board::StartingPosition();
  const Board board2 = Board::StartingPosition();

  EXPECT_TRUE(board1 == board2);
  EXPECT_FALSE(board1 != board2);
}

/**
 * @test Board equals itself.
 * @brief Confirms a board compares equal to itself.
 */
TEST(BoardEqualityTest, BoardEqualsItself) {
  const Board board = Board::StartingPosition();

  EXPECT_TRUE(board == board);
  EXPECT_FALSE(board != board);
}

/**
 * @test Different piece placement makes boards unequal.
 * @brief Confirms boards with different pieces are not equal.
 */
TEST(BoardEqualityTest, DifferentPiecePlacement) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  board1.set_piece(E4, WHITE_PAWN);
  board2.set_piece(E5, WHITE_PAWN);

  EXPECT_FALSE(board1 == board2);
  EXPECT_TRUE(board1 != board2);
}

/**
 * @test Different piece types makes boards unequal.
 * @brief Confirms boards with different piece types on same square are not equal.
 */
TEST(BoardEqualityTest, DifferentPieceTypes) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  board1.set_piece(E4, WHITE_PAWN);
  board2.set_piece(E4, WHITE_KNIGHT);

  EXPECT_FALSE(board1 == board2);
  EXPECT_TRUE(board1 != board2);
}

/**
 * @test Different piece colors makes boards unequal.
 * @brief Confirms boards with different colored pieces on same square are not equal.
 */
TEST(BoardEqualityTest, DifferentPieceColors) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  board1.set_piece(E4, WHITE_PAWN);
  board2.set_piece(E4, BLACK_PAWN);

  EXPECT_FALSE(board1 == board2);
  EXPECT_TRUE(board1 != board2);
}

/**
 * @test Extra piece makes boards unequal.
 * @brief Confirms board with additional piece is not equal.
 */
TEST(BoardEqualityTest, ExtraPieceMakesUnequal) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  board1.set_piece(E4, WHITE_PAWN);
  board1.set_piece(D4, WHITE_PAWN);
  board2.set_piece(E4, WHITE_PAWN);

  EXPECT_FALSE(board1 == board2);
  EXPECT_TRUE(board1 != board2);
}

/**
 * @test Missing piece makes boards unequal.
 * @brief Confirms board with missing piece is not equal.
 */
TEST(BoardEqualityTest, MissingPieceMakesUnequal) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  board1.set_piece(E4, WHITE_PAWN);
  board2.set_piece(E4, WHITE_PAWN);
  board2.set_piece(D4, WHITE_PAWN);

  EXPECT_FALSE(board1 == board2);
  EXPECT_TRUE(board1 != board2);
}

/**
 * @test Boards with same pieces are equal.
 * @brief Confirms boards with identical piece placement are equal.
 */
TEST(BoardEqualityTest, SamePiecesEqual) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  board1.set_piece(E4, WHITE_PAWN);
  board1.set_piece(E5, BLACK_PAWN);
  board1.set_piece(D4, WHITE_KNIGHT);

  board2.set_piece(E4, WHITE_PAWN);
  board2.set_piece(E5, BLACK_PAWN);
  board2.set_piece(D4, WHITE_KNIGHT);

  EXPECT_TRUE(board1 == board2);
  EXPECT_FALSE(board1 != board2);
}

/**
 * @test Complex position equality.
 * @brief Confirms equality works for complex board positions.
 */
TEST(BoardEqualityTest, ComplexPositionEquality) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  // Set up complex position
  board1.set_piece(E1, WHITE_KING);
  board1.set_piece(A1, WHITE_ROOK);
  board1.set_piece(H1, WHITE_ROOK);
  board1.set_piece(D2, WHITE_PAWN);
  board1.set_piece(E2, WHITE_PAWN);
  board1.set_piece(F2, WHITE_PAWN);

  board1.set_piece(E8, BLACK_KING);
  board1.set_piece(A8, BLACK_ROOK);
  board1.set_piece(D7, BLACK_PAWN);
  board1.set_piece(E7, BLACK_PAWN);

  board2.set_piece(E1, WHITE_KING);
  board2.set_piece(A1, WHITE_ROOK);
  board2.set_piece(H1, WHITE_ROOK);
  board2.set_piece(D2, WHITE_PAWN);
  board2.set_piece(E2, WHITE_PAWN);
  board2.set_piece(F2, WHITE_PAWN);

  board2.set_piece(E8, BLACK_KING);
  board2.set_piece(A8, BLACK_ROOK);
  board2.set_piece(D7, BLACK_PAWN);
  board2.set_piece(E7, BLACK_PAWN);

  EXPECT_TRUE(board1 == board2);
  EXPECT_FALSE(board1 != board2);
}

/**
 * @test Equality is symmetric.
 * @brief Confirms that if board1 == board2, then board2 == board1.
 */
TEST(BoardEqualityTest, EqualityIsSymmetric) {
  const Board board1 = Board::StartingPosition();
  const Board board2 = Board::StartingPosition();

  EXPECT_TRUE(board1 == board2);
  EXPECT_TRUE(board2 == board1);
}

/**
 * @test Inequality is symmetric.
 * @brief Confirms that if board1 != board2, then board2 != board1.
 */
TEST(BoardEqualityTest, InequalityIsSymmetric) {
  Board board1 = Board::Empty();
  const Board board2 = Board::Empty();

  board1.set_piece(E4, WHITE_PAWN);

  EXPECT_TRUE(board1 != board2);
  EXPECT_TRUE(board2 != board1);
}

/**
 * @test Equality is transitive.
 * @brief Confirms that if board1 == board2 and board2 == board3, then board1 == board3.
 */
TEST(BoardEqualityTest, EqualityIsTransitive) {
  const Board board1 = Board::StartingPosition();
  const Board board2 = Board::StartingPosition();
  const Board board3 = Board::StartingPosition();

  EXPECT_TRUE(board1 == board2);
  EXPECT_TRUE(board2 == board3);
  EXPECT_TRUE(board1 == board3);
}

/**
 * @test Empty vs non-empty board.
 * @brief Confirms empty board is not equal to board with pieces.
 */
TEST(BoardEqualityTest, EmptyVsNonEmpty) {
  const Board board1 = Board::Empty();
  const Board board2 = Board::StartingPosition();

  EXPECT_FALSE(board1 == board2);
  EXPECT_TRUE(board1 != board2);
}

/**
 * @test Order of piece placement doesn't matter.
 * @brief Confirms boards are equal regardless of order pieces were placed.
 */
TEST(BoardEqualityTest, OrderOfPlacementDoesNotMatter) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  // Place pieces in different order
  board1.set_piece(E4, WHITE_PAWN);
  board1.set_piece(D4, WHITE_KNIGHT);
  board1.set_piece(F4, WHITE_BISHOP);

  board2.set_piece(F4, WHITE_BISHOP);
  board2.set_piece(E4, WHITE_PAWN);
  board2.set_piece(D4, WHITE_KNIGHT);

  EXPECT_TRUE(board1 == board2);
  EXPECT_FALSE(board1 != board2);
}

/**
 * @test All squares checked for equality.
 * @brief Confirms all 64 squares are considered in equality check.
 */
TEST(BoardEqualityTest, AllSquaresChecked) {
  Board board1 = Board::Empty();
  Board board2 = Board::Empty();

  // Place piece on corner square
  board1.set_piece(A1, WHITE_PAWN);
  board2.set_piece(A1, WHITE_PAWN);

  EXPECT_TRUE(board1 == board2);

  // Change piece on opposite corner
  board2.set_piece(H8, BLACK_PAWN);

  EXPECT_FALSE(board1 == board2);
  EXPECT_TRUE(board1 != board2);
}

/**
 * @test Equal Zobrist hashes do not make boards equal.
 * @brief Confirms the fields are compared when the hashes are equal: the hash only encodes the file of the en passant
 * square, so en passant squares of the same file give equal hashes.
 */
TEST(BoardEqualityTest, EnPassantSquaresOfTheSameFileWithEqualHashesAreUnequal) {
  Board board1 = Board::StartingPosition();
  Board board2 = Board::StartingPosition();

  BoardState state1 = board1.get_state();
  state1.set_en_passant_square(E3);
  board1.set_state(state1);

  BoardState state2 = board2.get_state();
  state2.set_en_passant_square(E6);
  board2.set_state(state2);

  ASSERT_EQ(board1.get_zobrist_hash(), board2.get_zobrist_hash());
  EXPECT_FALSE(board1 == board2);
  EXPECT_TRUE(board1 != board2);
}

/**
 * @test Boards with different pieces but equal Zobrist hashes are unequal.
 * @brief Confirms the pieces are compared when the hashes are equal, which a hash collision makes possible.
 */
TEST(BoardEqualityTest, DifferentPiecesWithEqualHashesAreUnequal) {
  const auto [board1, board2] = boards_with_colliding_hashes();

  ASSERT_EQ(board1.get_zobrist_hash(), board2.get_zobrist_hash());
  EXPECT_FALSE(board1 == board2);
  EXPECT_TRUE(board1 != board2);
}

}  // namespace bitbishop::testing
