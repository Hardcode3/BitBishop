#pragma once

#include <array>
#include <bitbishop/color.hpp>
#include <bitbishop/config.hpp>
#include <cassert>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace bitbishop {

/**
 * @brief Represents a chess piece.
 *
 * This class wraps a lightweight enum and provides utility methods
 * for querying piece color, converting to/from characters, and comparison.
 *
 * By convention:
 * - White pieces are uppercase (P, N, B, R, Q, K)
 * - Black pieces are lowercase (p, n, b, r, q, k)
 *
 * A piece is stored in one byte, `type | color << 3`. Layout, most significant bit on the left:
 * @code
 *   7  6  5 |  4  3  |  2  1  0
 *   unused  | color  |   type
 * @endcode
 * That byte is also the table index of the piece, see to_index(Piece).
 *
 * pieces::NO_PIECE stands for "no piece" (empty square, no promotion, no capture): its type is NO_TYPE and its color
 * Color::NO_COLOR, so every `is_*()` predicate is false for it. It is also what the default constructor builds, and
 * the only piece without a real type or color: the constructor refuses a real type with NO_COLOR, or the reverse.
 * Test a piece before using it as an index (board bitboards, Zobrist tables) or converting it to a character, either
 * in a boolean context (`if (captured_piece)`) or with is_valid() where a bool value is needed. Both mean the same.
 */
class Piece {
 public:
  /** Enum of all supported piece types, plus NO_TYPE, the type of NO_PIECE. */
  enum class Type : std::uint8_t { PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, NO_TYPE };
  using enum Type;  // The types are named Piece::PAWN, Piece::KNIGHT...

  /**
   * @brief Converts a piece type to an index, for arrays of TYPE_COUNT entries.
   *
   * @pre `type` is not NO_TYPE.
   * @param type The piece type to convert
   * @return 0 for PAWN to 5 for KING, in the order of Type
   */
  [[nodiscard]] friend CX_FN std::size_t to_index(Type type) noexcept { return static_cast<std::size_t>(type); }

  /**
   * @brief Number of distinct piece types discarding color.
   *
   * Useful for array sizing and iteration without magic numbers.
   */
  static CX_VALUE std::size_t TYPE_COUNT = 6;

  /**
   * @brief Number of distinct piece types considering color (6 whites, 6 blacks).
   *
   * Useful for array sizing and iteration without magic numbers.
   */
  static CX_VALUE std::size_t DISTINCT_PIECES_COUNT = 12;

  /**
   * @brief Distinct piece types.
   */
  static CX_VALUE std::array<Type, TYPE_COUNT> ALL_TYPES = {PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING};

 private:
  static CX_INLINE unsigned COLOR_SHIFT = 3;   ///< Position of the color
  static CX_INLINE unsigned TYPE_MASK = 0x7U;  ///< Bits of the type

  /// Byte of NO_PIECE
  static CX_INLINE std::uint8_t NO_PIECE_DATA = static_cast<std::uint8_t>(
      static_cast<unsigned>(NO_TYPE) | (static_cast<unsigned>(Color::NO_COLOR) << COLOR_SHIFT));

  /// Packs a type and a color in the byte of a piece
  [[nodiscard]] static CX_FN std::uint8_t pack(Type type, Color color) noexcept {
    return static_cast<std::uint8_t>(static_cast<unsigned>(type) | (static_cast<unsigned>(color) << COLOR_SHIFT));
  }

  std::uint8_t m_data = NO_PIECE_DATA;  ///< type | (color << COLOR_SHIFT)

 public:
  /**
   * @brief Size of a table indexed by to_index(Piece): `WHITE << 3` (8, the first white entry) + TYPE_COUNT (6) = 14.
   */
  static CX_VALUE std::size_t INDEX_COUNT = (static_cast<std::size_t>(Color::WHITE) << COLOR_SHIFT) + TYPE_COUNT;

  /**
   * @brief Converts a piece to an index, for tables of INDEX_COUNT entries.
   *
   * The index is the byte of the piece itself (see Piece): there is nothing to compute. A table laid out as
   * `[color][type]` would need the color (`>> 3`), the type (`& 7`) and `color * 6 + type` on every access; board
   * bitboards and Zobrist keys are looked up on every move.
   *
   * The price is two unused entries. The type has 3 bits, so each color spans 8 entries, of which only 6 are pieces:
   * @code
   *   piece    | color           | type            | byte = index
   *   ---------+-----------------+-----------------+--------------
   *   p        | BLACK    00 = 0 | PAWN    000 = 0 | 00 000 =  0
   *   n        | BLACK    00 = 0 | KNIGHT  001 = 1 | 00 001 =  1
   *   b        | BLACK    00 = 0 | BISHOP  010 = 2 | 00 010 =  2
   *   r        | BLACK    00 = 0 | ROOK    011 = 3 | 00 011 =  3
   *   q        | BLACK    00 = 0 | QUEEN   100 = 4 | 00 100 =  4
   *   k        | BLACK    00 = 0 | KING    101 = 5 | 00 101 =  5
   *   -        | BLACK    00 = 0 | NO_TYPE 110 = 6 | 00 110 =  6  unused
   *   -        | BLACK    00 = 0 | -       111 = 7 | 00 111 =  7  unused
   *   P        | WHITE    01 = 1 | PAWN    000 = 0 | 01 000 =  8
   *   N        | WHITE    01 = 1 | KNIGHT  001 = 1 | 01 001 =  9
   *   B        | WHITE    01 = 1 | BISHOP  010 = 2 | 01 010 = 10
   *   R        | WHITE    01 = 1 | ROOK    011 = 3 | 01 011 = 11
   *   Q        | WHITE    01 = 1 | QUEEN   100 = 4 | 01 100 = 12
   *   K        | WHITE    01 = 1 | KING    101 = 5 | 01 101 = 13
   *   ---------+-----------------+-----------------+--------------
   *   NO_PIECE | NO_COLOR 10 = 2 | NO_TYPE 110 = 6 | 10 110 = 22  out of the table
   *   max      | -        11 = 3 | -       111 = 7 | 11 111 = 31  largest value of the 5 bits
   * @endcode
   * Reading the byte: index = color * 8 + type (`color << 3 | type`), e.g. White queen 1 * 8 + 4 = 12. Bits 5-7
   * are always 0.
   *
   * @pre `piece` is valid (see is_valid()): NO_PIECE is 22, out of the table.
   * @param piece The piece to convert
   * @return The index of the piece, below INDEX_COUNT
   */
  [[nodiscard]] friend CX_FN std::size_t to_index(Piece piece) noexcept {
    assert(piece.is_valid());
    return piece.m_data;
  }

  /**
   * @brief Constructs NO_PIECE, "no piece".
   */
  CX_FN Piece() noexcept = default;

  /**
   * @brief Constructs a piece from a type and color.
   * @pre Both are real, or `type` is NO_TYPE and `color` Color::NO_COLOR (which builds NO_PIECE).
   * @param type Piece type
   * @param color Piece color
   */
  explicit CX_FN Piece(Type type, Color color) noexcept : m_data(pack(type, color)) {
    assert((type == NO_TYPE) == (color == Color::NO_COLOR));
  }

  /**
   * @brief Constructs a piece from a character representation.
   *
   * Uppercase indicates white pieces, lowercase indicates black pieces.
   *
   * @param character Character representing the piece ('P', 'n', etc.)
   * @throw std::invalid_argument If the character does not represent a valid piece
   */
  explicit CX_FN Piece(char character)
      : m_data(pack(Piece::type_from_char(character), Piece::color_from_char(character))) {}

  /**
   * @brief Returns the type associated with a character representation.
   *
   * @param character Piece character ('P', 'b', etc.)
   * @return Corresponding piece type
   * @throw std::invalid_argument If the character is invalid
   */
  [[nodiscard]] static CX_FN Type type_from_char(char character) {
    switch (character) {
      case 'P':
      case 'p':
        return PAWN;
      case 'N':
      case 'n':
        return KNIGHT;
      case 'B':
      case 'b':
        return BISHOP;
      case 'R':
      case 'r':
        return ROOK;
      case 'Q':
      case 'q':
        return QUEEN;
      case 'K':
      case 'k':
        return KING;
      default:
        throw std::invalid_argument("Invalid piece character at compile time");
    }
  }

  /**
   * @brief Extracts piece color from character representation.
   *
   * @param character Piece character ('P' = white, 'p' = black)
   * @return Detected color
   * @throw std::invalid_argument If the character is not alphabetic
   */
  [[nodiscard]] static CX_FN Color color_from_char(char character) {
    if (character >= 'A' && character <= 'Z') {
      return Color::WHITE;
    }
    if (character >= 'a' && character <= 'z') {
      return Color::BLACK;
    }
    throw std::invalid_argument("Invalid character at compile time");
  }

  /**
   * @brief Human-readable name of a piece type.
   *
   * @param type Piece type enum
   * @return C-string name ("pawn", "knight", etc.)
   */
  [[nodiscard]] static CX_FN const char* name(Type type) noexcept {
    switch (type) {
      case PAWN:
        return "pawn";
      case KNIGHT:
        return "knight";
      case BISHOP:
        return "bishop";
      case ROOK:
        return "rook";
      case QUEEN:
        return "queen";
      case KING:
        return "king";
      case NO_TYPE:
        return "none";
    }
    return "unknown";
  }

  /**
   * @brief Converts a type and color to its representative character.
   *
   * @pre `type` is not NO_TYPE.
   * @param type Piece type
   * @param color Piece color
   * @return Uppercase for white, lowercase for black (e.g., 'Q' or 'q')
   */
  [[nodiscard]] static CX_FN char to_char(Type type, Color color) noexcept {
    static CX_CONST std::array<char, TYPE_COUNT> whiteSymbols = {'P', 'N', 'B', 'R', 'Q', 'K'};
    static CX_CONST std::array<char, TYPE_COUNT> blackSymbols = {'p', 'n', 'b', 'r', 'q', 'k'};
    return (color == Color::WHITE) ? whiteSymbols[to_index(type)] : blackSymbols[to_index(type)];
  }

  /**
   * @brief Returns the piece type.
   * @return Type enum
   */
  [[nodiscard]] CX_FN Type type() const noexcept {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange): the bits come from a Type
    return static_cast<Type>(m_data & TYPE_MASK);
  }

  /**
   * @brief Returns the piece color.
   * @return Color enum
   */
  [[nodiscard]] CX_FN Color color() const noexcept {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange): the bits come from a Color
    return static_cast<Color>(static_cast<unsigned>(m_data) >> COLOR_SHIFT);
  }

  /**
   * @brief Checks that the piece is a real piece, i.e. not NO_PIECE.
   *
   * A single comparison: NO_PIECE is the only piece without a real type and color (see the constructor).
   *
   * @return false for NO_PIECE, true for any other piece
   */
  [[nodiscard]] CX_FN bool is_valid() const noexcept { return m_data != NO_PIECE_DATA; }

  /**
   * @brief Same as is_valid(), for boolean contexts: `if (captured_piece)`, `if (const Piece piece =
   * board.get_piece(sq))`.
   */
  [[nodiscard]] CX_FN explicit operator bool() const noexcept { return is_valid(); }

  /**
   * @brief Checks if the piece is white.
   * @return true if white, false otherwise
   */
  [[nodiscard]] CX_FN bool is_white() const noexcept { return color() == Color::WHITE; }

  /**
   * @brief Checks if the piece is black.
   * @return true if black, false otherwise
   */
  [[nodiscard]] CX_FN bool is_black() const noexcept { return color() == Color::BLACK; }

  /** @brief Checks if the piece is a pawn. */
  [[nodiscard]] CX_FN bool is_pawn() const noexcept { return type() == Type::PAWN; }
  /** @brief Checks if the piece is a knight. */
  [[nodiscard]] CX_FN bool is_knight() const noexcept { return type() == Type::KNIGHT; }
  /** @brief Checks if the piece is a bishop. */
  [[nodiscard]] CX_FN bool is_bishop() const noexcept { return type() == Type::BISHOP; }
  /** @brief Checks if the piece is a rook. */
  [[nodiscard]] CX_FN bool is_rook() const noexcept { return type() == Type::ROOK; }
  /** @brief Checks if the piece is a queen. */
  [[nodiscard]] CX_FN bool is_queen() const noexcept { return type() == Type::QUEEN; }
  /** @brief Checks if the piece is a king. */
  [[nodiscard]] CX_FN bool is_king() const noexcept { return type() == Type::KING; }

  /**
   * @brief Checks if the piece is a sliding piece (bishop, rook, queen).
   * @return true if sliding, false otherwise
   */
  [[nodiscard]] CX_FN bool is_slider() const noexcept {
    return type() == Piece::BISHOP || type() == Piece::ROOK || type() == Piece::QUEEN;
  }

  /**
   * @brief Converts the stored piece to its character representation.
   * @pre The piece is valid (see is_valid()).
   * @return Character ('P', 'k', etc.)
   */
  [[nodiscard]] CX_FN char to_char() const noexcept { return Piece::to_char(type(), color()); }

  /**
   * @brief Tells if a piece can result from a promotion.
   * @return True if the piece is a Queen, Rook, Bishop or a Knight.
   */
  [[nodiscard]] CX_FN bool is_promotion() const noexcept {
    return (type() == Piece::Type::QUEEN || type() == Piece::Type::ROOK || type() == Piece::Type::BISHOP ||
            type() == Piece::Type::KNIGHT);
  }

  /**
   * @brief Equality operator.
   * @param other Piece to compare against
   * @return true if both type and color match
   */
  [[nodiscard]] CX_FN bool operator==(const Piece& other) const noexcept = default;
};

static_assert(sizeof(Piece) == 1, "A piece fits in one byte");

namespace pieces {
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): declares a named constant, which a function cannot do
#define DEFINE_PIECE(name, type, color)                    \
  /** @brief Predefined piece constant for convenience. */ \
  CX_INLINE Piece name { Piece::type, Color::color }

// White pieces
DEFINE_PIECE(WHITE_PAWN, PAWN, WHITE);
DEFINE_PIECE(WHITE_KNIGHT, KNIGHT, WHITE);
DEFINE_PIECE(WHITE_BISHOP, BISHOP, WHITE);
DEFINE_PIECE(WHITE_ROOK, ROOK, WHITE);
DEFINE_PIECE(WHITE_QUEEN, QUEEN, WHITE);
DEFINE_PIECE(WHITE_KING, KING, WHITE);

// Black pieces
DEFINE_PIECE(BLACK_PAWN, PAWN, BLACK);
DEFINE_PIECE(BLACK_KNIGHT, KNIGHT, BLACK);
DEFINE_PIECE(BLACK_BISHOP, BISHOP, BLACK);
DEFINE_PIECE(BLACK_ROOK, ROOK, BLACK);
DEFINE_PIECE(BLACK_QUEEN, QUEEN, BLACK);
DEFINE_PIECE(BLACK_KING, KING, BLACK);

#undef DEFINE_PIECE

/// No piece: see Piece.
CX_INLINE Piece NO_PIECE{};
}  // namespace pieces

}  // namespace bitbishop