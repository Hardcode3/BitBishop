#include <bitbishop/attacks/ray_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::attacks {

Bitboard positive_ray_attacks(Square from, const Bitboard& occupied, const RayTable& rays) {
  Bitboard ray = rays[from.value()];
  if (const Square blocker = (ray & occupied).lsb()) {
    ray &= ~rays[blocker.value()];
  }
  return ray;
}

Bitboard negative_ray_attacks(Square from, const Bitboard& occupied, const RayTable& rays) {
  Bitboard ray = rays[from.value()];
  if (const Square blocker = (ray & occupied).msb()) {
    ray &= ~rays[blocker.value()];
  }
  return ray;
}

}  // namespace bitbishop::attacks
