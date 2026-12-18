#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/engine/search.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/moves/position.hpp>
#include <cstddef>
#include <vector>

namespace bitbishop::testing {

using namespace moves;
using namespace engine;

// A full window alpha-beta search returns the same root score whatever the move order.
// Ordering changes node counts but never the score.
TEST(SearchScoresTest, FixedDepthScoresDoNotDependOnMoveOrdering) {
  struct TestCase {
    const char* fen;
    std::size_t depth;
    int score;
  };
  const std::vector<TestCase> cases = {
      {.fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", .depth = 5, .score = 40},
      {.fen = "r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 3 3", .depth = 4, .score = -30},
      {.fen = "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", .depth = 5, .score = 140},
      {.fen = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", .depth = 2, .score = 75},
  };

  for (const TestCase& cas : cases) {
    Board board(cas.fen);
    Position position(board);
    SearchContext context;
    EXPECT_EQ(negamax(position, cas.depth, ALPHA_INIT, BETA_INIT, 0, context).score, cas.score) << cas.fen;
  }
}

// The priority move only changes which move is searched first: whichever root move it is, the score is the same.
TEST(SearchScoresTest, FixedDepthScoreDoesNotDependOnThePriorityMove) {
  Board board("r1bqkbnr/pppp1ppp/2n5/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 3 3");
  Position position(board);
  constexpr std::size_t DEPTH = 3;
  SearchContext reference_context;
  const int reference_score = negamax(position, DEPTH, ALPHA_INIT, BETA_INIT, 0, reference_context).score;
  MoveList root_moves;
  movegen::generate_legal_moves(root_moves, board);

  for (const Move priority_move : root_moves) {
    SearchContext context;
    context.previous_best_move = priority_move;
    EXPECT_EQ(negamax(position, DEPTH, ALPHA_INIT, BETA_INIT, 0, context).score, reference_score) << priority_move;
  }
}

}  // namespace bitbishop::testing
