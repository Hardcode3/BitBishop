#include <gtest/gtest.h>

#include <bitbishop/color.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <cstddef>
#include <format>
#include <iterator>
#include <string>

namespace bitbishop::testing {
namespace {

/**
 * @brief Test fixture for Color enum formatting tests.
 */
class ColorFormatterTest : public ::testing::Test {};

/**
 * @brief Tests that Color::BLACK formats to "black".
 */
TEST_F(ColorFormatterTest, FormatBlackColor) {
  Color color = Color::BLACK;
  const std::string msg = std::format("{}", color);
  EXPECT_EQ(msg, "black");
}

/**
 * @brief Tests that Color::WHITE formats to "white".
 */
TEST_F(ColorFormatterTest, FormatWhiteColor) {
  Color color = Color::WHITE;
  const std::string msg = std::format("{}", color);
  EXPECT_EQ(msg, "white");
}

/**
 * @brief Tests Color formatting in a complete sentence.
 */
TEST_F(ColorFormatterTest, FormatInSentence) {
  Color player = Color::WHITE;
  const std::string msg = std::format("Current player: {}", player);
  EXPECT_EQ(msg, "Current player: white");
}

/**
 * @brief Tests Color formatting with multiple placeholders.
 */
TEST_F(ColorFormatterTest, FormatMultipleColors) {
  Color black = Color::BLACK;
  Color white = Color::WHITE;
  const std::string msg = std::format("{} vs {}", black, white);
  EXPECT_EQ(msg, "black vs white");
}

/**
 * @brief Tests Color formatting with std::format_to.
 */
TEST_F(ColorFormatterTest, FormatToOutputIterator) {
  Color color = Color::BLACK;
  std::string result;
  std::format_to(std::back_inserter(result), "Color is: {}", color);
  EXPECT_EQ(result, "Color is: black");
}

/**
 * @brief Tests that Color::NO_COLOR formats to "none".
 */
TEST_F(ColorFormatterTest, FormatNoColor) {
  const std::string msg = std::format("{}", Color::NO_COLOR);
  EXPECT_EQ(msg, "none");
}

/**
 * @brief Tests that a value out of the Color enumerators formats to "unknown".
 */
TEST_F(ColorFormatterTest, FormatUnknownColor) {
  // The out-of-range value is the point of this test
  const auto color = static_cast<Color>(42);  // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
  const std::string msg = std::format("{}", color);
  EXPECT_EQ(msg, "unknown");
}

TEST(ColorHelpersTest, HasCorrectNumberOfColors) {
  const std::size_t nb_colors = COLOR_COUNT;

  EXPECT_EQ(nb_colors, 2);
  EXPECT_EQ(ALL_COLORS.size(), COLOR_COUNT);
}

TEST(ColorHelpersTest, IsValidOnlyForTheTwoPlayers) {
  VALIDATE_CX(is_valid(Color::WHITE));
  VALIDATE_CX(is_valid(Color::BLACK));
  VALIDATE_CX(!is_valid(Color::NO_COLOR));

  for (const Color color : ALL_COLORS) {
    EXPECT_TRUE(is_valid(color));
  }
}

TEST(ColorHelpersTest, OppositeSwapsColors) {
  EXPECT_EQ(opposite(Color::WHITE), Color::BLACK);
  EXPECT_EQ(opposite(Color::BLACK), Color::WHITE);
  VALIDATE_CX(opposite(opposite(Color::WHITE)) == Color::WHITE);
}

TEST(ColorHelpersTest, ToIndexFollowsAllColorsOrder) {
  EXPECT_EQ(to_index(Color::BLACK), 0U);
  EXPECT_EQ(to_index(Color::WHITE), 1U);
  for (std::size_t i = 0; i < ALL_COLORS.size(); ++i) {
    EXPECT_EQ(to_index(ALL_COLORS[i]), i);
  }
}

}  // namespace
}  // namespace bitbishop::testing