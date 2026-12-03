#include <bitbishop/move.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/moves/position.hpp>
#include <bitbishop/tools/perft.hpp>
#include <cstddef>
#include <cstdint>
#include <iostream>

namespace bitbishop::tools {

// NOLINTNEXTLINE(misc-no-recursion): one call per ply, down to the given depth
uint64_t perft(moves::Position& position, std::size_t depth) {
  uint64_t nodes = 0;

  if (depth == 0) {
    return 1;
  }

  MoveList legal_moves;
  movegen::generate_legal_moves(legal_moves, position.get_board());

  for (const Move& move : legal_moves) {
    position.apply_move(move);
    nodes += perft(position, depth - 1);
    position.revert_move();
  }
  return nodes;
}

void perft_divide(moves::Position& position, std::size_t depth) {
  uint64_t total_nodes = 0;

  MoveList legal_moves;
  movegen::generate_legal_moves(legal_moves, position.get_board());

  for (const Move& move : legal_moves) {
    position.apply_move(move);
    const uint64_t nodes = (depth == 1) ? 1 : perft(position, depth - 1);
    position.revert_move();

    std::cout << move.to_uci() << ": " << nodes << "\n";
    total_nodes += nodes;
  }

  std::cout << "\nNodes searched: " << total_nodes << "\n";
}

}  // namespace bitbishop::tools
