#include <gtest/gtest.h>

#include <bitbishop/color.hpp>
#include <bitbishop/uci/search_limits.hpp>
#include <optional>
#include <vector>

namespace bitbishop::testing {
namespace {

TEST(SearchLimitsTest, DefaultsAreEmptyAndNotInfinite) {
  const uci::SearchLimits limits;

  EXPECT_FALSE(limits.depth.has_value());
  EXPECT_FALSE(limits.movetime.has_value());
  EXPECT_FALSE(limits.wtime.has_value());
  EXPECT_FALSE(limits.btime.has_value());
  EXPECT_FALSE(limits.winc.has_value());
  EXPECT_FALSE(limits.binc.has_value());
  EXPECT_FALSE(limits.infinite);
}

TEST(SearchLimitsTest, HasTimeLimitDetectsAnyClockField) {
  uci::SearchLimits limits;
  EXPECT_FALSE(limits.has_time_limit());

  constexpr int ten_seconds_ms = 10'000;
  limits.wtime = ten_seconds_ms;
  EXPECT_TRUE(limits.has_time_limit());
}

TEST(SearchLimitsTest, HasTimeLimitDetectsEachClockFieldAlone) {
  EXPECT_TRUE(uci::SearchLimits{.movetime = 1'000}.has_time_limit());
  EXPECT_TRUE(uci::SearchLimits{.wtime = 10'000}.has_time_limit());
  EXPECT_TRUE(uci::SearchLimits{.btime = 10'000}.has_time_limit());
  EXPECT_TRUE(uci::SearchLimits{.winc = 100}.has_time_limit());
  EXPECT_TRUE(uci::SearchLimits{.binc = 100}.has_time_limit());

  // The depth is not a time limit
  EXPECT_FALSE(uci::SearchLimits{.depth = 5}.has_time_limit());
}

TEST(SearchLimitsTest, ThinkTimeUsesMovetimeWhenProvided) {
  const uci::SearchLimits limits{
      .movetime = 750,
      .wtime = 10'000,
      .btime = 8'000,
      .winc = 100,
      .binc = 200,
  };

  EXPECT_EQ(limits.think_time_ms(Color::WHITE), 750);
  EXPECT_EQ(limits.think_time_ms(Color::BLACK), 750);
}

TEST(SearchLimitsTest, ThinkTimeUsesSideSpecificClockAndIncrement) {
  const uci::SearchLimits limits{
      .wtime = 10'000,
      .btime = 8'000,
      .winc = 100,
      .binc = 200,
  };

  EXPECT_EQ(limits.think_time_ms(Color::WHITE), 550);
  EXPECT_EQ(limits.think_time_ms(Color::BLACK), 530);
}

TEST(SearchLimitsTest, ThinkTimeUsesDefaultRemainingTimeIfInvalidLowerEqZero) {
  const uci::SearchLimits limits{
      .wtime = -10'000,
      .btime = 0,
  };

  EXPECT_GT(limits.think_time_ms(Color::WHITE), 0);
  EXPECT_GT(limits.think_time_ms(Color::BLACK), 0);
}

TEST(SearchLimitsTest, IsInfiniteWithoutAnyLimit) {
  EXPECT_TRUE(uci::SearchLimits{}.is_infinite(Color::WHITE));
  EXPECT_TRUE(uci::SearchLimits{}.is_infinite(Color::BLACK));
}

TEST(SearchLimitsTest, IsInfiniteWhenGoInfiniteEvenWithOtherLimits) {
  const uci::SearchLimits limits{.depth = 5, .movetime = 1'000, .infinite = true};

  EXPECT_TRUE(limits.is_infinite(Color::WHITE));
  EXPECT_TRUE(limits.is_infinite(Color::BLACK));
}

TEST(SearchLimitsTest, IsNotInfiniteWithADepthOrAMovetime) {
  EXPECT_FALSE(uci::SearchLimits{.depth = 5}.is_infinite(Color::WHITE));
  EXPECT_FALSE(uci::SearchLimits{.movetime = 1'000}.is_infinite(Color::BLACK));
}

TEST(SearchLimitsTest, IsInfiniteWithTheClockOfTheOtherSideOnly) {
  const uci::SearchLimits white_clock{.wtime = 10'000, .winc = 100};
  EXPECT_FALSE(white_clock.is_infinite(Color::WHITE));
  EXPECT_TRUE(white_clock.is_infinite(Color::BLACK));

  const uci::SearchLimits black_clock{.btime = 10'000, .binc = 100};
  EXPECT_TRUE(black_clock.is_infinite(Color::WHITE));
  EXPECT_FALSE(black_clock.is_infinite(Color::BLACK));
}

TEST(SearchLimitsTest, IsInfiniteWithAnIncrementButNoRemainingTime) {
  // "go winc 100": an increment alone gives no budget
  EXPECT_TRUE(uci::SearchLimits{.winc = 100}.is_infinite(Color::WHITE));
}

TEST(SearchLimitsTest, IsNotInfiniteWithTheClockOfTheOtherSideAndADepth) {
  // The depth limit still ends the search
  EXPECT_FALSE((uci::SearchLimits{.depth = 5, .wtime = 10'000}.is_infinite(Color::BLACK)));
}

struct SearchLimitsFromUciTestCase {
  std::string test_name;
  std::vector<std::string> command_line;
  uci::SearchLimits expected;
};

struct SearchLimitsParamName {
  template <class ParamType>
  std::string operator()(const ::testing::TestParamInfo<ParamType>& info) const {
    return info.param.test_name;
  }
};

class SearchLimitsFromUciTest : public ::testing::TestWithParam<SearchLimitsFromUciTestCase> {};

TEST_P(SearchLimitsFromUciTest, ParsesCorrectly) {
  const auto& param = GetParam();
  const auto result = uci::SearchLimits::from_uci_cmd(param.command_line);

  EXPECT_EQ(result.depth, param.expected.depth);
  EXPECT_EQ(result.movetime, param.expected.movetime);
  EXPECT_EQ(result.wtime, param.expected.wtime);
  EXPECT_EQ(result.btime, param.expected.btime);
  EXPECT_EQ(result.winc, param.expected.winc);
  EXPECT_EQ(result.binc, param.expected.binc);
  EXPECT_EQ(result.infinite, param.expected.infinite);
}

// clang-format off
INSTANTIATE_TEST_SUITE_P(
  SearchLimitsFromUci,
  SearchLimitsFromUciTest,
  ::testing::Values(
    // Empty / malformed input -> implicit infinite
    SearchLimitsFromUciTestCase{
      "EmptyCommand",
      {"go"},
      uci::SearchLimits{
        .depth = std::nullopt,
        .movetime = std::nullopt,
        .wtime = std::nullopt,
        .btime = std::nullopt,
        .winc = std::nullopt,
        .binc = std::nullopt,
        .infinite = true
      }
    },

    // Explicit infinite
    SearchLimitsFromUciTestCase{
      "ExplicitInfinite",
      {"go", "infinite"},
      uci::SearchLimits{
        .depth = std::nullopt,
        .movetime = std::nullopt,
        .wtime = std::nullopt,
        .btime = std::nullopt,
        .winc = std::nullopt,
        .binc = std::nullopt,
        .infinite = true
      }
    },

    // Depth only -> NOT infinite
    SearchLimitsFromUciTestCase{
      "DepthOnly",
      {"go", "depth", "10"},
      uci::SearchLimits{
        .depth = 10,
        .movetime = std::nullopt,
        .wtime = std::nullopt,
        .btime = std::nullopt,
        .winc = std::nullopt,
        .binc = std::nullopt,
        .infinite = false
      }
    },

    // Explicit infinite overrides depth
    SearchLimitsFromUciTestCase{
      "DepthAndInfinite",
      {"go", "depth", "8", "infinite"},
      uci::SearchLimits{
        .depth = 8,
        .movetime = std::nullopt,
        .wtime = std::nullopt,
        .btime = std::nullopt,
        .winc = std::nullopt,
        .binc = std::nullopt,
        .infinite = true
      }
    },

    // Explicit infinite overrides time controls
    SearchLimitsFromUciTestCase{
      "TimeAndInfinite",
      {"go", "wtime", "10000", "btime", "8000", "winc", "100", "binc", "200", "infinite"},
      uci::SearchLimits{
        .depth = std::nullopt,
        .movetime = std::nullopt,
        .wtime = 10'000,
        .btime = 8'000,
        .winc = 100,
        .binc = 200,
        .infinite = true
      }
    },

    // Movetime only -> NOT infinite
    SearchLimitsFromUciTestCase{
      "MovetimeOnly",
      {"go", "movetime", "5000"},
      uci::SearchLimits{
        .depth = std::nullopt,
        .movetime = 5'000,
        .wtime = std::nullopt,
        .btime = std::nullopt,
        .winc = std::nullopt,
        .binc = std::nullopt,
        .infinite = false
      }
    },

    // Full time controls -> NOT infinite
    SearchLimitsFromUciTestCase{
      "TimeControls",
      {"go", "wtime", "10000", "btime", "8000", "winc", "100", "binc", "200"},
      uci::SearchLimits{
        .depth = std::nullopt,
        .movetime = std::nullopt,
        .wtime = 10000,
        .btime = 8000,
        .winc = 100,
        .binc = 200,
        .infinite = false
      }
    },

    // Mixed depth + time → depth wins -> NOT infinite
    SearchLimitsFromUciTestCase{
      "DepthAndTime",
      {"go", "depth", "12", "wtime", "10000"},
      uci::SearchLimits{
        .depth = 12,
        .movetime = std::nullopt,
        .wtime = 10000,
        .btime = std::nullopt,
        .winc = std::nullopt,
        .binc = std::nullopt,
        .infinite = false
      }
    },

    // Unknown tokens ignored
    SearchLimitsFromUciTestCase{
      "UnknownTokensIgnored",
      {"go", "foo", "bar", "depth", "6"},
      uci::SearchLimits{
        .depth = 6,
        .movetime = std::nullopt,
        .wtime = std::nullopt,
        .btime = std::nullopt,
        .winc = std::nullopt,
        .binc = std::nullopt,
        .infinite = false
      }
    }
  ),
  SearchLimitsParamName{}
);
// clang-format on

}  // namespace
}  // namespace bitbishop::testing