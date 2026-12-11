#include <gtest/gtest.h>

#include <algorithm>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/engine/ordering.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cstddef>
#include <functional>
#include <iterator>
#include <ranges>
#include <tuple>
#include <vector>

namespace bitbishop::testing {

using namespace engine;
using namespace squares;

static_assert(std::input_iterator<OrderedMoves::iterator>);
static_assert(std::sentinel_for<std::default_sentinel_t, OrderedMoves::iterator>);

namespace {

/// Kiwipete: every kind of move but promotions, https://www.chessprogramming.org/Perft_Results#Position_2
constexpr const char* KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

/// White can promote on b8 or by taking the rook a8, take the pawn f3 with the knight, or play a quiet move
constexpr const char* PROMOTIONS = "r3k3/1P6/8/8/8/5p2/8/4K1N1 w - - 0 1";

/// The moves in the order OrderedMoves hands them out, for the main search
std::vector<Move> ordered(MoveList& moves, const Board& board, const OrderingTables& tables, int ply,
                          Move priority_move) {
  std::vector<Move> result;
  for (const Move move : OrderedMoves(moves, board, tables, ply, priority_move)) {
    result.push_back(move);
  }
  return result;
}

/// The captures in the order OrderedMoves hands them out, for the quiescence search
std::vector<Move> ordered_captures(MoveList& captures, const Board& board) {
  std::vector<Move> result;
  for (const Move move : OrderedMoves(captures, board)) {
    result.push_back(move);
  }
  return result;
}

bool is_underpromotion(Move move) { return move.is_promotion() && move.promotion_type() != Piece::QUEEN; }

}  // namespace

TEST(MvvLvaTest, ExtremeCapturesScoreTheBounds) {
  // mvv_lva() only reads the attacker and the victim: the white king e2 takes the pawn d3, the pawn c4 the queen d5
  const Board board("7k/8/8/3q4/2P5/3p4/4K3/8 w - - 0 1");

  EXPECT_EQ(mvv_lva(board, Move::make_capture(E2, D3)), MVV_LVA_MIN);
  EXPECT_EQ(mvv_lva(board, Move::make_capture(C4, D5)), MVV_LVA_MAX);
}

TEST(MvvLvaTest, EnPassantScoresAsPawnTakesPawn) {
  // The pawn d5 just moved two squares: the pawn e5 takes it en passant, landing on the empty square d6
  const Board en_passant("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1");
  const Board pawn_takes_pawn("4k3/8/3p4/4P3/8/8/8/4K3 w - - 0 1");

  EXPECT_EQ(mvv_lva(en_passant, Move::make_en_passant(E5, D6)), mvv_lva(pawn_takes_pawn, Move::make_capture(E5, D6)));
}

TEST(OrderedMovesTest, ReturnsEveryMoveOnceAndLeavesTheListInThatOrder) {
  const Board board(KIWIPETE);
  MoveList moves;
  movegen::generate_legal_moves(moves, board);
  const std::vector<Move> generated(moves.begin(), moves.end());
  const OrderingTables tables{};

  const std::vector<Move> result = ordered(moves, board, tables, 0, Move::null());

  EXPECT_EQ(result.size(), generated.size());
  EXPECT_TRUE(std::ranges::is_permutation(result, generated));
  EXPECT_TRUE(std::ranges::equal(moves, result));
}

TEST(OrderedMovesTest, EmptyListYieldsNoMove) {
  const Board board;
  MoveList moves;
  const OrderingTables tables{};

  OrderedMoves main_search(moves, board, tables, 0, Move::null());
  OrderedMoves quiescence(moves, board);

  EXPECT_TRUE(main_search.begin() == std::default_sentinel);
  EXPECT_TRUE(quiescence.begin() == std::default_sentinel);
}

TEST(OrderedMovesTest, PostfixIncrementWalksLikePrefixIncrement) {
  const Board board(KIWIPETE);
  MoveList moves;
  movegen::generate_legal_moves(moves, board);
  MoveList copy = moves;
  const OrderingTables tables{};
  const std::vector<Move> expected = ordered(copy, board, tables, 0, Move::null());

  std::vector<Move> result;
  OrderedMoves range(moves, board, tables, 0, Move::null());
  for (auto it = range.begin(); it != std::default_sentinel; it++) {
    result.push_back(*it);
  }

  EXPECT_EQ(result, expected);
}

TEST(OrderedMovesTest, PawnTakesQueenBeforeQueenTakesPawn) {
  const Board board("7k/p7/8/3q4/Q1P5/8/8/4K3 w - - 0 1");
  MoveList captures;
  movegen::generate_legal_capture_moves(captures, board);

  const std::vector<Move> result = ordered_captures(captures, board);

  ASSERT_EQ(result.size(), 2U);
  EXPECT_EQ(result[0], Move::make_capture(C4, D5));
  EXPECT_EQ(result[1], Move::make_capture(A4, A7));
}

TEST(OrderedMovesTest, CapturesComeByVictimThenByAttacker) {
  // The queen b4 can take the rook b5, and the pawn b2, the knight e2 and the queen can take the bishop c3
  const Board board("4k3/8/8/1r6/1Q6/2b5/1P2N3/7K w - - 0 1");
  MoveList captures;
  movegen::generate_legal_capture_moves(captures, board);
  const std::vector<Move> expected = {
      Move::make_capture(B4, B5),  // The most valuable victim, whatever its attacker
      Move::make_capture(B2, C3),  // Then the same victim, least valuable attacker first
      Move::make_capture(E2, C3),
      Move::make_capture(B4, C3),
  };

  EXPECT_EQ(ordered_captures(captures, board), expected);
}

TEST(OrderedMovesTest, PriorityMoveComesFirst) {
  const Board board;
  MoveList moves;
  movegen::generate_legal_moves(moves, board);
  const OrderingTables tables{};
  const Move priority_move = Move::make_quiet(G1, F3);

  const std::vector<Move> result = ordered(moves, board, tables, 0, priority_move);

  ASSERT_FALSE(result.empty());
  EXPECT_EQ(result.front(), priority_move);
}

TEST(OrderedMovesTest, KillersThenHistoryBeforeOtherQuietMoves) {
  const Board board;
  MoveList moves;
  movegen::generate_legal_moves(moves, board);
  OrderingTables tables{};
  tables.store_killer(3, Move::make_quiet(B1, C3));
  tables.store_killer(3, Move::make_quiet(G1, F3));
  tables.update_history(Color::WHITE, Move::make_double_pawn_push(E2, E4), 4);

  const std::vector<Move> result = ordered(moves, board, tables, 3, Move::null());

  ASSERT_GE(result.size(), 3U);
  EXPECT_EQ(result[0], Move::make_quiet(G1, F3));
  EXPECT_EQ(result[1], Move::make_quiet(B1, C3));
  EXPECT_EQ(result[2], Move::make_double_pawn_push(E2, E4));
}

TEST(OrderedMovesTest, TiersComeInOrder) {
  const Board board(PROMOTIONS);
  MoveList moves;
  movegen::generate_legal_moves(moves, board);
  constexpr int PLY = 2;
  constexpr std::size_t DEEP = 10;
  OrderingTables tables{};
  tables.store_killer(PLY, Move::make_quiet(E1, F1));
  tables.store_killer(PLY, Move::make_quiet(E1, D2));
  tables.store_killer(PLY + 1, Move::make_quiet(E1, D1));  // Killer of another ply: no bonus here
  tables.update_history(Color::WHITE, Move::make_quiet(G1, H3), 1);
  tables.update_history(Color::BLACK, Move::make_quiet(G1, E2), DEEP);  // Black's history: no bonus for white
  const Move priority_move = Move::make_promotion(B7, B8, Piece::KNIGHT);
  const std::vector<Move> best_first = {
      priority_move,  // Even an underpromotion
      Move::make_promotion_capture(B7, A8, Piece::QUEEN),
      Move::make_promotion(B7, B8, Piece::QUEEN),
      Move::make_capture(G1, F3),
      Move::make_quiet(E1, D2),  // Most recent killer
      Move::make_quiet(E1, F1),  // Older killer
      Move::make_quiet(G1, H3),  // History
  };
  // Quiet moves without killer or history: tied, in any order
  const std::vector<Move> untaught_quiet_moves = {
      Move::make_quiet(E1, D1),
      Move::make_quiet(E1, F2),
      Move::make_quiet(G1, E2),
  };

  const std::vector<Move> result = ordered(moves, board, tables, PLY, priority_move);

  ASSERT_GT(result.size(), best_first.size() + untaught_quiet_moves.size());
  const auto quiet_begin = result.begin() + std::ssize(best_first);
  const auto underpromotions_begin = quiet_begin + std::ssize(untaught_quiet_moves);
  EXPECT_EQ(std::vector<Move>(result.begin(), quiet_begin), best_first);
  EXPECT_TRUE(std::is_permutation(quiet_begin, underpromotions_begin, untaught_quiet_moves.begin()));
  EXPECT_TRUE(std::all_of(underpromotions_begin, result.end(), is_underpromotion));
}

TEST(OrderedMovesTest, ScoresNeverIncrease) {
  const Board board(KIWIPETE);
  MoveList moves;
  movegen::generate_legal_moves(moves, board);
  constexpr int PLY = 1;
  OrderingTables tables{};
  tables.store_killer(PLY, Move::make_quiet(A1, B1));
  tables.store_killer(PLY, Move::make_quiet(H1, G1));
  tables.update_history(Color::WHITE, Move::make_quiet(D2, C1), 3);
  tables.update_history(Color::WHITE, Move::make_quiet(F3, F4), 2);
  const Move priority_move = Move::make_quiet(E5, D3);

  const std::vector<Move> result = ordered(moves, board, tables, PLY, priority_move);

  std::vector<int> scores;
  scores.reserve(result.size());
  for (const Move move : result) {
    scores.push_back(score_move(move, board, tables, PLY, priority_move));
  }
  EXPECT_TRUE(std::ranges::is_sorted(scores, std::greater{}));
  ASSERT_FALSE(result.empty());
  EXPECT_EQ(result.front(), priority_move);
}

TEST(ScoreMoveTest, EachKindOfMoveScoresItsTier) {
  const Board board(PROMOTIONS);
  constexpr int PLY = 2;
  OrderingTables tables{};
  tables.store_killer(PLY, Move::make_quiet(E1, F1));
  tables.store_killer(PLY, Move::make_quiet(E1, D2));
  const Move history_move = Move::make_quiet(G1, H3);
  tables.update_history(Color::WHITE, history_move, 3);
  const Move priority_move = Move::make_quiet(E1, F2);
  const auto score = [&](Move move) { return score_move(move, board, tables, PLY, priority_move); };
  const Move capture = Move::make_capture(G1, F3);
  const Move promotion_capture = Move::make_promotion_capture(B7, A8, Piece::QUEEN);

  EXPECT_EQ(score(priority_move), OrderingScores::PRIORITY);
  EXPECT_EQ(score(promotion_capture),
            OrderingScores::CAPTURE + mvv_lva(board, promotion_capture) + OrderingScores::QUEEN_PROMOTION_BONUS);
  EXPECT_EQ(score(Move::make_promotion(B7, B8, Piece::QUEEN)),
            OrderingScores::CAPTURE + OrderingScores::QUEEN_PROMOTION_BONUS);
  EXPECT_EQ(score(capture), OrderingScores::CAPTURE + mvv_lva(board, capture));
  EXPECT_EQ(score(Move::make_quiet(E1, D2)), OrderingScores::KILLER_1);
  EXPECT_EQ(score(Move::make_quiet(E1, F1)), OrderingScores::KILLER_2);
  EXPECT_EQ(score(history_move), OrderingScores::QUIET + tables.get_history_score(Color::WHITE, history_move));
  EXPECT_EQ(score(Move::make_quiet(E1, D1)), OrderingScores::QUIET);
  EXPECT_EQ(score(Move::make_promotion(B7, B8, Piece::ROOK)), OrderingScores::UNDERPROMOTION);
  EXPECT_EQ(score(Move::make_promotion_capture(B7, A8, Piece::KNIGHT)), OrderingScores::UNDERPROMOTION);
}

TEST(OrderingTablesTest, DefaultInitializedTablesAreEmpty) {
  // A const object without initializer only compiles if every member has a default member initializer
  const OrderingTables tables;

  EXPECT_TRUE(std::ranges::all_of(tables.killers | std::views::join, &Move::is_null));
  EXPECT_TRUE(
      std::ranges::all_of(tables.history | std::views::join | std::views::join, [](int score) { return score == 0; }));
}

TEST(OrderingTablesTest, StoringSameKillerTwiceKeepsTheSecondDifferentKiller) {
  constexpr int PLY = 4;
  OrderingTables tables{};
  const Move first = Move::make_quiet(G1, F3);
  const Move second = Move::make_quiet(B1, C3);
  tables.store_killer(PLY, second);
  tables.store_killer(PLY, first);

  tables.store_killer(PLY, first);

  EXPECT_EQ(tables.killers[PLY][0], first);
  EXPECT_EQ(tables.killers[PLY][1], second);
}

TEST(OrderingTablesTest, NewKillerPushesTheOldestOut) {
  constexpr int PLY = 4;
  OrderingTables tables{};
  const Move older = Move::make_quiet(B1, C3);
  const Move newest = Move::make_double_pawn_push(E2, E4);
  tables.store_killer(PLY, Move::make_quiet(G1, F3));
  tables.store_killer(PLY, older);

  tables.store_killer(PLY, newest);

  EXPECT_EQ(tables.killers[PLY][0], newest);
  EXPECT_EQ(tables.killers[PLY][1], older);
  EXPECT_TRUE(tables.killers[PLY - 1][0].is_null());  // Each ply has its own killers
  EXPECT_TRUE(tables.killers[PLY + 1][0].is_null());
}

TEST(OrderingTablesTest, HistoryAddsTheSquareOfTheDepth) {
  OrderingTables tables{};
  const Move move = Move::make_quiet(G1, F3);
  constexpr int SQUARES_SUM = (3 * 3) + (4 * 4);

  tables.update_history(Color::WHITE, move, 3);
  tables.update_history(Color::WHITE, move, 4);

  EXPECT_EQ(tables.get_history_score(Color::WHITE, move), SQUARES_SUM);
  EXPECT_EQ(tables.get_history_score(Color::BLACK, move), 0);  // Each side has its own table
  EXPECT_EQ(tables.get_history_score(Color::WHITE, Move::make_quiet(B1, C3)), 0);
}

TEST(OrderingTablesTest, HistoryIsHalvedBeforeReachingKillerMovesScores) {
  OrderingTables tables{};
  const Move move = Move::make_quiet(G1, F3);
  const Move other = Move::make_quiet(B1, C3);
  constexpr int OTHER_SCORE = 4 * 4;
  tables.update_history(Color::WHITE, other, 4);
  tables.update_history(Color::BLACK, other, 4);

  constexpr std::size_t DEEP = 50;
  constexpr int REWARD = static_cast<int>(DEEP * DEEP);
  const int rewards_below_max = (OrderingScores::HISTORY_MAX - 1) / REWARD;
  for (int i = 0; i < rewards_below_max; ++i) {
    tables.update_history(Color::WHITE, move, DEEP);
  }
  EXPECT_EQ(tables.get_history_score(Color::WHITE, move), rewards_below_max * REWARD);  // Not halved yet
  EXPECT_EQ(tables.get_history_score(Color::WHITE, other), OTHER_SCORE);

  tables.update_history(Color::WHITE, move, DEEP);  // Reaches HISTORY_MAX: white's whole table is halved

  EXPECT_EQ(tables.get_history_score(Color::WHITE, move), (rewards_below_max + 1) * REWARD / 2);
  EXPECT_LT(tables.get_history_score(Color::WHITE, move), OrderingScores::HISTORY_MAX);
  EXPECT_EQ(tables.get_history_score(Color::WHITE, other), OTHER_SCORE / 2);
  EXPECT_EQ(tables.get_history_score(Color::BLACK, other), OTHER_SCORE);  // Black's table is untouched
}

TEST(OrderingTablesDeathTest, StoringKillerAtNegativePlyAsserts) {
  OrderingTables tables{};

  EXPECT_ASSERTION_FAILURE(tables.store_killer(-1, Move::make_quiet(G1, F3)), "Assertion.*ply >= 0");
}

TEST(OrderingTablesDeathTest, StoringKillerAtMaxPlyAsserts) {
  OrderingTables tables{};

  EXPECT_ASSERTION_FAILURE(tables.store_killer(static_cast<int>(MAX_PLY), Move::make_quiet(G1, F3)),
                           "Assertion.*MAX_PLY");
}

TEST(OrderedMovesDeathTest, QuiescenceOrderingOfQuietMoveAsserts) {
  const Board board;
  MoveList moves;
  movegen::generate_legal_moves(moves, board);

  EXPECT_ASSERTION_FAILURE(std::ignore = OrderedMoves(moves, board), "Assertion.*is_capture");
}

}  // namespace bitbishop::testing
