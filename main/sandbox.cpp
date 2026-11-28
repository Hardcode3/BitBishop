#include <bitbishop/board.hpp>
#include <iostream>

/**
 * @brief Developer playground linked against the BitBishop library.
 *
 * Replace the body of main() with whatever needs to be tried out quickly.
 */
int main() {
  const bitbishop::Board board = bitbishop::Board::StartingPosition();
  std::cout << board << "FEN: " << board.get_fen() << "\n";
  return 0;
}
