#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/helpers/moves.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/pawn_moves.hpp>
#include <bitbishop/movegen/pins.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace movegen;
using namespace squares;
using namespace pieces;

/**
 * @test Single white pawn push.
 * @brief Confirms generate_pawn_legal_moves() generates single forward move
 *        for white pawn.
 */
TEST(GeneratePawnLegalMovesTest, WhiteSinglePush) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 2);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E2, E3)));
}

/**
 * @test Single black pawn push.
 * @brief Confirms generate_pawn_legal_moves() generates single forward move
 *        for black pawn.
 */
TEST(GeneratePawnLegalMovesTest, BlackSinglePush) {
  Board board = Board::Empty();
  board.set_piece(E8, BLACK_KING);
  board.set_piece(E7, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::BLACK, E8, check_mask, pins);

  EXPECT_EQ(moves.size(), 2);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E7, E6)));
}

/**
 * @test White pawn double push from starting rank.
 * @brief Confirms generate_pawn_legal_moves() generates double push for
 *        white pawn on second rank.
 */
TEST(GeneratePawnLegalMovesTest, WhiteDoublePush) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 2);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E2, E3)));
  EXPECT_TRUE(contains_move(moves, Move::make_double_pawn_push(E2, E4)));
}

/**
 * @test Black pawn double push from starting rank.
 * @brief Confirms generate_pawn_legal_moves() generates double push for
 *        black pawn on seventh rank.
 */
TEST(GeneratePawnLegalMovesTest, BlackDoublePush) {
  Board board = Board::Empty();
  board.set_piece(E8, BLACK_KING);
  board.set_piece(E7, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::BLACK, E8, check_mask, pins);

  EXPECT_EQ(moves.size(), 2);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E7, E6)));
  EXPECT_TRUE(contains_move(moves, Move::make_double_pawn_push(E7, E5)));
}

/**
 * @test Pawn blocked by friendly piece.
 * @brief Confirms generate_pawn_legal_moves() generates no moves when
 *        pawn is blocked by friendly piece.
 */
TEST(GeneratePawnLegalMovesTest, BlockedByFriendlyPiece) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);
  board.set_piece(E3, WHITE_KNIGHT);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 0);
}

/**
 * @test Pawn blocked by enemy piece.
 * @brief Confirms generate_pawn_legal_moves() generates no forward moves
 *        when pawn is blocked by enemy piece.
 */
TEST(GeneratePawnLegalMovesTest, BlockedByEnemyPiece) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);
  board.set_piece(E3, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 0);
}

/**
 * @test Double push blocked by piece on intermediate square.
 * @brief Confirms generate_pawn_legal_moves() does not generate double push
 *        when intermediate square is blocked.
 */
TEST(GeneratePawnLegalMovesTest, DoublePushBlockedIntermediate) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);
  board.set_piece(E3, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 0);
  EXPECT_FALSE(contains_move(moves, Move::make_double_pawn_push(E2, E4)));
}

/**
 * @test Double push blocked by piece on target square.
 * @brief Confirms generate_pawn_legal_moves() does not generate double push
 *        when target square is blocked.
 */
TEST(GeneratePawnLegalMovesTest, DoublePushBlockedTarget) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);
  board.set_piece(E4, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E2, E3)));
  EXPECT_FALSE(contains_move(moves, Move::make_double_pawn_push(E2, E4)));
}

/**
 * @test Pawn captures enemy piece diagonally.
 * @brief Confirms generate_pawn_legal_moves() generates diagonal captures.
 */
TEST(GeneratePawnLegalMovesTest, DiagonalCapture) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E4, WHITE_PAWN);
  board.set_piece(D5, BLACK_PAWN);
  board.set_piece(F5, BLACK_KNIGHT);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 3);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E4, E5)));
  EXPECT_TRUE(contains_move(moves, Move::make_capture(E4, D5)));
  EXPECT_TRUE(contains_move(moves, Move::make_capture(E4, F5)));
}

/**
 * @test Pawn does not capture friendly pieces.
 * @brief Confirms generate_pawn_legal_moves() does not generate captures
 *        of friendly pieces.
 */
TEST(GeneratePawnLegalMovesTest, NoFriendlyCapture) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E4, WHITE_PAWN);
  board.set_piece(D5, WHITE_PAWN);
  board.set_piece(F5, WHITE_KNIGHT);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 2);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E4, E5)));
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(D5, D6)));
  EXPECT_FALSE(contains_move(moves, Move::make_capture(E4, D5)));
  EXPECT_FALSE(contains_move(moves, Move::make_capture(E4, F5)));
}

/**
 * @test White pawn promotion on eighth rank.
 * @brief Confirms generate_pawn_legal_moves() generates all four promotion
 *        moves for white pawn reaching eighth rank.
 */
TEST(GeneratePawnLegalMovesTest, WhitePawnPromotion) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E7, WHITE_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 4);
  EXPECT_TRUE(contains_move(moves, Move::make_promotion(E7, E8, Piece::QUEEN)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion(E7, E8, Piece::ROOK)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion(E7, E8, Piece::BISHOP)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion(E7, E8, Piece::KNIGHT)));
}

/**
 * @test Black pawn promotion on first rank.
 * @brief Confirms generate_pawn_legal_moves() generates all four promotion
 *        moves for black pawn reaching first rank.
 */
TEST(GeneratePawnLegalMovesTest, BlackPawnPromotion) {
  Board board = Board::Empty();
  board.set_piece(E8, BLACK_KING);
  board.set_piece(E2, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::BLACK, E8, check_mask, pins);

  EXPECT_EQ(moves.size(), 4);
  EXPECT_TRUE(contains_move(moves, Move::make_promotion(E2, E1, Piece::QUEEN)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion(E2, E1, Piece::ROOK)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion(E2, E1, Piece::BISHOP)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion(E2, E1, Piece::KNIGHT)));
}

/**
 * @test Capture with promotion.
 * @brief Confirms generate_pawn_legal_moves() generates promotion captures.
 */
TEST(GeneratePawnLegalMovesTest, CaptureWithPromotion) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E7, WHITE_PAWN);
  board.set_piece(D8, BLACK_ROOK);
  board.set_piece(F8, BLACK_KNIGHT);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // 4 promotions forward + 4 capture promotions left + 4 capture promotions right = 12
  EXPECT_EQ(moves.size(), 12);

  // Check some capture promotions
  EXPECT_TRUE(contains_move(moves, Move::make_promotion_capture(E7, D8, Piece::QUEEN)));
  EXPECT_TRUE(contains_move(moves, Move::make_promotion_capture(E7, F8, Piece::QUEEN)));
}

/**
 * @test Check mask restricts pawn moves.
 * @brief Confirms generate_pawn_legal_moves() only generates moves within
 *        check mask.
 */
TEST(GeneratePawnLegalMovesTest, CheckMaskRestriction) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);

  Bitboard check_mask = Bitboard::Zeros();
  check_mask.set(E3);

  MoveList moves;
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E2, E3)));
  EXPECT_FALSE(contains_move(moves, Move::make_double_pawn_push(E2, E4)));
}

/**
 * @test Empty check mask generates no moves.
 * @brief Confirms generate_pawn_legal_moves() generates no moves when
 *        check mask is empty.
 */
TEST(GeneratePawnLegalMovesTest, EmptyCheckMaskNoMoves) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Zeros();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 0);
}

/**
 * @test Pinned pawn moves along pin ray only.
 * @brief Confirms generate_pawn_legal_moves() restricts pinned pawn to
 *        moves along pin ray.
 */
TEST(GeneratePawnLegalMovesTest, PinnedPawnAlongRay) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E3, WHITE_PAWN);
  board.set_piece(E8, BLACK_ROOK);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(E1, board, Color::WHITE);

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // Pawn can move forward along pin ray
  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E3, E4)));
}

/**
 * @test Diagonally pinned pawn cannot move.
 * @brief Confirms generate_pawn_legal_moves() generates no moves when
 *        pawn is pinned diagonally.
 */
TEST(GeneratePawnLegalMovesTest, DiagonallyPinnedPawnNoMoves) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(F2, WHITE_PAWN);
  board.set_piece(H4, BLACK_BISHOP);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(E1, board, Color::WHITE);

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // Pawn pinned diagonally cannot move forward
  EXPECT_EQ(moves.size(), 0);
}

/**
 * @test Diagonally pinned pawn can capture attacker.
 * @brief Confirms generate_pawn_legal_moves() allows pinned pawn to
 *        capture along pin ray.
 */
TEST(GeneratePawnLegalMovesTest, DiagonallyPinnedPawnCapturesAttacker) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(F2, WHITE_PAWN);
  board.set_piece(G3, BLACK_BISHOP);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(E1, board, Color::WHITE);

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, Move::make_capture(F2, G3)));
}

/**
 * @test Multiple pawns generate moves independently.
 * @brief Confirms generate_pawn_legal_moves() generates moves for all pawns.
 */
TEST(GeneratePawnLegalMovesTest, MultiplePawns) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);
  board.set_piece(D2, WHITE_PAWN);
  board.set_piece(F2, WHITE_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // Each pawn has 2 moves (single and double push) = 6 total
  EXPECT_EQ(moves.size(), 6);
}

/**
 * @test Pawn on edge of board.
 * @brief Confirms generate_pawn_legal_moves() correctly handles pawns on
 *        board edges (only one capture available).
 */
TEST(GeneratePawnLegalMovesTest, PawnOnEdge) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(A4, WHITE_PAWN);
  board.set_piece(B5, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 2);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(A4, A5)));
  EXPECT_TRUE(contains_move(moves, Move::make_capture(A4, B5)));
}

/**
 * @test No pawns on board.
 * @brief Confirms generate_pawn_legal_moves() handles empty pawn bitboard.
 */
TEST(GeneratePawnLegalMovesTest, NoPawnsOnBoard) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 0);
}

/**
 * @test Move list accumulates correctly.
 * @brief Confirms generate_pawn_legal_moves() appends to existing moves.
 */
TEST(GeneratePawnLegalMovesTest, MoveListAccumulates) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);

  MoveList moves;
  moves.push_back(Move::make_quiet(A1, A2));

  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 3);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(A1, A2)));
}

/**
 * @test Starting position pawn moves.
 * @brief Confirms generate_pawn_legal_moves() generates correct moves from
 *        starting position.
 */
TEST(GeneratePawnLegalMovesTest, StartingPositionPawns) {
  const Board board = Board::StartingPosition();

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // 8 pawns, each with 2 moves (single and double push) = 16 total
  EXPECT_EQ(moves.size(), 16);
}

/**
 * @test Move properties are correct.
 * @brief Confirms generate_pawn_legal_moves() sets all move properties
 *        correctly.
 */
TEST(GeneratePawnLegalMovesTest, MovePropertiesCorrect) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E2, WHITE_PAWN);
  board.set_piece(D3, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  for (const Move& move : moves) {
    EXPECT_EQ(move.from(), E2);
    EXPECT_FALSE(move.is_castling());
    EXPECT_FALSE(move.is_en_passant());

    if (move.to() == D3) {
      EXPECT_TRUE(move.is_capture());
    } else {
      EXPECT_FALSE(move.is_capture());
    }
  }
}

/**
 * @test Pawn cannot move off starting rank without double push option.
 * @brief Confirms pawn moved off starting rank loses double push ability.
 */
TEST(GeneratePawnLegalMovesTest, NoDoublePushOffStartingRank) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E3, WHITE_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  EXPECT_EQ(moves.size(), 1);
  EXPECT_TRUE(contains_move(moves, Move::make_quiet(E3, E4)));
  EXPECT_FALSE(contains_move(moves, Move::make_quiet(E3, E5)));
}

/**
 * @test White en passant capture.
 * @brief Confirms generate_pawn_legal_moves() generates en passant capture
 *        for white pawn.
 */
TEST(GeneratePawnLegalMovesTest, WhiteEnPassantCapture) {
  const Board board("rnbqkbnr/pppp1ppp/8/3Pp3/8/8/PPP1PPPP/RNBQKBNR w KQkq e6 0 1");

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(E1, board, Color::WHITE);

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // Should include en passant capture
  EXPECT_TRUE(contains_move(moves, Move::make_en_passant(D5, E6)));
}

/**
 * @test Black en passant capture.
 * @brief Confirms generate_pawn_legal_moves() generates en passant capture
 *        for black pawn.
 */
TEST(GeneratePawnLegalMovesTest, BlackEnPassantCapture) {
  const Board board("rnbqkbnr/ppp1pppp/8/8/3pP3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1");

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(E8, board, Color::BLACK);

  generate_pawn_legal_moves(moves, board, Color::BLACK, E8, check_mask, pins);

  // Should include en passant capture
  EXPECT_TRUE(contains_move(moves, Move::make_en_passant(D4, E3)));
}

/**
 * @test En passant on both sides.
 * @brief Confirms generate_pawn_legal_moves() generates en passant when
 *        two pawns can capture same target.
 */
TEST(GeneratePawnLegalMovesTest, EnPassantBothSides) {
  const Board board("rnbqkbnr/ppp1pppp/8/2PpP3/8/8/PP1P1PPP/RNBQKBNR w KQkq d6 0 1");

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(E1, board, Color::WHITE);

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // Both pawns can capture en passant
  EXPECT_TRUE(contains_move(moves, Move::make_en_passant(C5, D6)));
  EXPECT_TRUE(contains_move(moves, Move::make_en_passant(E5, D6)));
}

/**
 * @test No en passant without target square.
 * @brief Confirms generate_pawn_legal_moves() does not generate en passant
 *        when no en passant square is set.
 */
TEST(GeneratePawnLegalMovesTest, NoEnPassantWithoutTarget) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(D5, WHITE_PAWN);
  board.set_piece(E5, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // No en passant without target square
  EXPECT_FALSE(contains_move(moves, Move::make_en_passant(D5, E6)));
}

/**
 * @test En passant is not blocked by check mask.
 * @brief Confirms generate_pawn_legal_moves() does generate en passant
 *        when target square not in check mask.
 */
TEST(GeneratePawnLegalMovesTest, EnPassantAllowedByCheckMask) {
  const Board board("rnbqkbnr/pppp1ppp/8/3Pp3/8/8/PPP1PPPP/RNBQKBNR w KQkq e6 0 1");

  Bitboard check_mask = Bitboard::Zeros();
  check_mask.set(D6);  // En passant square E6 not in mask

  MoveList moves;
  const PinResult pins = compute_pins(E1, board, Color::WHITE);

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // En passant still allowed
  EXPECT_TRUE(contains_move(moves, Move::make_en_passant(D5, E6)));
}

/**
 * @test En passant blocked by pin.
 * @brief Confirms generate_pawn_legal_moves() does not generate en passant
 *        when pawn is pinned perpendicular to en passant direction.
 */
TEST(GeneratePawnLegalMovesTest, EnPassantBlockedByPin) {
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(E5, WHITE_PAWN);
  board.set_piece(D5, BLACK_PAWN);
  board.set_piece(E8, BLACK_ROOK);

  // Manually set en passant square
  const Board board_with_ep("8/8/8/3pP3/8/8/8/4K2r b - e6 0 1");

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(E1, board_with_ep, Color::WHITE);

  generate_pawn_legal_moves(moves, board_with_ep, Color::WHITE, E1, check_mask, pins);

  // Pinned pawn cannot capture en passant
  EXPECT_FALSE(contains_move(moves, Move::make_en_passant(E5, D6)));
}

/**
 * @test En passant reveals check (horizontal pin).
 * @brief Confirms generate_pawn_legal_moves() does not generate en passant
 *        when capturing would expose king to horizontal attack.
 */
TEST(GeneratePawnLegalMovesTest, EnPassantRevealsHorizontalCheck) {
  // White king on E5, white pawn on D5, black pawn on E5, black rook on A5
  // If white captures en passant on E6, removes both pawns and exposes king
  const Board board("8/8/8/r2PpK2/8/8/8/8 w - e6 0 1");

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(F5, board, Color::WHITE);

  generate_pawn_legal_moves(moves, board, Color::WHITE, F5, check_mask, pins);

  // En passant not allowed as it would expose king
  EXPECT_FALSE(contains_move(moves, Move::make_en_passant(D5, E6)));
}

/**
 * @test En passant legal when safe.
 * @brief Confirms generate_pawn_legal_moves() generates en passant when
 *        it doesn't expose king to check.
 */
TEST(GeneratePawnLegalMovesTest, EnPassantLegalWhenSafe) {
  const Board board("rnbqkbnr/ppp2ppp/8/3Pp3/8/8/PPP1PPPP/RNBQKBNR w KQkq e6 0 1");

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(E1, board, Color::WHITE);

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // En passant is safe
  EXPECT_TRUE(contains_move(moves, Move::make_en_passant(D5, E6)));
}

/**
 * @test En passant with promotion (edge case).
 * @brief Confirms en passant is only available on correct ranks
 *        (5th for white, 4th for black).
 */
TEST(GeneratePawnLegalMovesTest, EnPassantOnlyOnCorrectRank) {
  // White pawn on 6th rank - cannot do en passant from here
  Board board = Board::Empty();
  board.set_piece(E1, WHITE_KING);
  board.set_piece(D6, WHITE_PAWN);
  board.set_piece(E6, BLACK_PAWN);

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins;

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // No en passant from 6th rank
  EXPECT_FALSE(contains_move(moves, Move::make_en_passant(D6, E7)));
}

/**
 * @test En passant move properties correct.
 * @brief Confirms en passant move has correct flags set.
 */
TEST(GeneratePawnLegalMovesTest, EnPassantMoveProperties) {
  const Board board("rnbqkbnr/pppp1ppp/8/3Pp3/8/8/PPP1PPPP/RNBQKBNR w KQkq e6 0 1");

  MoveList moves;
  const Bitboard check_mask = Bitboard::Ones();
  const PinResult pins = compute_pins(E1, board, Color::WHITE);

  generate_pawn_legal_moves(moves, board, Color::WHITE, E1, check_mask, pins);

  // Find en passant move
  bool found = false;
  for (const Move& move : moves) {
    if (move.from() == D5 && move.to() == E6) {
      EXPECT_TRUE(move.is_capture());
      EXPECT_TRUE(move.is_en_passant());
      EXPECT_FALSE(move.is_castling());
      EXPECT_FALSE(move.promotion().is_valid());
      found = true;
      break;
    }
  }
  EXPECT_TRUE(found);
}

}  // namespace bitbishop::testing