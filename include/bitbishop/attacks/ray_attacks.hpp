#pragma once

#include <array>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::attacks {

/**
 * @brief Table of unblocked rays in one direction, indexed by origin square (see lookups/).
 */
using RayTable = std::array<Bitboard, BOARD_SIZE>;

/**
 * @brief Computes sliding attacks along a ray that moves towards higher square indices (N, E, NE, NW).
 *
 * The closest blocker of such a ray is its least significant occupied bit. Everything beyond the blocker is
 * removed by subtracting the blocker's own ray, from the same table. The blocker square itself stays
 * attacked (it may be a capture).
 *
 * @param from     Origin square of the slider
 * @param occupied Bitboard of all occupied squares
 * @param rays     Unblocked rays of the direction, e.g. lookups::ROOK_NORTH_RAYS
 * @return Squares attacked along the ray
 */
[[nodiscard]] Bitboard positive_ray_attacks(Square from, const Bitboard& occupied, const RayTable& rays);

/**
 * @brief Computes sliding attacks along a ray that moves towards lower square indices (S, W, SE, SW).
 *
 * Same as positive_ray_attacks(), except that the closest blocker is the most significant occupied bit.
 *
 * @param from     Origin square of the slider
 * @param occupied Bitboard of all occupied squares
 * @param rays     Unblocked rays of the direction, e.g. lookups::ROOK_SOUTH_RAYS
 * @return Squares attacked along the ray
 */
[[nodiscard]] Bitboard negative_ray_attacks(Square from, const Bitboard& occupied, const RayTable& rays);

}  // namespace bitbishop::attacks
