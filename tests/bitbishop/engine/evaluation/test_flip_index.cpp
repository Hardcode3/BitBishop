#include <gtest/gtest.h>

#include <bitbishop/constants.hpp>
#include <bitbishop/engine/evaluation.hpp>
#include <cstddef>

namespace bitbishop::testing {

using namespace engine;

TEST(FlipIndex, IsInvolution) {
  for (std::size_t index = 0; index < BOARD_SIZE; ++index) {
    const std::size_t flipped_index = flip_index_vertically(index);
    EXPECT_EQ(index, flip_index_vertically(flipped_index)) << "at index " << index;
  }
}

TEST(FlipIndex, PreservesFileAndFlipsRank) {
  for (std::size_t rank = 0; rank < BOARD_WIDTH; ++rank) {
    for (std::size_t file = 0; file < BOARD_WIDTH; ++file) {
      const std::size_t index = (rank * BOARD_WIDTH) + file;
      const std::size_t flipped = flip_index_vertically(index);

      EXPECT_EQ(flipped % BOARD_WIDTH, file);                    // same file
      EXPECT_EQ(flipped / BOARD_WIDTH, BOARD_WIDTH - 1 - rank);  // flipped rank
    }
  }
}

TEST(FlipIndex, FlipsCornersCorrectly) {
  EXPECT_EQ(flip_index_vertically(0), 56);  // A8 -> A1
  EXPECT_EQ(flip_index_vertically(7), 63);  // H8 -> H1
  EXPECT_EQ(flip_index_vertically(56), 0);  // A1 -> A8
  EXPECT_EQ(flip_index_vertically(63), 7);  // H1 -> H8
}

}  // namespace bitbishop::testing