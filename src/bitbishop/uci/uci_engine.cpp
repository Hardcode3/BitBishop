#include <BitBishop.h>

#include <algorithm>
#include <bitbishop/board.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/uci/search_limits.hpp>
#include <bitbishop/uci/uci_engine.hpp>
#include <cctype>
#include <chrono>
#include <cstddef>
#include <exception>
#include <istream>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

namespace bitbishop::uci {

std::vector<std::string> split(const std::string& str) {
  std::vector<std::string> tokens;
  std::istringstream token_stream{str};
  std::string token;
  while (token_stream >> token) {  // operator>> skips all whitespace
    tokens.push_back(token);
  }
  return tokens;
}

std::optional<Move> find_legal_move(const Board& board, const std::string& uci_move) {
  // Legal move generation is only defined when the side to move has a king.
  if (!board.king_square(board.get_side_to_move())) {
    return std::nullopt;
  }

  std::string normalized = uci_move;
  std::ranges::transform(normalized, normalized.begin(),
                         [](unsigned char character) { return static_cast<char>(std::tolower(character)); });

  MoveList legal_moves;
  movegen::generate_legal_moves(legal_moves, board);

  auto* const match = std::ranges::find_if(legal_moves, [&](const Move& move) { return move.to_uci() == normalized; });
  if (match == legal_moves.end()) {
    return std::nullopt;
  }
  return *match;
}

UciEngine::UciEngine(std::istream& input, std::ostream& output)
    : board(Board::StartingPosition()),
      position(this->board),
      command_channel(input),
      search_session(output),
      command_registry(),
      is_running(true),
      out_stream(output) {
  register_handlers();
}

void UciEngine::loop() {
  constexpr const std::chrono::milliseconds LINE_POLL_INTERVAL_MS(5);

  send_startup_msg();
  command_channel.start();

  while (is_running) {
    search_session.poll();

    std::string raw_line;
    const bool line_was_popped = command_channel.wait_and_pop_line(raw_line, LINE_POLL_INTERVAL_MS);
    if (line_was_popped) {
      const std::vector<std::string> line = split(raw_line);
      dispatch(line);
      continue;
    }

    if (command_channel.eof()) {
      search_session.request_stop();
      search_session.poll();
      if (search_session.is_idle()) {
        is_running = false;
      }
    }
  }

  search_session.stop_and_join();
  command_channel.stop();
}

void UciEngine::dispatch(const std::vector<std::string>& line) {
  // Unknown commands are discarded silently, following the UCI specification.
  // A malformed known command (invalid FEN, non-numeric search limit, ...) must not take the engine down:
  // the error is reported to the GUI as an "info string" and the engine keeps running.
  try {
    std::ignore = command_registry.dispatch(line);
  } catch (const std::exception& error) {
    out_stream << "info string error: " << error.what() << "\n" << std::flush;
  }
}

void UciEngine::register_handlers() {
  command_registry.register_handler("uci", [this](const std::vector<std::string>& line) {
    (void)line;
    handle_uci();
  });
  command_registry.register_handler("isready", [this](const std::vector<std::string>& line) {
    (void)line;
    out_stream << "readyok\n" << std::flush;
  });
  command_registry.register_handler("ucinewgame", [this](const std::vector<std::string>& line) {
    (void)line;
    handle_new_game();
  });
  command_registry.register_handler("position",
                                    [this](const std::vector<std::string>& line) { handle_position(line); });
  command_registry.register_handler("go", [this](const std::vector<std::string>& line) { handle_go(line); });
  command_registry.register_handler("stop", [this](const std::vector<std::string>& line) {
    (void)line;
    handle_stop();
  });
  command_registry.register_handler("quit", [this](const std::vector<std::string>& line) {
    (void)line;
    handle_quit();
  });
  command_registry.register_handler("d", [this](const std::vector<std::string>& line) {
    (void)line;
    handle_display();
  });
  command_registry.register_handler("help", [this](const std::vector<std::string>& line) {
    (void)line;
    handle_help();
  });
  command_registry.register_handler("bench", [this](const std::vector<std::string>& line) { handle_bench(line); });
}

void UciEngine::handle_uci() {
  out_stream << "id name " << BITBISHOP_PROJECT_NAME << "\n"
             << "id author Hardcode (Baptiste Penot)\n"
             << "uciok\n"
             << std::flush;
}

void UciEngine::handle_new_game() {
  board = Board::StartingPosition();
  position.reset();
}

void UciEngine::handle_position(const std::vector<std::string>& line) {
  if (line.size() < 2) {
    return;
  }

  std::size_t offset = 1;            // skip "position"
  if (line[offset] == "startpos") {  // "position startpos ..."
    board = Board::StartingPosition();
    ++offset;
  } else if (line[offset] == "fen") {  // "position fen ..."
    ++offset;
    if (line.size() < offset + FEN_NOTATION_COMPONENT_COUNT) {
      return;
    }
    std::string fen;
    fen.reserve(FEN_NOTATION_MAX_CHAR_COUNT);
    fen += line[offset];
    for (int i = 1; i < FEN_NOTATION_COMPONENT_COUNT; ++i) {
      fen += ' ';
      fen += line[offset + i];
    }
    offset += FEN_NOTATION_COMPONENT_COUNT;
    board = Board(fen);
  } else {
    return;
  }
  position.reset();

  // "position ... moves e2e4 f2f4"
  // Moves are resolved against the legal moves of the current position (see find_legal_move()), so that
  // captures, en passant and castling get their flags. Processing stops at the first illegal move.
  if (offset < line.size() && line[offset] == "moves") {
    for (++offset; offset < line.size(); ++offset) {
      const std::optional<Move> move = find_legal_move(board, line[offset]);
      if (!move.has_value()) {
        break;
      }
      position.apply_move(*move);
    }
  }
}

void UciEngine::handle_go(const std::vector<std::string>& line) {
  const SearchLimits limits = SearchLimits::from_uci_cmd(line);
  search_session.start_go(board, limits);
}

void UciEngine::handle_stop() { search_session.request_stop(); }

void UciEngine::handle_quit() {
  search_session.request_stop();
  is_running = false;
}

void UciEngine::handle_display() {
  out_stream << "\n";
  out_stream << board << "\n";
  out_stream << "FEN notation: " << board.get_fen() << "\n";
  out_stream << "Zobrist hash: " << board.get_zobrist_hash() << "\n";
  out_stream << std::flush;
}

void UciEngine::handle_help() {
  // NOLINTBEGIN(modernize-avoid-c-arrays)
  static constexpr char HELP_MSG[] = BITBISHOP_PROJECT_NAME
      " "
      R"(is a chess engine written in C++23, built as a personal learning project around bitboards, move generation, search, and engine architecture.
Its source code is published under the MIT license (see https://github.com/Hardcode3/BitBishop/blob/main/LICENSE).
This chess engine can be used with a graphical user interface (GUI) and implements the Universal Chess Interface (UCI) protocol to communicate with a GUI or any kind of API.
For any further information, visit its GitHub repository: https://github.com/Hardcode3/BitBishop.
)";
  // NOLINTEND(modernize-avoid-c-arrays)
  out_stream << HELP_MSG;
}

void UciEngine::send_startup_msg() {
  out_stream << BITBISHOP_PROJECT_NAME << " " << BITBISHOP_VERSION << " " << "by Hardcode3 (Baptiste Penot).\n";
}

void UciEngine::handle_bench(const std::vector<std::string>& line) {
  const SearchLimits limits = SearchLimits::from_uci_cmd(line);
  search_session.start_bench(board, limits);
}

}  // namespace bitbishop::uci