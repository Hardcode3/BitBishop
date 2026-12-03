#include <bitbishop/bitboard.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/square.hpp>
#include <iostream>

namespace bitbishop {

void Bitboard::print() const noexcept {
  // defined in cpp to allow usage inside debugger

  for (int rank = RANK_8_IND; rank >= RANK_1_IND; --rank) {
    for (int file = FILE_A_IND; file <= FILE_H_IND; ++file) {
      const Square square(file, rank);
      std::cout << (test(square) ? "1 " : ". ");
    }
    std::cout << "\n";
  }
}

}  // namespace bitbishop