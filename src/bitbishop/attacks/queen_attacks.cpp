#include <bitbishop/attacks/bishop_attacks.hpp>
#include <bitbishop/attacks/queen_attacks.hpp>
#include <bitbishop/attacks/rook_attacks.hpp>

namespace bitbishop::attacks {

Bitboard queen_attacks(Square from, const Bitboard& occupied) {
  return rook_attacks(from, occupied) | bishop_attacks(from, occupied);
}

}  // namespace bitbishop::attacks
