#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/helpers/moves.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/castling_moves.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace movegen;
using namespace squares;
using namespace pieces;

/**
 * @test White kingside castling available.
 * @brief Confirms generate_castling_moves() generates kingside castle
 *        for white when all conditions are met.
 */
TEST(GenerateCastlingMovesTest, WhiteKingsideCastling) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_TRUE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test White queenside castling available.
 * @brief Confirms generate_castling_moves() generates queenside castle
 *        for white when all conditions are met.
 */
TEST(GenerateCastlingMovesTest, WhiteQueensideCastling) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_TRUE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test White both castling available.
 * @brief Confirms generate_castling_moves() generates both castling moves
 *        when both are legal.
 */
TEST(GenerateCastlingMovesTest, WhiteBothCastling) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 2);
  EXPECT_TRUE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
  EXPECT_TRUE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test Black kingside castling available.
 * @brief Confirms generate_castling_moves() generates kingside castle
 *        for black when all conditions are met.
 */
TEST(GenerateCastlingMovesTest, BlackKingsideCastling) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::BLACK, checkers, enemy_attacks);

  EXPECT_TRUE(contains_move(moves, {E8, G8, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test Black queenside castling available.
 * @brief Confirms generate_castling_moves() generates queenside castle
 *        for black when all conditions are met.
 */
TEST(GenerateCastlingMovesTest, BlackQueensideCastling) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::BLACK, checkers, enemy_attacks);

  EXPECT_TRUE(contains_move(moves, {E8, C8, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test Black both castling available.
 * @brief Confirms generate_castling_moves() generates both castling moves
 *        for black when both are legal.
 */
TEST(GenerateCastlingMovesTest, BlackBothCastling) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::BLACK, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 2);
  EXPECT_TRUE(contains_move(moves, {E8, G8, pieces::NO_PIECE, false, false, true}));
  EXPECT_TRUE(contains_move(moves, {E8, C8, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test No castling when in check.
 * @brief Confirms generate_castling_moves() does not generate castling
 *        when king is in check.
 */
TEST(GenerateCastlingMovesTest, NoCastlingWhenInCheck) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  Bitboard checkers = Bitboard::Zeros();
  checkers.set(E8);  // Some checker
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 0);
}

/**
 * @test No castling without castling rights.
 * @brief Confirms generate_castling_moves() does not generate moves
 *        when castling rights are not available.
 */
TEST(GenerateCastlingMovesTest, NoCastlingWithoutRights) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w - - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 0);
}

/**
 * @test No kingside castling without kingside rights.
 * @brief Confirms generate_castling_moves() does not generate kingside
 *        castle when right is not available.
 */
TEST(GenerateCastlingMovesTest, NoKingsideCastlingWithoutRight) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w Qq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
  EXPECT_FALSE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test No queenside castling without queenside rights.
 * @brief Confirms generate_castling_moves() does not generate queenside
 *        castle when right is not available.
 */
TEST(GenerateCastlingMovesTest, NoQueensideCastlingWithoutRight) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w Kk - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
  EXPECT_FALSE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test No kingside castling when F square attacked.
 * @brief Confirms generate_castling_moves() does not generate kingside
 *        castle when F square is under attack.
 */
TEST(GenerateCastlingMovesTest, NoKingsideCastlingFSquareAttacked) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(F1);

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
  EXPECT_FALSE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test No kingside castling when G square attacked.
 * @brief Confirms generate_castling_moves() does not generate kingside
 *        castle when G square is under attack.
 */
TEST(GenerateCastlingMovesTest, NoKingsideCastlingGSquareAttacked) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(G1);

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
  EXPECT_FALSE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test No queenside castling when D square attacked.
 * @brief Confirms generate_castling_moves() does not generate queenside
 *        castle when D square is under attack.
 */
TEST(GenerateCastlingMovesTest, NoQueensideCastlingDSquareAttacked) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(D1);

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
  EXPECT_FALSE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test No queenside castling when C square attacked.
 * @brief Confirms generate_castling_moves() does not generate queenside
 *        castle when C square is under attack.
 */
TEST(GenerateCastlingMovesTest, NoQueensideCastlingCSquareAttacked) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(C1);

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
  EXPECT_FALSE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test B square attacked does not prevent queenside castling.
 * @brief Confirms generate_castling_moves() allows queenside castling
 *        even when B square is attacked (king doesn't pass through it).
 */
TEST(GenerateCastlingMovesTest, QueensideCastlingBSquareAttackedAllowed) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(B1);  // B square attacked but king doesn't pass through

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 2);
  EXPECT_TRUE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
  EXPECT_TRUE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test No castling when both kingside squares attacked.
 * @brief Confirms generate_castling_moves() does not generate kingside
 *        castle when both F and G are attacked.
 */
TEST(GenerateCastlingMovesTest, NoCastlingBothKingsideSquaresAttacked) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(F1);
  enemy_attacks.set(G1);

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E1, C1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test No castling when both queenside squares attacked.
 * @brief Confirms generate_castling_moves() does not generate queenside
 *        castle when both D and C are attacked.
 */
TEST(GenerateCastlingMovesTest, NoCastlingBothQueensideSquaresAttacked) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(D1);
  enemy_attacks.set(C1);

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E1, G1, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test No castling when all squares attacked.
 * @brief Confirms generate_castling_moves() does not generate any castling
 *        when all relevant squares are attacked.
 */
TEST(GenerateCastlingMovesTest, NoCastlingAllSquaresAttacked) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(F1);
  enemy_attacks.set(G1);
  enemy_attacks.set(D1);
  enemy_attacks.set(C1);

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 0);
}

/**
 * @test Black kingside castling F square attacked.
 * @brief Confirms generate_castling_moves() does not generate kingside
 *        castle for black when F8 is attacked.
 */
TEST(GenerateCastlingMovesTest, BlackKingsideCastlingFSquareAttacked) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(F8);

  generate_castling_moves(moves, board, Color::BLACK, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E8, C8, pieces::NO_PIECE, false, false, true}));
  EXPECT_FALSE(contains_move(moves, {E8, G8, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test Black queenside castling D square attacked.
 * @brief Confirms generate_castling_moves() does not generate queenside
 *        castle for black when D8 is attacked.
 */
TEST(GenerateCastlingMovesTest, BlackQueensideCastlingDSquareAttacked) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  Bitboard enemy_attacks = Bitboard::Zeros();
  enemy_attacks.set(D8);

  generate_castling_moves(moves, board, Color::BLACK, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, {E8, G8, pieces::NO_PIECE, false, false, true}));
  EXPECT_FALSE(contains_move(moves, {E8, C8, pieces::NO_PIECE, false, false, true}));
}

/**
 * @test Move list accumulates correctly.
 * @brief Confirms generate_castling_moves() appends to existing moves.
 */
TEST(GenerateCastlingMovesTest, MoveListAccumulates) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  moves.emplace_back(Move::make(A1, A2));

  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 3);
  EXPECT_TRUE(contains_move(moves, {A1, A2, pieces::NO_PIECE, false, false, false}));
}

/**
 * @test Castling move properties correct.
 * @brief Confirms castling moves have correct flags set.
 */
TEST(GenerateCastlingMovesTest, CastlingMovePropertiesCorrect) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  for (const Move& move : moves) {
    EXPECT_EQ(move.from, E1);
    EXPECT_TRUE(move.is_castling);
    EXPECT_FALSE(move.is_capture);
    EXPECT_FALSE(move.is_en_passant);
    EXPECT_FALSE(move.promotion.is_valid());
  }
}

/**
 * @test Starting position allows castling with rights.
 * @brief Confirms generate_castling_moves() generates castling from
 *        starting position when squares are clear.
 */
TEST(GenerateCastlingMovesTest, StartingPositionWithClearSquares) {
  const Board board("r3k2r/pppppppp/8/8/8/8/PPPPPPPP/R3K2R w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 2);
}

/**
 * @test Multiple checks prevent castling.
 * @brief Confirms generate_castling_moves() does not generate castling
 *        when multiple checkers are present.
 */
TEST(GenerateCastlingMovesTest, MultipleChecksPreventCastling) {
  const Board board("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");

  MoveList moves;
  Bitboard checkers = Bitboard::Zeros();
  checkers.set(D8);
  checkers.set(F8);
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  EXPECT_EQ(moves.size(), 0);
}

/**
 * @test Empty board with rights but wrong position.
 * @brief Confirms generate_castling_moves() relies on can_castle checks
 *        to verify piece positions (not directly tested here).
 */
TEST(GenerateCastlingMovesTest, CastlingRightsButEmptyBoard) {
  const Board board("8/8/8/8/8/8/8/8 w KQkq - 0 1");

  MoveList moves;
  const Bitboard checkers = Bitboard::Zeros();
  const Bitboard enemy_attacks = Bitboard::Zeros();

  generate_castling_moves(moves, board, Color::WHITE, checkers, enemy_attacks);

  // Should generate no moves because can_castle_kingside/queenside will fail
  EXPECT_EQ(moves.size(), 0);
}

}  // namespace bitbishop::testing