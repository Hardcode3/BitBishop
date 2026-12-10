
#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/engine/ordering.hpp>
#include <bitbishop/engine/search.hpp>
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
  };

  for (const TestCase& cas : cases) {
    Board board(cas.fen);
    Position position(board);
    SearchContext context;
    EXPECT_EQ(negamax(position, cas.depth, ALPHA_INIT, BETA_INIT, 0, context).score, cas.score) << cas.fen;
  }
}

}  // namespace bitbishop::testing