#pragma once

#include <bitbishop/color.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <cctype>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <utility>

namespace bitbishop {

/**
 * @brief Represents a square on the chess board.
 *
 * Internally wraps an enum with values 0–63 for squares A1–H8, plus NO_SQUARE (64) for "no square" (no en-passant
 * square, no king, empty bitboard...). Provides convenient constructors, accessors, and comparison operators.
 *
 * NO_SQUARE is not a square of the board: test a square before using it as a square (accessors such as file() or
 * rank(), bitboard operations, table lookups), either in a boolean context (`if (sq)`, `if (!king_sq)`) or with
 * is_valid() where a bool value is needed. Both mean the same: A1, whose index is 0, is a square like any other.
 */
class Square {
 public:
  /**
   * @brief Enum representing squares of a chess board.
   *
   * Mapping is row-major: A1 = 0 and H8 = 63. NO_SQUARE = 64 stands for "no square".
   *
   * @note An unscoped enum is used because:
   * - Square values must be implicitly convertible to int
   * - This allows efficient use in bitboards and shifts
   * - Scoped enums (`enum class`) forbid implicit conversions
   */
  // clang-format off
  // NOLINTNEXTLINE(cppcoreguidelines-use-enum-class): converts to int on purpose, see the note above
  enum Value : std::uint8_t {
      A1, B1, C1, D1, E1, F1, G1, H1,
      A2, B2, C2, D2, E2, F2, G2, H2,
      A3, B3, C3, D3, E3, F3, G3, H3,
      A4, B4, C4, D4, E4, F4, G4, H4,
      A5, B5, C5, D5, E5, F5, G5, H5,
      A6, B6, C6, D6, E6, F6, G6, H6,
      A7, B7, C7, D7, E7, F7, G7, H7,
      A8, B8, C8, D8, E8, F8, G8, H8,
      NO_SQUARE,
    };
  // clang-format on

 private:
  Value m_value;  ///< @brief The internal linearized square value (0–63).

 public:
  /**
   * @brief Construct a Square from a raw integer value (flattened index) with runtime validation.
   * @param square_index Integer in range [0, 63].
   * @throw std::invalid_argument if square_index is out of range.
   */
  explicit Square(int square_index) : m_value(validated_value(square_index)) {}

 private:
  /**
   * @brief Checks a flattened square index before converting it to a Value.
   * @throw std::invalid_argument if square_index is out of range.
   */
  static Value validated_value(int square_index) {
    if (square_index < 0 || square_index >= BOARD_SIZE) {
      const std::string msg = std::format("Invalid flattened square index {}, must stay in range [0,63]", square_index);
      throw std::invalid_argument(msg);
    }
    return static_cast<Value>(square_index);
  }

 public:
  /**
   * @brief Construct a Square from a raw integer value (flattened index).
   * @param square_index Integer in range [0, 63].
   * @param std::in_place_t
   *
   * The std::in_place_t parameter serves as a compile-time tag to disambiguate this constructor
   * from other constructors. It doesn't carry any data—it's an empty struct whose sole purpose is
   * to enable overload resolution:
   *
   * ```c++
   * // You'd call it like this:
   * Square sq(42, std::in_place);  // std::in_place is a constexpr instance of std::in_place_t
   *
   * // Versus a regular constructor:
   * Square sq(42);  // Calls a different constructor
   * ```
   */
  // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange): unchecked on purpose, the caller gives [0, 64]
  CX_FN explicit Square(int square_index, std::in_place_t tag) noexcept : m_value(static_cast<Value>(square_index)) {
    std::ignore = tag;
  }

  /**
   * @brief Construct a Square directly from an enum value.
   * @param square_value A valid Value from the Square::Value enum.
   */
  CX_FN explicit Square(Value square_value) noexcept : m_value(square_value) {}

  /**
   * @brief Construct a Square from file and rank coordinates.
   * @param file File index (0 = 'a', …, 7 = 'h').
   * @param rank Rank index (0 = '1', …, 7 = '8').
   * @throw std::invalid_argument if file or rank are out of range.
   */
  explicit Square(int file, int rank) {
    // Rank refers to the eight horizontal rows on the board, labelled 1 to 8.
    // File refers to the eight vertical columns on the board, labelled a to h.
    if (file < FILE_A_IND || file > FILE_H_IND || rank < RANK_1_IND || rank > RANK_8_IND) {
      const std::string msg = std::format("Invalid file ({}) or rank({}), must stay within range [0,7].", file, rank);
      throw std::invalid_argument(msg);
    }
    m_value = static_cast<Value>((rank * BOARD_WIDTH) + file);
  }

  /**
   * @brief Construct a Square from algebraic notation.
   * @param str String like "e4" (case-insensitive).
   * @throw std::invalid_argument if the string is malformed or out of range.
   */
  explicit Square(const std::string& str) {
    if (str.size() != 2) {
      const std::string msg = std::format("Invalid Square string '{}', must be built out of two characters", str);
      throw std::invalid_argument(msg);
    }

    // std::tolower() expects a value representable as unsigned char (negative chars are undefined behaviour)
    const char file = static_cast<char>(std::tolower(static_cast<unsigned char>(str.at(0))));
    const char rank = str.at(1);
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') {
      const std::string msg = std::format(
          "Invalid Square string '{}', must be built out of two characters, "
          "the first being the file (between a and h, got {}) and the second the rank (between 1 and 8, got {})",
          str, file, rank);
      throw std::invalid_argument(msg);
    }
    const int ifile = file - 'a';
    const int irank = rank - '1';
    m_value = static_cast<Value>((irank * BOARD_WIDTH) + ifile);
  }

  /**
   * @brief Checks that the square is one of the 64 squares of the board.
   * @return false for NO_SQUARE, true otherwise.
   */
  [[nodiscard]] CX_FN bool is_valid() const noexcept { return m_value != NO_SQUARE; }

  /**
   * @brief Same as is_valid(), for boolean contexts: `if (const Square sq = bb.lsb())`, `if (!king_sq)`.
   *
   * Tests whether this is a square of the board, not whether its index is 0: A1 is true.
   */
  [[nodiscard]] CX_FN explicit operator bool() const noexcept { return is_valid(); }

  /**
   * @brief Get the underlying enum value.
   * @return Square::Value corresponding to this square.
   */
  [[nodiscard]] CX_FN Value value() const noexcept { return m_value; }

  /**
   * @brief Get the underlying flattened square index.
   * @return std::uint8_t Flattened index corresponding to this square.
   */
  [[nodiscard]] CX_FN std::uint8_t flat_index() const noexcept { return static_cast<std::uint8_t>(m_value); }

  /**
   * @brief Get the file index (column).
   * @return Integer 0–7, where 0 = 'a' and 7 = 'h'.
   */
  [[nodiscard]] CX_FN int file() const noexcept { return static_cast<int>(m_value) % BOARD_WIDTH; }

  /**
   * @brief Get the rank index (row).
   * @return Integer 0–7, where 0 = '1' and 7 = '8'.
   */
  [[nodiscard]] CX_FN int rank() const noexcept { return static_cast<int>(m_value) / BOARD_WIDTH; }

  /**
   * @brief Tells if two squares lays on the same file.
   * @return True if two squares lays on the same file, false otherwise.
   */
  [[nodiscard]] CX_FN bool same_file(const Square& other) const noexcept { return this->file() == other.file(); }

  /**
   * @brief Tells if two squares lays on the same rank.
   * @return True if two squares lays on the same rank, false otherwise.
   */
  [[nodiscard]] CX_FN bool same_rank(const Square& other) const noexcept { return this->rank() == other.rank(); }

  /**
   * @brief Checks whether this square lies on the same NE–SW diagonal as another square.
   *
   * Two squares are aligned on a NE–SW diagonal if the difference between their
   * file and rank coordinates is identical. Along such a diagonal, (file − rank)
   * remains constant.
   *
   * This diagonal orientation corresponds to bishop movement in the NE–SW direction
   * and is commonly used when computing diagonal attacks, pins, and interposition
   * rays.
   *
   * @param other The square to compare against.
   * @return true if both squares share the same NE–SW diagonal, false otherwise.
   */
  [[nodiscard]] CX_FN bool same_ne_sw_diag(const Square& other) const noexcept {
    return (this->file() - this->rank()) == (other.file() - other.rank());
  }

  /**
   * @brief Checks whether this square lies on the same NW–SE diagonal as another square.
   *
   * Two squares are aligned on a NW–SE diagonal if the sum of their file and rank
   * coordinates is identical. Along such a diagonal, (file + rank) remains constant.
   *
   * This diagonal orientation corresponds to bishop movement in the NW–SE direction
   * and is commonly used when computing diagonal attacks, pins, and interposition
   * rays.
   *
   * @param other The square to compare against.
   * @return true if both squares share the same NW–SE diagonal, false otherwise.
   */
  [[nodiscard]] CX_FN bool same_nw_se_diag(const Square& other) const noexcept {
    return (this->file() + this->rank()) == (other.file() + other.rank());
  }

  /**
   * @brief Checks whether this square lies on the same diagonal as another square.
   *
   * Two squares are on the same diagonal if they share either:
   * - the same NE–SW diagonal, or
   * - the same NW–SE diagonal.
   *
   * This geometric property is used to determine bishop and queen alignment,
   * detect pins, compute interposition rays, and build diagonal attack lookups.
   *
   * @param other The square to compare against.
   * @return true if both squares are aligned on a common diagonal, false otherwise.
   */
  [[nodiscard]] CX_FN bool same_diag(const Square& other) const noexcept {
    return same_ne_sw_diag(other) || same_nw_se_diag(other);
  }

  /**
   * @brief Convert the square to algebraic notation.
   * @return Lowercase string like "a1", "e4", "h8".
   */
  [[nodiscard]] CX_FN std::string to_string() const noexcept {
    return {static_cast<char>('a' + file()), static_cast<char>('1' + rank())};
  }

  /**
   * @brief Returns the color of this square.
   *
   * A square is white if (file + rank) is even, black otherwise.
   * Example: A1 (0+0=0) → White, B1 (1+0=1) → Black.
   *
   * @return Color::White or Color::Black.
   */
  [[nodiscard]] CX_FN Color color() const noexcept {
    return ((file() + rank()) % 2 == 0) ? Color::WHITE : Color::BLACK;
  }

  /**
   * @brief Checks whether this square is the same color as another.
   * @param other Another Square.
   * @return true if both squares share the same color.
   */
  [[nodiscard]] CX_FN bool same_color(const Square& other) const noexcept { return color() == other.color(); }

  /**
   * @brief Equality operator.
   * @param other Another Square.
   * @return true if both refer to the same square.
   */
  [[nodiscard]] CX_FN bool operator==(const Square& other) const noexcept = default;
};

// NO_SQUARE is the index of the bit after H8: std::countr_zero(0) returns it, so Bitboard::lsb() of an empty bitboard
// is NO_SQUARE without any branch.
static_assert(Square::NO_SQUARE == BOARD_SIZE);

namespace squares {
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): declares a named constant, which a function cannot do
#define DEFINE_SQUARE(name) CX_INLINE Square name(Square::name)

// clang-format off
// Rank 1
DEFINE_SQUARE(A1); DEFINE_SQUARE(B1); DEFINE_SQUARE(C1); DEFINE_SQUARE(D1);
DEFINE_SQUARE(E1); DEFINE_SQUARE(F1); DEFINE_SQUARE(G1); DEFINE_SQUARE(H1);

// Rank 2
DEFINE_SQUARE(A2); DEFINE_SQUARE(B2); DEFINE_SQUARE(C2); DEFINE_SQUARE(D2);
DEFINE_SQUARE(E2); DEFINE_SQUARE(F2); DEFINE_SQUARE(G2); DEFINE_SQUARE(H2);

// Rank 3
DEFINE_SQUARE(A3); DEFINE_SQUARE(B3); DEFINE_SQUARE(C3); DEFINE_SQUARE(D3);
DEFINE_SQUARE(E3); DEFINE_SQUARE(F3); DEFINE_SQUARE(G3); DEFINE_SQUARE(H3);

// Rank 4
DEFINE_SQUARE(A4); DEFINE_SQUARE(B4); DEFINE_SQUARE(C4); DEFINE_SQUARE(D4);
DEFINE_SQUARE(E4); DEFINE_SQUARE(F4); DEFINE_SQUARE(G4); DEFINE_SQUARE(H4);

// Rank 5
DEFINE_SQUARE(A5); DEFINE_SQUARE(B5); DEFINE_SQUARE(C5); DEFINE_SQUARE(D5);
DEFINE_SQUARE(E5); DEFINE_SQUARE(F5); DEFINE_SQUARE(G5); DEFINE_SQUARE(H5);

// Rank 6
DEFINE_SQUARE(A6); DEFINE_SQUARE(B6); DEFINE_SQUARE(C6); DEFINE_SQUARE(D6);
DEFINE_SQUARE(E6); DEFINE_SQUARE(F6); DEFINE_SQUARE(G6); DEFINE_SQUARE(H6);

// Rank 7
DEFINE_SQUARE(A7); DEFINE_SQUARE(B7); DEFINE_SQUARE(C7); DEFINE_SQUARE(D7);
DEFINE_SQUARE(E7); DEFINE_SQUARE(F7); DEFINE_SQUARE(G7); DEFINE_SQUARE(H7);

// Rank 8
DEFINE_SQUARE(A8); DEFINE_SQUARE(B8); DEFINE_SQUARE(C8); DEFINE_SQUARE(D8);
DEFINE_SQUARE(E8); DEFINE_SQUARE(F8); DEFINE_SQUARE(G8); DEFINE_SQUARE(H8);
// clang-format on

/// No square: see Square.
DEFINE_SQUARE(NO_SQUARE);

#undef DEFINE_SQUARE
}  // namespace squares

}  // namespace bitbishop