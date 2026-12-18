#include <BitBishop.h>
#include <gtest/gtest.h>

#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/helpers/async.hpp>
#include <bitbishop/helpers/blocking_stream.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/uci/search_limits.hpp>
#include <bitbishop/uci/uci_engine.hpp>
#include <chrono>
#include <cstddef>
#include <format>
#include <ios>
#include <memory>
#include <ostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <thread>

namespace bitbishop::testing {
namespace {

using namespace squares;
using namespace std::chrono;

// Time given to the engine before a test checks that a command had no effect: no output, no board change, no end of
// search
constexpr milliseconds NO_EFFECT_WAIT(50);

// Clock time and increment of the side to move in the "go wtime" and "go btime" tests
constexpr int CLOCK_TIME_MS = 10'000;
constexpr int CLOCK_INCREMENT_MS = 100;

/**
 * @brief GoogleTest fixture for exercising UciEngine in a realistic threaded setup.
 *
 * This fixture reproduces the behavior of a real UCI session by decoupling
 * input and output across two threads:
 *
 * - The engine runs in its own thread and executes UciEngine::loop().
 * - The test thread acts as the GUI/client, sending commands and observing output.
 *
 * ### I/O Model
 *
 * Input (stdin simulation):
 * - Implemented via BlockingIStream (std::istream-compatible).
 * - Pull-based and blocking: the engine consumes input using std::getline().
 * - The engine thread blocks while waiting for data, mimicking std::cin behavior.
 * - The test thread produces input via write(), which appends to an internal buffer
 *   and notifies the waiting engine thread.
 *
 * Output (stdout simulation):
 * - Captured using std::stringstream.
 * - Push-based: the engine writes output immediately.
 * - The test thread passively inspects output (e.g., via polling or wait_for).
 * - No synchronization is required for output access in this setup.
 *
 * ### Thread Interaction
 *
 *                 ┌────────────────────┐
 *                 │ BlockingIStream    │
 *                 │ (std::istream)     │
 *                 └─────────┬──────────┘
 *                           │
 *                           ▼
 *                 ┌────────────────────┐
 *                 │ BlockingStreamBuf  │
 *                 │ buffer_ = ""       │
 *                 └─────────┬──────────┘
 *                           │
 *         ┌─────────────────┴─────────────────┐
 *         ▼                                   ▼
 * [Test thread]                        [Engine thread]
 *
 * write("uci\n")                          getline()
 *  pushes data eagerly            pulls data lazily (blocking)
 *      │                                     │
 *      ▼                                     ▼
 * buffer_ += "uci\n"                     underflow()
 * notify_one()                               │
 *                                            ▼
 *                                      reads 'u','c','i','\n'
 *                                            │
 *                                            ▼
 *                                      returns "uci"
 *
 * ### Lifecycle
 *
 * - SetUp():
 *     - Instantiates the engine with simulated input/output streams.
 *     - Launches the engine loop in a dedicated thread.
 *
 * - TearDown():
 *     - Sends the "quit" command to terminate the loop.
 *     - Closes the input stream to unblock any pending reads.
 *     - Joins the engine thread to ensure clean shutdown.
 *
 * This fixture is intended for integration-style tests where realistic
 * concurrency and blocking behavior are required.
 */
class UciEngineTest : public ::testing::Test {
 protected:
  // The TEST_F bodies, subclasses of the fixture, use its members (misc- and cppcoreguidelines- checks)
  // NOLINTBEGIN(*-non-private-member-variables-in-classes)
  BlockingIStream input;                   ///< Simulated stdin
  std::stringstream output;                ///< Captured stdout
  std::unique_ptr<uci::UciEngine> engine;  ///< Engine under test
  std::thread engine_thread;               ///< Engine execution thread
  // NOLINTEND(*-non-private-member-variables-in-classes)

  /**
   * @brief Start engine loop in a separate thread.
   */
  void SetUp() override {
    engine = std::make_unique<uci::UciEngine>(input, output);
    engine_thread = std::thread([this] { engine->loop(); });
  }

  /**
   * @brief Gracefully stop the engine and join thread.
   */
  void TearDown() override {
    if (input) {
      input.write("quit\n");
      input.close();
    }
    if (engine_thread.joinable()) {
      engine_thread.join();
    }
  }
};

TEST_F(UciEngineTest, CommandWithOnlySpacesDoesNothing) {
  input.write("   \n");

  SUCCEED();
}

TEST_F(UciEngineTest, CommandWithExtraWhitespaceWorks) {
  input.write("   uci       \n");

  assert_output_contains(output, "uciok");
}

TEST_F(UciEngineTest, CommandWithTabsAndSpacesWorks) {
  input.write("  \t uci   \t  \n");

  assert_output_contains(output, "uciok");
}

TEST_F(UciEngineTest, CommandWithReturnsAndSpacesWorks) {
  input.write("  \r uci   \r  \n");

  assert_output_contains(output, "uciok");
}

TEST_F(UciEngineTest, UciCommandOutputsIdAndOk) {
  input.write("uci\n");

  assert_output_contains(output, "uciok");
  assert_output_contains(output, "id name BitBishop");
  assert_output_contains(output, "id author Hardcode");
}

TEST_F(UciEngineTest, MultipleUciCommandsDoNotBreakEngine) {
  input.write("uci\nuci\n");

  assert_output_contains(output, "uciok");
}

TEST_F(UciEngineTest, IsReadyCommandOutputsReadyOk) {
  input.write("uci\nisready\n");

  assert_output_contains(output, "readyok");
}

TEST_F(UciEngineTest, IsReadyBeforeUciStillWorks) {
  input.write("isready\n");

  assert_output_contains(output, "readyok");
}

TEST_F(UciEngineTest, PositionCommandWithOneArgDoesNothing) {
  input.write("position\n");

  std::this_thread::sleep_for(NO_EFFECT_WAIT);

  ASSERT_EQ(engine->get_board(), Board::StartingPosition());
}

TEST_F(UciEngineTest, PositionCommandWithMissingFenArgDoesNothing) {
  // Invalid fen: missing color to play (FEN has 5 components instead of 6)
  input.write("position fen rnkqnbbr/pppppppp/8/8/8/8/PPPPPPPP/RNKQNBBR - - 0 1\n");

  std::this_thread::sleep_for(NO_EFFECT_WAIT);

  ASSERT_EQ(engine->get_board(), Board::StartingPosition());
}

TEST_F(UciEngineTest, PositionCommandWithInvalidSecondaryKeyworkDoesNothing) {
  // Invalid command: fren instead of fen
  input.write("position fren ...\n");

  std::this_thread::sleep_for(NO_EFFECT_WAIT);

  ASSERT_EQ(engine->get_board(), Board::StartingPosition());
}

TEST_F(UciEngineTest, PositionStartposMovesAppliesMoves) {
  input.write("position startpos moves e2e4\n");

  ASSERT_TRUE(wait_for([&] {
    const Board& current_board = engine->get_board();
    return current_board.get_piece(E4).is_valid();
  }));

  const Board& board = engine->get_board();
  const auto moved = board.get_piece(E4);
  const auto origin = board.get_piece(E2);

  ASSERT_TRUE(moved.is_valid());
  EXPECT_TRUE(moved.is_white());
  EXPECT_TRUE(moved.is_pawn());
  EXPECT_FALSE(origin.is_valid());
}

TEST_F(UciEngineTest, PositionStartposMovesWithSpacesAppliesMoves) {
  input.write("position    startpos             moves e2e4\n");

  ASSERT_TRUE(wait_for([&] {
    const Board& current_board = engine->get_board();
    return current_board.get_piece(E4).is_valid();
  }));

  const Board& board = engine->get_board();
  const auto moved = board.get_piece(E4);
  const auto origin = board.get_piece(E2);

  ASSERT_TRUE(moved.is_valid());
  EXPECT_TRUE(moved.is_white());
  EXPECT_TRUE(moved.is_pawn());
  EXPECT_FALSE(origin.is_valid());
}

TEST_F(UciEngineTest, PositionStartposWithEmptyMovesDoesNothing) {
  input.write("position startpos moves\n");

  std::this_thread::sleep_for(NO_EFFECT_WAIT);

  ASSERT_EQ(engine->get_board(), Board::StartingPosition());
}

TEST_F(UciEngineTest, PositionWithoutMovesKeywordIgnoresTrailingTokens) {
  input.write(
      "position startpos moves d2d4\n"
      "position startpos e2e4\n"
      "isready\n");

  assert_output_contains(output, "readyok");

  // The board is reset by the second command, which does not play e2e4 without the "moves" keyword
  EXPECT_EQ(engine->get_board(), Board::StartingPosition());
}

TEST_F(UciEngineTest, CommandWithoutNewlineDoesNotApply) {
  input.write("position startpos moves e2e4");  // no '\n'

  std::this_thread::sleep_for(NO_EFFECT_WAIT);

  ASSERT_EQ(engine->get_board(), Board::StartingPosition());
}

TEST_F(UciEngineTest, PositionFenMovesAppliesMoves) {
  input.write("position fen rnqkbbnr/pppppppp/8/8/3P1Q2/8/PPP1PPPP/RN1KBBNR w - - 0 1 moves e1b4\n");

  ASSERT_TRUE(wait_for([&] {
    const Board& current_board = engine->get_board();
    return current_board.get_piece(B4).is_valid();
  }));

  const Board& board = engine->get_board();
  const auto moved = board.get_piece(B4);
  const auto origin = board.get_piece(E1);

  ASSERT_TRUE(moved.is_valid());
  EXPECT_TRUE(moved.is_white());
  EXPECT_TRUE(moved.is_bishop());
  EXPECT_FALSE(origin.is_valid());
}

TEST_F(UciEngineTest, UciNewGameResetsBoard) {
  input.write("position startpos moves e2e4\n");

  ASSERT_TRUE(wait_for([&] {
    const Board& current_board = engine->get_board();
    return current_board.get_piece(E4).is_valid();
  }));

  input.write("ucinewgame\n");

  ASSERT_TRUE(wait_for([&] {
    const Board& current_board = engine->get_board();
    return current_board.get_piece(E2).is_valid();
  }));

  const Board& board = engine->get_board();
  const auto start_pawn = board.get_piece(E2);
  const auto moved = board.get_piece(E4);

  ASSERT_TRUE(start_pawn.is_valid());
  EXPECT_TRUE(start_pawn.is_white());
  EXPECT_TRUE(start_pawn.is_pawn());
  EXPECT_FALSE(moved.is_valid());
}

TEST_F(UciEngineTest, GoWithoutPositionProducesBestMove) {
  input.write("go depth 2\n");

  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, GoReportsTheIterationBeforeTheBestMove) {
  // Black mates in one with Ra1#
  input.write(
      "position fen r6k/4N1pp/8/8/8/8/5PPP/6K1 b - - 0 1\n"
      "go depth 2\n");

  assert_output_contains(output, "bestmove a8a1");
  const std::string text = output.str();
  const auto info = text.find("info depth 2 score mate 1 nodes ");
  ASSERT_NE(info, std::string::npos) << text;
  EXPECT_LT(info, text.find("bestmove ")) << text;
  EXPECT_TRUE(text.contains(" pv a8a1\n")) << text;
}

TEST_F(UciEngineTest, GoWithTimeReportsEveryIteration) {
  input.write(
      "position startpos\n"
      "go movetime 200\n");

  constexpr milliseconds search_end_timeout(1'000);
  assert_output_contains(output, "bestmove ", search_end_timeout);
  const std::string text = output.str();
  EXPECT_TRUE(text.contains("info depth 1 score cp ")) << text;
  EXPECT_TRUE(text.contains("info depth 2 score cp ")) << text;
}

TEST_F(UciEngineTest, UnknownCommandProducesNoOutput) {
  // Clear the output containing the startup message.
  assert_output_contains(output, " by ");
  output.str(std::string());
  output.clear();

  input.write("this_is_not_a_uci_command\n");

  std::this_thread::sleep_for(NO_EFFECT_WAIT);

  EXPECT_TRUE(output.str().empty());
}

TEST_F(UciEngineTest, PositionStartposResetsBoard) {
  input.write("position fen 4k3/8/8/8/8/4P3/8/4K3 w - - 0 1 moves e3e4\n");

  ASSERT_TRUE(wait_for([&] {
    const Board& current_board = engine->get_board();
    return current_board.get_piece(E4).is_valid();
  }));

  input.write("position startpos\n");

  ASSERT_TRUE(wait_for([&] {
    const Board& current_board = engine->get_board();
    return current_board.get_piece(E2).is_valid();
  }));

  ASSERT_EQ(engine->get_board(), Board::StartingPosition());
}

TEST_F(UciEngineTest, InvalidMoveStopsFurtherProcessing) {
  input.write("position startpos moves e2e4 notamove e7e5\n");

  ASSERT_TRUE(wait_for([&] {
    const Board& current_board = engine->get_board();
    return current_board.get_piece(E4).is_valid();
  }));

  const Board& board = engine->get_board();
  const auto piece_on_e4 = board.get_piece(E4);
  const auto piece_on_e2 = board.get_piece(E2);
  const auto piece_on_e5 = board.get_piece(E5);
  const auto piece_on_e7 = board.get_piece(E7);

  ASSERT_TRUE(piece_on_e4.is_valid());
  EXPECT_TRUE(piece_on_e4.is_white());
  EXPECT_TRUE(piece_on_e4.is_pawn());
  EXPECT_FALSE(piece_on_e2.is_valid());
  EXPECT_FALSE(piece_on_e5.is_valid());
  ASSERT_TRUE(piece_on_e7.is_valid());
  EXPECT_TRUE(piece_on_e7.is_black());
  EXPECT_TRUE(piece_on_e7.is_pawn());
}

TEST_F(UciEngineTest, IllegalMoveStopsFurtherProcessing) {
  // The second "e2e4" is well-formed but illegal (it is black's turn and e2 is empty).
  input.write("position startpos moves e2e4 e2e4 e7e5\n");

  const std::string expected_fen = "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1";
  EXPECT_TRUE(wait_for([&] { return engine->get_board().get_fen() == expected_fen; }))
      << "Actual FEN: " << engine->get_board().get_fen();
}

TEST_F(UciEngineTest, MalformedGoCommandKeepsEngineAlive) {
  input.write(
      "go depth not_a_number\n"
      "isready\n");

  assert_output_contains(output, "info string error");
  assert_output_contains(output, "readyok");
}

TEST_F(UciEngineTest, GoWithoutBothKingsAnswersNullMoveAndKeepsEngineAlive) {
  // Searching this position used to throw from the search thread and terminate the engine
  input.write(
      "position fen 4k3/8/8/8/8/8/8/8 w - - 0 1\n"
      "go depth 1\n");
  assert_output_contains(output, "bestmove 0000");

  input.write("isready\n");
  assert_output_contains(output, "readyok");
}

TEST_F(UciEngineTest, InvalidFenKeepsEngineAliveAndBoardUnchanged) {
  // 'X' is not a piece
  input.write(
      "position fen rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNX w KQkq - 0 1\n"
      "isready\n");

  assert_output_contains(output, "info string error");
  assert_output_contains(output, "readyok");
  EXPECT_EQ(engine->get_board(), Board::StartingPosition());
}

TEST_F(UciEngineTest, PositionMovesPlaysEnPassantCaptures) {
  input.write("position startpos moves e2e4 a7a6 e4e5 d7d5 e5d6\n");

  const std::string expected_fen = "rnbqkbnr/1pp1pppp/p2P4/8/8/8/PPPP1PPP/RNBQKBNR b KQkq - 0 3";
  EXPECT_TRUE(wait_for([&] { return engine->get_board().get_fen() == expected_fen; }))
      << "Actual FEN: " << engine->get_board().get_fen();
}

TEST_F(UciEngineTest, GoInfiniteThenStopProducesBestmove) {
  input.write(
      "position startpos\n"
      "go infinite\n"
      "stop\n");

  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, GoWithoutArgsIsInfinite) {
  input.write("go\n");

  std::this_thread::sleep_for(NO_EFFECT_WAIT);

  assert_output_not_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, GoDepthKeepsEngineResponsive) {
  input.write(
      "go depth 8\n"
      "isready\n"
      "stop\n");

  assert_output_contains(output, "readyok");
  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, GoStopGoDoesNotCrash) {
  input.write(
      "go infinite\n"
      "stop\n"
      "go depth 2\n");

  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, StopWithoutGoDoesNothing) {
  // Clear the output containing the startup message.
  assert_output_contains(output, " by ");
  output.str(std::string());
  output.clear();

  input.write("stop\n");

  std::this_thread::sleep_for(NO_EFFECT_WAIT);

  EXPECT_TRUE(output.str().empty());
}

TEST_F(UciEngineTest, DoubleStopDoesNotCrash) {
  input.write(
      "go infinite\n"
      "stop\n"
      "stop\n");

  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, GoWhileAlreadySearchingStopsAndRestarts) {
  input.write(
      "go infinite\n"
      "go depth 2\n");

  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, RapidFireCommandsDoNotBreakEngine) {
  input.write(
      "uci\n"
      "isready\n"
      "position startpos\n"
      "go depth 1\n");

  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, EngineStopsOnInputCloseEOF) {
  input.close();
  engine_thread.join();

  SUCCEED();
}

TEST_F(UciEngineTest, InputCloseDuringSearchStopsItAndProducesBestmove) {
  input.write(
      "go infinite\n"
      "isready\n");
  assert_output_contains(output, "readyok");  // the search is running

  input.close();
  engine_thread.join();

  EXPECT_TRUE(output.str().contains("bestmove "));
}

void assert_display_works(const std::stringstream& output) {
  assert_output_contains(output, "+---+---+---+---+---+---+---+---+");
  assert_output_contains(output, "  a   b   c   d   e   f   g   h  ");
  assert_output_contains(output, "FEN notation");
  assert_output_contains(output, "Zobrist hash");
}

TEST_F(UciEngineTest, DisplayWorksWithStartPos) {
  input.write(
      "position startpos\n"
      "d\n");

  assert_display_works(output);
}

TEST_F(UciEngineTest, DisplayWorksWithRandomPosition) {
  input.write(
      "position fen rk2n1qr/ppppp1pp/1bn2b2/2NQp2P/8/2B4B/PPPPPP1P/RK1N3R b - - 0 1\n"
      "d\n");

  assert_display_works(output);
}

TEST_F(UciEngineTest, DisplayWorksWithEmptyBoard) {
  input.write(
      "position fen 8/8/8/8/8/8/8/8 b - - 0 1\n"
      "d\n");

  assert_display_works(output);
}

TEST_F(UciEngineTest, StartupMsgIsDisplayed) {
  assert_output_contains(output, BITBISHOP_PROJECT_NAME);
  assert_output_contains(output, BITBISHOP_VERSION);
  assert_output_contains(output, " by ");
}

TEST_F(UciEngineTest, HelpMessageIsDisplayed) {
  input.write("help\n");

  assert_output_contains(output, " is a chess engine ");
  assert_output_contains(output, " published under ");
  assert_output_contains(output, "For any further information, ");
}

/**
 * @brief Output stream buffer that, like a pipe, only delivers the text written before the last flush.
 *
 * Through a pipe, the GUI only reads what the engine has flushed (std::flush, std::endl): the rest waits in the
 * buffer of the engine. Here, written text waits in a pending string, and a flush moves it to flushed().
 */
class PipeLikeStreamBuf : public std::streambuf {
 public:
  /** @brief Returns the text written before the last flush: what a GUI would have read. */
  [[nodiscard]] const std::string& flushed() const { return m_flushed; }

 protected:
  int_type overflow(int_type character) override {
    if (!traits_type::eq_int_type(character, traits_type::eof())) {
      m_pending += traits_type::to_char_type(character);
    }
    return traits_type::not_eof(character);
  }

  std::streamsize xsputn(const char_type* text, std::streamsize count) override {
    m_pending.append(text, static_cast<std::size_t>(count));
    return count;
  }

  int sync() override {
    m_flushed += m_pending;
    m_pending.clear();
    return 0;
  }

 private:
  std::string m_pending;
  std::string m_flushed;
};

/**
 * @brief Runs the engine on @p commands until it quits, and returns the text it flushed.
 *
 * The engine runs on the calling thread, and returns when it reads "quit": the output needs no synchronization.
 */
std::string flushed_output_of(const std::string& commands) {
  std::istringstream input(commands);
  PipeLikeStreamBuf buffer;
  std::ostream output(&buffer);

  uci::UciEngine engine(input, output);
  engine.loop();

  return buffer.flushed();
}

TEST(UciEngineFlushTest, StartupMessageIsFlushed) {
  const std::string flushed = flushed_output_of("quit\n");

  EXPECT_TRUE(flushed.contains(BITBISHOP_VERSION)) << "Flushed output:\n" << flushed;
}

TEST(UciEngineFlushTest, HelpMessageIsFlushed) {
  // "quit" writes nothing: a help text not flushed by "help" itself would never be flushed
  const std::string flushed = flushed_output_of("help\nquit\n");

  EXPECT_TRUE(flushed.contains("For any further information, ")) << "Flushed output:\n" << flushed;
}

TEST_F(UciEngineTest, BenchProducesBenchReport) {
  input.write("bench depth 2\n");

  assert_output_contains(output, "bench nodes ");
}

TEST_F(UciEngineTest, BenchCanBeStopped) {
  input.write(
      "bench depth 8\n"
      "stop\n");

  assert_output_contains(output, "bench nodes ");
}

TEST_F(UciEngineTest, ZeroMoveTimeUsesDefaultMinThinkTimeInstead) {
  input.write("go movetime 0\n");

  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, InvalidNegativeMoveTimeUsesDefaultMinThinkTimeInstead) {
  input.write("go movetime -642\n");

  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, GoMoveTimeRespectsLimit) {
  const auto start = steady_clock::now();
  input.write("go movetime 200\n");

  assert_output_contains(output, "bestmove ");
  const auto end = steady_clock::now();

  const auto duration = duration_cast<milliseconds>(end - start);

  EXPECT_GE(duration.count(), 190);
  EXPECT_LE(duration.count(), 600);  // very permissive for slow ci builds and tests
}

TEST_F(UciEngineTest, GoMoveTimeCanBeStoppedWhenTooLong) {
  input.write(
      "go movetime 1000000000\n"
      "stop\n");

  assert_output_contains(output, "bestmove ");
}

TEST_F(UciEngineTest, GoMoveTimeTooLongDoesNotDisplayResults) {
  input.write("go movetime 1000000000\n");

  assert_output_not_contains(output, "bestmove ", NO_EFFECT_WAIT);
}

TEST_F(UciEngineTest, GoMoveTimeTakesPrecedenceOverOtherWhiteTimeControls) {
  input.write(
      "position startpos\n"
      "go movetime 1000000000 wtime 10 winc\n");

  assert_output_not_contains(output, "bestmove ", NO_EFFECT_WAIT);
}

TEST_F(UciEngineTest, GoMoveTimeTakesPrecedenceOverOtherBlackTimeControls) {
  input.write(
      "position startpos moves e2e4\n"
      "go movetime 1000000000 btime 10 binc 1 \n");

  assert_output_not_contains(output, "bestmove ", NO_EFFECT_WAIT);
}

TEST_F(UciEngineTest, GoInfiniteTakesPrecedenceOverMoveTimeControls) {
  input.write("go movetime 10 infinite wtime 10 winc 1 btime 10 binc 1 \n");

  assert_output_not_contains(output, "bestmove ", NO_EFFECT_WAIT);
}

TEST_F(UciEngineTest, GoInfiniteTakesPrecedenceOverDepth) {
  input.write("go depth 1 infinite\n");

  assert_output_not_contains(output, "bestmove ", NO_EFFECT_WAIT);
}

TEST_F(UciEngineTest, GoWtimeWincUsesCorrectBudgetForWhites) {
  uci::SearchLimits limits;
  limits.wtime = CLOCK_TIME_MS;
  limits.winc = CLOCK_INCREMENT_MS;

  auto budget = limits.think_time_ms(Color::WHITE);
  EXPECT_TRUE(budget.has_value());

  const auto start = steady_clock::now();
  input.write(
      std::format("position startpos\n"
                  "go wtime {} winc {}\n",
                  CLOCK_TIME_MS, CLOCK_INCREMENT_MS));

  assert_output_contains(output, "bestmove ", milliseconds(budget.value() * 2));
  const auto end = steady_clock::now();

  const auto duration = duration_cast<milliseconds>(end - start);

  EXPECT_GE(duration.count(), budget.value() * 0.5);
  EXPECT_LE(duration.count(), budget.value() * 1.5);
}

TEST_F(UciEngineTest, GoBtimeBincUsesCorrectBudgetForBlacks) {
  uci::SearchLimits limits;
  limits.btime = CLOCK_TIME_MS;
  limits.binc = CLOCK_INCREMENT_MS;

  auto budget = limits.think_time_ms(Color::BLACK);
  EXPECT_TRUE(budget.has_value());

  const auto start = steady_clock::now();
  input.write(
      std::format("position startpos moves e2e4\n"
                  "go btime {} binc {}\n",
                  CLOCK_TIME_MS, CLOCK_INCREMENT_MS));

  assert_output_contains(output, "bestmove ", milliseconds(budget.value() * 2));
  const auto end = steady_clock::now();

  const auto duration = duration_cast<milliseconds>(end - start);

  EXPECT_GE(duration.count(), budget.value() * 0.5);
  EXPECT_LE(duration.count(), budget.value() * 1.5);
}

TEST_F(UciEngineTest, GoWtimeWincGoesInfiniteWhenItsBlackTurn) {
  uci::SearchLimits limits;
  limits.wtime = CLOCK_TIME_MS;
  limits.winc = CLOCK_INCREMENT_MS;

  auto budget = limits.think_time_ms(Color::WHITE);
  EXPECT_TRUE(budget.has_value());

  input.write(
      std::format("position startpos moves e2e4\n"
                  "go wtime {} winc {}\n",
                  CLOCK_TIME_MS, CLOCK_INCREMENT_MS));

  assert_output_not_contains(output, "bestmove ", milliseconds(budget.value() * 2));
}

TEST_F(UciEngineTest, GoWithTheClockOfTheOtherSideGoesInfinite) {
  input.write(
      "position fen 7k/5KQ1/8/8/8/8/8/8 b - - 0 1\n"  // Black checkmated
      "go wtime 1000\n");
  assert_output_not_contains(output, "bestmove ", NO_EFFECT_WAIT);

  input.write("stop\n");
  assert_output_contains(output, "bestmove 0000");
}

TEST_F(UciEngineTest, GoInfiniteAnswersOnlyAfterStopEvenWhenTheSearchEnds) {
  input.write(
      "position fen 7k/5KQ1/8/8/8/8/8/8 b - - 0 1\n"
      "go infinite\n");
  assert_output_not_contains(output, "bestmove ", NO_EFFECT_WAIT);

  input.write("stop\n");
  assert_output_contains(output, "bestmove 0000");
}

TEST_F(UciEngineTest, GoBtimeBincGoesInfiniteWhenItsWhiteTurn) {
  uci::SearchLimits limits;
  limits.btime = CLOCK_TIME_MS;
  limits.binc = CLOCK_INCREMENT_MS;

  auto budget = limits.think_time_ms(Color::BLACK);
  EXPECT_TRUE(budget.has_value());

  input.write(
      std::format("position startpos\n"
                  "go btime {} binc {}\n",
                  CLOCK_TIME_MS, CLOCK_INCREMENT_MS));

  assert_output_not_contains(output, "bestmove ", milliseconds(budget.value() * 2));
}

}  // namespace
}  // namespace bitbishop::testing