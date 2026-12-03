#include <gtest/gtest.h>

#include <bitbishop/bitboard.hpp>
#include <bitbishop/bitmasks.hpp>
#include <bitbishop/lookups/queen_rays.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::testing {

TEST(QueenAttacksTest, CornerA1) {
  const Bitboard bb = lookups::QUEEN_RAYS[Square::A1];

  auto expected = Bitboard(bitmasks::FILE_A | bitmasks::RANK_1);
  expected.clear(Square::A1);

  EXPECT_EQ(bb.value() & (bitmasks::FILE_A | bitmasks::RANK_1), expected.value());

  EXPECT_TRUE(bb.test(Square::B2));
  EXPECT_TRUE(bb.test(Square::C3));
  EXPECT_TRUE(bb.test(Square::D4));
  EXPECT_TRUE(bb.test(Square::E5));
  EXPECT_TRUE(bb.test(Square::F6));
  EXPECT_TRUE(bb.test(Square::G7));
  EXPECT_TRUE(bb.test(Square::H8));
}

TEST(QueenAttacksTest, CornerA8) {
  const Bitboard bb = lookups::QUEEN_RAYS[Square::A8];

  auto expected = Bitboard(bitmasks::FILE_A | bitmasks::RANK_8);
  expected.clear(Square::A8);

  EXPECT_EQ(bb.value() & (bitmasks::FILE_A | bitmasks::RANK_8), expected.value());

  EXPECT_TRUE(bb.test(Square::B7));
  EXPECT_TRUE(bb.test(Square::C6));
  EXPECT_TRUE(bb.test(Square::D5));
  EXPECT_TRUE(bb.test(Square::E4));
  EXPECT_TRUE(bb.test(Square::F3));
  EXPECT_TRUE(bb.test(Square::G2));
  EXPECT_TRUE(bb.test(Square::H1));
}

TEST(QueenAttacksTest, CornerH1) {
  const Bitboard bb = lookups::QUEEN_RAYS[Square::H1];

  auto expected = Bitboard(bitmasks::FILE_H | bitmasks::RANK_1);
  expected.clear(Square::H1);

  EXPECT_EQ(bb.value() & (bitmasks::FILE_H | bitmasks::RANK_1), expected.value());

  EXPECT_TRUE(bb.test(Square::A8));
  EXPECT_TRUE(bb.test(Square::B7));
  EXPECT_TRUE(bb.test(Square::C6));
  EXPECT_TRUE(bb.test(Square::D5));
  EXPECT_TRUE(bb.test(Square::E4));
  EXPECT_TRUE(bb.test(Square::F3));
  EXPECT_TRUE(bb.test(Square::G2));
}

TEST(QueenAttacksTest, CornerH8) {
  const Bitboard bb = lookups::QUEEN_RAYS[Square::H8];

  auto expected = Bitboard(bitmasks::FILE_H | bitmasks::RANK_8);
  expected.clear(Square::H8);

  EXPECT_EQ(bb.value() & (bitmasks::FILE_H | bitmasks::RANK_8), expected.value());

  EXPECT_TRUE(bb.test(Square::A1));
  EXPECT_TRUE(bb.test(Square::B2));
  EXPECT_TRUE(bb.test(Square::C3));
  EXPECT_TRUE(bb.test(Square::D4));
  EXPECT_TRUE(bb.test(Square::E5));
  EXPECT_TRUE(bb.test(Square::F6));
  EXPECT_TRUE(bb.test(Square::G7));
}

TEST(QueenAttacksTest, CenterD4) {
  const Bitboard bb = lookups::QUEEN_RAYS[Square::D4];

  auto expected = Bitboard(bitmasks::FILE_D | bitmasks::RANK_4);
  expected.clear(Square::D4);

  EXPECT_EQ(bb.value() & (bitmasks::FILE_D | bitmasks::RANK_4), expected.value());

  // Towards NE
  EXPECT_TRUE(bb.test(Square::E5));
  EXPECT_TRUE(bb.test(Square::F6));
  EXPECT_TRUE(bb.test(Square::G7));
  EXPECT_TRUE(bb.test(Square::H8));

  // Towards NW
  EXPECT_TRUE(bb.test(Square::C5));
  EXPECT_TRUE(bb.test(Square::B6));
  EXPECT_TRUE(bb.test(Square::A7));

  // Towards SE
  EXPECT_TRUE(bb.test(Square::E3));
  EXPECT_TRUE(bb.test(Square::F2));
  EXPECT_TRUE(bb.test(Square::G1));

  // Towards SW
  EXPECT_TRUE(bb.test(Square::C3));
  EXPECT_TRUE(bb.test(Square::B2));
  EXPECT_TRUE(bb.test(Square::A1));
}

}  // namespace bitbishop::testing