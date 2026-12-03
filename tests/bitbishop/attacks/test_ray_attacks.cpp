#include <gtest/gtest.h>

#include <bitbishop/attacks/ray_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/lookups/bishop_rays.hpp>
#include <bitbishop/lookups/rook_rays.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

using namespace attacks;
using namespace squares;

TEST(RayAttacksTest, PositiveRayWithoutBlockerIsTheFullRay) {
  const Bitboard attacks = positive_ray_attacks(D1, Bitboard::Zeros(), lookups::ROOK_NORTH_RAYS);

  EXPECT_EQ(attacks, lookups::ROOK_NORTH_RAYS[D1.value()]);
}

TEST(RayAttacksTest, PositiveRayStopsOnTheClosestBlocker) {
  Bitboard occupied;
  occupied.set(D4);
  occupied.set(D6);

  const Bitboard attacks = positive_ray_attacks(D1, occupied, lookups::ROOK_NORTH_RAYS);

  Bitboard expected;
  expected.set(D2);
  expected.set(D3);
  expected.set(D4);  // the blocker is attacked (possible capture)
  EXPECT_EQ(attacks, expected);
}

TEST(RayAttacksTest, PositiveRayIgnoresPiecesOutsideTheRay) {
  Bitboard occupied;
  occupied.set(E2);
  occupied.set(C3);

  const Bitboard attacks = positive_ray_attacks(D1, occupied, lookups::ROOK_NORTH_RAYS);

  EXPECT_EQ(attacks, lookups::ROOK_NORTH_RAYS[D1.value()]);
}

TEST(RayAttacksTest, NegativeRayWithoutBlockerIsTheFullRay) {
  const Bitboard attacks = negative_ray_attacks(H8, Bitboard::Zeros(), lookups::BISHOP_SOUTHWEST_RAYS);

  EXPECT_EQ(attacks, lookups::BISHOP_SOUTHWEST_RAYS[H8.value()]);
}

TEST(RayAttacksTest, NegativeRayStopsOnTheClosestBlocker) {
  Bitboard occupied;
  occupied.set(B2);
  occupied.set(E5);

  const Bitboard attacks = negative_ray_attacks(H8, occupied, lookups::BISHOP_SOUTHWEST_RAYS);

  Bitboard expected;
  expected.set(G7);
  expected.set(F6);
  expected.set(E5);  // the blocker is attacked (possible capture)
  EXPECT_EQ(attacks, expected);
}

TEST(RayAttacksTest, BlockerNextToTheOriginLimitsTheRayToIt) {
  Bitboard occupied;
  occupied.set(G7);

  const Bitboard attacks = negative_ray_attacks(H8, occupied, lookups::BISHOP_SOUTHWEST_RAYS);

  EXPECT_EQ(attacks, Bitboard(G7));
}

}  // namespace bitbishop::testing
