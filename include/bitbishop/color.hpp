#pragma once

#include <array>
#include <bitbishop/config.hpp>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string_view>

namespace bitbishop {

/**
 * @brief Depicts possible piece colors in the chess game.
 *
 * This enumeration represents the two player colors in chess.
 * It is intentionally compact and suitable for use as an array index (see to_index()).
 *
 * Operations on colors are free functions declared right next to the enum (is_valid(), opposite(), to_index()).
 * Because they live in the same namespace as Color, argument-dependent lookup finds them from any
 * namespace: `opposite(us)` works without qualification.
 *
 * NO_COLOR is the color of pieces::NO_PIECE, "no piece". It is not a player: it is not in ALL_COLORS nor counted
 * in COLOR_COUNT, and opposite() and to_index() must not be given it. Test it with is_valid().
 *
 * @see std::formatter<Color> for formatting support with std::format
 */
enum class Color : std::uint8_t {
  BLACK,     ///< Black pieces / player
  WHITE,     ///< White pieces / player
  NO_COLOR,  ///< No color: the color of pieces::NO_PIECE
};

/**
 * @brief Number of colors.
 */
inline CX_VALUE std::size_t COLOR_COUNT = 2;

/**
 * @brief Valid Color values, ordered by index (see to_index()).
 */
inline CX_VALUE std::array<Color, COLOR_COUNT> ALL_COLORS = {Color::BLACK, Color::WHITE};

/**
 * @brief Checks that a color is one of the two players, Color::BLACK or Color::WHITE.
 *
 * @param color The color to check
 * @return false for Color::NO_COLOR, true otherwise
 */
[[nodiscard]] CX_FN bool is_valid(Color color) noexcept { return color != Color::NO_COLOR; }

/**
 * @brief Converts a Color value to a zero-based array index.
 *
 * This is primarily intended for indexing color-dependent lookup tables
 * and arrays.
 *
 * @pre `color` is valid (see is_valid()).
 * @param color The color to convert
 * @return 0 for Color::BLACK, 1 for Color::WHITE
 */
[[nodiscard]] CX_FN std::size_t to_index(Color color) noexcept { return static_cast<std::size_t>(color); }

/**
 * @brief Returns the opposite color.
 *
 * @pre `color` is valid (see is_valid()).
 * @param color The input color
 * @return Color::WHITE if color is Color::BLACK, otherwise Color::BLACK
 */
[[nodiscard]] CX_FN Color opposite(Color color) noexcept { return color == Color::WHITE ? Color::BLACK : Color::WHITE; }

}  // namespace bitbishop

/**
 * @brief Custom formatter for Color enum to enable std::format support.
 *
 * This specialization allows Color values to be directly used in std::format
 * and std::format_to calls, automatically converting them to their string
 * representations ("black" or "white").
 *
 * @example
 * @code
 * Color player = Color::WHITE;
 * std::string msg = std::format("Current player: {}", player);
 * // Output: "Current player: white"
 * @endcode
 */
template <>
struct std::formatter<bitbishop::Color> {
  /**
   * @brief Parses the format specification (currently no custom format options).
   *
   * @param ctx The format parse context
   * @return Iterator to the end of the parsed format specification
   */
  // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
  CX_VALUE auto parse(format_parse_context& ctx) { return ctx.begin(); }

  /**
   * @brief Formats a Color value as a string.
   *
   * Converts Color::BLACK to "black", Color::WHITE to "white" and Color::NO_COLOR to "none".
   * Unknown values are formatted as "unknown".
   *
   * @param color The Color value to format
   * @param ctx The format context
   * @return Iterator to the end of the formatted output
   */
  static auto format(bitbishop::Color color, format_context& ctx) {
    std::string_view name = "unknown";
    switch (color) {
        // clang-format off
    case bitbishop::Color::BLACK: name = "black"; break;
    case bitbishop::Color::WHITE: name = "white"; break;
    case bitbishop::Color::NO_COLOR: name = "none"; break;
        // clang-format on
    }
    return std::format_to(ctx.out(), "{}", name);
  }
};
