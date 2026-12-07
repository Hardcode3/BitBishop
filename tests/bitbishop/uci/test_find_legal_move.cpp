#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/moves/position.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/uci/uci_engine.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace bitbishop::testing {
namespace {

using namespace moves;
using namespace squares;
using namespace pieces;

/**
 * @brief Plays a sequence of UCI moves, stopping at the first one that is not legal.
 * @return Number of moves that were applied.
 */
std::size_t play_uci_moves(Position& position, const std::vector<std::string>& uci_moves) {
  std::size_t applied = 0;
  for (const std::string& uci_move : uci_moves) {
    const std::optional<Move> move = uci::find_legal_move(position.get_board(), uci_move);
    if (!move.has_value()) {
      break;
    }
    position.apply_move(*move);
    ++applied;
  }
  return applied;
}

TEST(FindLegalMoveTest, QuietMoveIsFound) {
  const Board board = Board::StartingPosition();

  const std::optional<Move> move = uci::find_legal_move(board, "e2e4");

  ASSERT_TRUE(move.has_value());
  EXPECT_EQ(move.value().from(), E2);
  EXPECT_EQ(move.value().to(), E4);
  EXPECT_FALSE(move.value().is_capture());
}

TEST(FindLegalMoveTest, IllegalMoveIsRejected) {
  const Board board = Board::StartingPosition();

  EXPECT_FALSE(uci::find_legal_move(board, "e2e5").has_value());  // pawns cannot jump 3 squares
  EXPECT_FALSE(uci::find_legal_move(board, "e7e5").has_value());  // not black's turn
}

TEST(FindLegalMoveTest, MalformedMoveIsRejected) {
  const Board board = Board::StartingPosition();

  EXPECT_FALSE(uci::find_legal_move(board, "").has_value());
  EXPECT_FALSE(uci::find_legal_move(board, "e2").has_value());
  EXPECT_FALSE(uci::find_legal_move(board, "notamove").has_value());
}

TEST(FindLegalMoveTest, PositionWithoutKingForSideToMoveHasNoLegalMove) {
  const Board board("8/8/8/8/8/4P3/8/4k3 w - - 0 1");

  EXPECT_FALSE(uci::find_legal_move(board, "e3e4").has_value());
}

TEST(FindLegalMoveTest, CaptureFlagComesFromThePosition) {
  const Board board("4k3/8/8/3p4/4N3/8/8/4K3 w - - 0 1");

  const std::optional<Move> move = uci::find_legal_move(board, "e4c5");
  ASSERT_TRUE(move.has_value());
  EXPECT_FALSE(move.value().is_capture());

  const std::optional<Move> capture = uci::find_legal_move(Board("4k3/8/8/2p5/4N3/8/8/4K3 w - - 0 1"), "e4c5");
  ASSERT_TRUE(capture.has_value());
  EXPECT_TRUE(capture.value().is_capture());
}

TEST(FindLegalMoveTest, EnPassantIsRecognized) {
  const Board board("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2");

  const std::optional<Move> move = uci::find_legal_move(board, "e5d6");

  ASSERT_TRUE(move.has_value());
  EXPECT_TRUE(move.value().is_en_passant());
  EXPECT_TRUE(move.value().is_capture());
}

TEST(FindLegalMoveTest, KingCastlingIsRecognized) {
  const Board board("4k3/8/8/8/8/8/8/4K2R w K - 0 1");

  const std::optional<Move> move = uci::find_legal_move(board, "e1g1");

  ASSERT_TRUE(move.has_value());
  EXPECT_TRUE(move.value().is_castling());
}

TEST(FindLegalMoveTest, RookMoveFromE1ToG1IsNotCastling) {
  const Board board("4k3/8/8/8/8/8/8/K3R2R w - - 0 1");

  const std::optional<Move> move = uci::find_legal_move(board, "e1g1");

  ASSERT_TRUE(move.has_value());
  EXPECT_FALSE(move.value().is_castling());
}

TEST(FindLegalMoveTest, PromotionPieceIsCaseInsensitive) {
  const Board board("8/P6k/8/8/8/8/8/K7 w - - 0 1");

  const std::optional<Move> queen = uci::find_legal_move(board, "a7a8q");
  const std::optional<Move> knight = uci::find_legal_move(board, "a7a8N");

  ASSERT_TRUE(queen.has_value());
  EXPECT_EQ(queen.value().promotion(), WHITE_QUEEN);
  ASSERT_TRUE(knight.has_value());
  EXPECT_EQ(knight.value().promotion(), WHITE_KNIGHT);
  EXPECT_FALSE(uci::find_legal_move(board, "a7a8").has_value());  // promotion piece is mandatory
}

TEST(FindLegalMoveTest, EnPassantSequenceRemovesTheCapturedPawn) {
  Board board = Board::StartingPosition();
  Position position(board);

  ASSERT_EQ(play_uci_moves(position, {"e2e4", "a7a6", "e4e5", "d7d5", "e5d6"}), 5U);

  EXPECT_EQ(board.get_fen(), "rnbqkbnr/1pp1pppp/p2P4/8/8/8/PPPP1PPP/RNBQKBNR b KQkq - 0 3");
}

TEST(FindLegalMoveTest, PieceCaptureResetsHalfmoveClock) {
  Board board = Board::StartingPosition();
  Position position(board);

  ASSERT_EQ(play_uci_moves(position, {"g1f3", "d7d5", "f3e5", "b8c6", "e5c6"}), 5U);

  EXPECT_EQ(board.get_fen(), "r1bqkbnr/ppp1pppp/2N5/3p4/8/8/PPPPPPPP/RNBQKB1R b KQkq - 0 3");
}

TEST(FindLegalMoveTest, CastlingSequenceMovesTheRook) {
  Board board = Board::StartingPosition();
  Position position(board);

  ASSERT_EQ(play_uci_moves(position, {"e2e4", "e7e5", "g1f3", "b8c6", "f1c4", "g8f6", "e1g1"}), 7U);

  EXPECT_EQ(board.get_fen(), "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQ1RK1 b kq - 5 4");
}

}  // namespace
}  // namespace bitbishop::testing
