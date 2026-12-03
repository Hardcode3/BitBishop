#include <bitbishop/attacks/ray_attacks.hpp>
#include <bitbishop/attacks/rook_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/lookups/rook_rays.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::attacks {

Bitboard rook_north_attacks(Square from, const Bitboard& occupied) {
  return positive_ray_attacks(from, occupied, lookups::ROOK_NORTH_RAYS);
}

Bitboard rook_south_attacks(Square from, const Bitboard& occupied) {
  return negative_ray_attacks(from, occupied, lookups::ROOK_SOUTH_RAYS);
}

Bitboard rook_east_attacks(Square from, const Bitboard& occupied) {
  return positive_ray_attacks(from, occupied, lookups::ROOK_EAST_RAYS);
}

Bitboard rook_west_attacks(Square from, const Bitboard& occupied) {
  return negative_ray_attacks(from, occupied, lookups::ROOK_WEST_RAYS);
}

Bitboard rook_attacks(Square from, const Bitboard& occupied) {
  return rook_north_attacks(from, occupied) | rook_south_attacks(from, occupied) | rook_east_attacks(from, occupied) |
         rook_west_attacks(from, occupied);
}

}  // namespace bitbishop::attacks
