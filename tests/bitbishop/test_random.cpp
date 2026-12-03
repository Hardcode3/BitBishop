#include <gtest/gtest.h>

#include <array>
#include <bitbishop/random.hpp>
#include <cstdint>
#include <tuple>

namespace bitbishop::testing {

namespace {
constexpr uint64_t INITIAL_SEED = 0xdd40af6e35fd248ULL;

// Known-good values generated from the SplitMix64 reference implementation
constexpr std::array<uint64_t, 4> KNOWN_SEED_SEQUENCE = {
    0xbd9e4ea9d61be97bULL,
    0x17da6008d8998017ULL,
    0x4a5427b076bdfcb1ULL,
    0x5df4deae0f2ad481ULL,
};
}  // namespace

TEST(SplitMix64Test, SameSeedProducesSameFirstValue) {
  uint64_t seed1 = INITIAL_SEED;
  uint64_t seed2 = INITIAL_SEED;

  const auto first_value = splitmix64(seed1);
  const auto second_value = splitmix64(seed2);

  EXPECT_EQ(first_value, second_value);
}

TEST(SplitMix64Test, SeedIsModifiedAfterCall) {
  uint64_t seed = INITIAL_SEED;
  const uint64_t original = seed;

  std::ignore = splitmix64(seed);

  EXPECT_NE(seed, original);
}

TEST(SplitMix64Test, SuccessiveCallsProduceDifferentValues) {
  uint64_t seed = INITIAL_SEED;

  const uint64_t first_value = splitmix64(seed);
  const uint64_t second_value = splitmix64(seed);
  const uint64_t third_value = splitmix64(seed);

  EXPECT_NE(first_value, second_value);
  EXPECT_NE(second_value, third_value);
  EXPECT_NE(first_value, third_value);
}

TEST(SplitMix64Test, SameSeedProducesSameSequence) {
  uint64_t seed1 = INITIAL_SEED;
  uint64_t seed2 = INITIAL_SEED;

  constexpr int compared_values = 10;
  for (int i = 0; i < compared_values; ++i) {
    EXPECT_EQ(splitmix64(seed1), splitmix64(seed2));
  }
}

// Reference sequence verification (strongest regression test)
// Replace expected values with ones generated from the reference implementation
TEST(SplitMix64Test, MatchesReferenceSequence) {
  uint64_t seed = INITIAL_SEED;

  for (const uint64_t expected : KNOWN_SEED_SEQUENCE) {
    EXPECT_EQ(splitmix64(seed), expected);
  }
}

}  // namespace bitbishop::testing