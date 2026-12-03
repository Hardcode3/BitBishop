#include <bitbishop/attacks/bishop_attacks.hpp>
#include <bitbishop/attacks/ray_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/lookups/bishop_rays.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::attacks {

Bitboard bishop_north_east_attacks(Square from, const Bitboard& occupied) {
  return positive_ray_attacks(from, occupied, lookups::BISHOP_NORTHEAST_RAYS);
}

Bitboard bishop_north_west_attacks(Square from, const Bitboard& occupied) {
  return positive_ray_attacks(from, occupied, lookups::BISHOP_NORTHWEST_RAYS);
}

Bitboard bishop_south_east_attacks(Square from, const Bitboard& occupied) {
  return negative_ray_attacks(from, occupied, lookups::BISHOP_SOUTHEAST_RAYS);
}

Bitboard bishop_south_west_attacks(Square from, const Bitboard& occupied) {
  return negative_ray_attacks(from, occupied, lookups::BISHOP_SOUTHWEST_RAYS);
}

Bitboard bishop_attacks(Square from, const Bitboard& occupied) {
  return bishop_north_east_attacks(from, occupied) | bishop_north_west_attacks(from, occupied) |
         bishop_south_east_attacks(from, occupied) | bishop_south_west_attacks(from, occupied);
}

}  // namespace bitbishop::attacks
