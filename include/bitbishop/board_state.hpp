#pragma once

#include <bitbishop/color.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/square.hpp>
#include <cassert>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace bitbishop {

/**
 * @brief One castling right, valued as its bit in the mask of BoardState::castling_rights().
 *
 * Bits follow the FEN order KQkq from the lowest one, so the mask (0 to 15) directly indexes the castling keys of
 * zobrist::Tables.
 */
enum class CastlingRight : std::uint8_t {
  WHITE_KINGSIDE = 1U << 0U,   ///< FEN `K`
  WHITE_QUEENSIDE = 1U << 1U,  ///< FEN `Q`
  BLACK_KINGSIDE = 1U << 2U,   ///< FEN `k`
  BLACK_QUEENSIDE = 1U << 3U,  ///< FEN `q`
};

/**
 * @brief Returns the bit of a castling right, to combine rights into a mask with `|`.
 *
 * @param right The castling right to convert
 * @return 1 (`K`), 2 (`Q`), 4 (`k`) or 8 (`q`)
 */
[[nodiscard]] CX_FN unsigned to_mask(CastlingRight right) noexcept { return static_cast<unsigned>(right); }

/**
 * @class BoardState
 * @brief Everything a FEN holds besides piece placement (fields 2 to 6), packed in 32 bits.
 *
 * Layout, most significant bit on the left:
 * @code
 *   31 ... 20 | 19 ... 12 | 11 ... 5 |   4   |  3  2  1  0
 *   fullmove  | halfmove  | en pass. | white |  q  k  Q  K
 * @endcode
 * - castling rights (4 bits): one bit per CastlingRight;
 * - white (1 bit): set when White is to move;
 * - en passant (7 bits): flat index of the target square, 64 (NO_SQUARE) when there is none;
 * - halfmove clock (8 bits): up to MAX_HALFMOVE_CLOCK, enough since the 75-move rule ends a game at 150;
 * - fullmove number (12 bits): up to MAX_FULLMOVE_NUMBER.
 *
 * A default-built state is complete (White to move, no castling right, no en passant square, halfmove clock 0,
 * fullmove number 1), so a partial FEN that omits the counters still yields a fully initialized state.
 */
class BoardState {
 public:
  static CX_INLINE int MAX_HALFMOVE_CLOCK = 0xFF;    ///< Largest storable halfmove clock (8 bits)
  static CX_INLINE int MAX_FULLMOVE_NUMBER = 0xFFF;  ///< Largest storable fullmove number (12 bits)

 private:
  // Width of each field, as a right-aligned mask
  static CX_INLINE unsigned CASTLING_MASK = 0xFU;
  static CX_INLINE unsigned WHITE_TO_MOVE_MASK = 0x1U;
  static CX_INLINE unsigned EN_PASSANT_MASK = 0x7FU;
  static CX_INLINE unsigned HALFMOVE_MASK = 0xFFU;
  static CX_INLINE unsigned FULLMOVE_MASK = 0xFFFU;

  // Position of the lowest bit of each field
  static CX_INLINE unsigned CASTLING_SHIFT = 0U;
  static CX_INLINE unsigned WHITE_TO_MOVE_SHIFT = 4U;
  static CX_INLINE unsigned EN_PASSANT_SHIFT = 5U;
  static CX_INLINE unsigned HALFMOVE_SHIFT = 12U;
  static CX_INLINE unsigned FULLMOVE_SHIFT = 20U;

  /// Fields that identify a position (castling, side to move, en passant), i.e. all but the two counters
  static CX_INLINE std::uint32_t POSITION_BITS = (1U << HALFMOVE_SHIFT) - 1U;

  /// Default state: White to move, no castling right, no en passant square, halfmove clock 0, fullmove number 1
  static CX_INLINE std::uint32_t DEFAULT_DATA = (1U << WHITE_TO_MOVE_SHIFT) |
                                                (static_cast<unsigned>(Square::NO_SQUARE) << EN_PASSANT_SHIFT) |
                                                (1U << FULLMOVE_SHIFT);

  std::uint32_t m_data = DEFAULT_DATA;

  /// Reads the field of width @p mask starting at bit @p shift
  [[nodiscard]] CX_FN unsigned get_field(unsigned shift, unsigned mask) const noexcept {
    return (m_data >> shift) & mask;
  }

  /// Overwrites the field of width @p mask starting at bit @p shift with @p value; other fields are untouched
  CX_FN void set_field(unsigned shift, unsigned mask, unsigned value) noexcept {
    assert((value & ~mask) == 0U);
    m_data = (m_data & ~(mask << shift)) | ((value & mask) << shift);
  }

  /// Bit of @p right within m_data
  [[nodiscard]] static CX_FN std::uint32_t bit_of(CastlingRight right) noexcept {
    return std::uint32_t{to_mask(right)} << CASTLING_SHIFT;
  }

 public:
  /** @brief Builds the default state (see BoardState). */
  CX_FN BoardState() noexcept = default;

  /** @brief Returns the side to move. */
  [[nodiscard]] CX_FN Color get_side_to_move() const noexcept {
    return is_white_to_move() ? Color::WHITE : Color::BLACK;
  }

  /** @brief Returns true when White is to move. */
  [[nodiscard]] CX_FN bool is_white_to_move() const noexcept {
    return get_field(WHITE_TO_MOVE_SHIFT, WHITE_TO_MOVE_MASK) != 0U;
  }

  /**
   * @brief Sets the side to move.
   * @pre @p side is Color::WHITE or Color::BLACK.
   */
  CX_FN void set_side_to_move(Color side) noexcept {
    assert(is_valid(side));
    set_field(WHITE_TO_MOVE_SHIFT, WHITE_TO_MOVE_MASK, side == Color::WHITE ? 1U : 0U);
  }

  /** @brief Passes the move to the other side. */
  CX_FN void toggle_side_to_move() noexcept { m_data ^= WHITE_TO_MOVE_MASK << WHITE_TO_MOVE_SHIFT; }

  /** @brief Returns the castling rights held, as a mask of CastlingRight bits (0 to 15). */
  [[nodiscard]] CX_FN std::uint8_t get_castling_rights() const noexcept {
    return static_cast<std::uint8_t>(get_field(CASTLING_SHIFT, CASTLING_MASK));
  }

  /** @brief Returns true when @p right is held. */
  [[nodiscard]] CX_FN bool has_castling_right(CastlingRight right) const noexcept {
    return (m_data & bit_of(right)) != 0U;
  }

  /** @brief Grants or revokes a given castling right. */
  CX_FN void set_castling_right(CastlingRight right, bool allow) noexcept {
    allow ? set_castling_right(right) : unset_castling_right(right);
  }

  /** @brief Grants @p right; no effect if already held. */
  CX_FN void set_castling_right(CastlingRight right) noexcept { m_data |= bit_of(right); }

  /** @brief Revokes @p right; no effect if not held. */
  CX_FN void unset_castling_right(CastlingRight right) noexcept { m_data &= ~bit_of(right); }

  /**
   * @brief Revokes every right absent from @p kept, a mask of CastlingRight bits; never grants any.
   *
   * Afterwards, castling_rights() is the intersection of the rights held before and @p kept.
   */
  CX_FN void keep_castling_rights(std::uint8_t kept) noexcept {
    m_data &= ~(CASTLING_MASK << CASTLING_SHIFT) | (static_cast<std::uint32_t>(kept) << CASTLING_SHIFT);
  }

  /** @brief Returns the en passant target square, or NO_SQUARE when there is none. */
  [[nodiscard]] CX_FN Square get_en_passant_square() const noexcept {
    return Square(static_cast<int>(get_field(EN_PASSANT_SHIFT, EN_PASSANT_MASK)), std::in_place);
  }

  /** @brief Sets the en passant target square; pass NO_SQUARE to clear it. */
  CX_FN void set_en_passant_square(Square square) noexcept {
    set_field(EN_PASSANT_SHIFT, EN_PASSANT_MASK, square.flat_index());
  }

  /** @brief Returns the number of halfmoves since the last capture or pawn move (50-move rule). */
  [[nodiscard]] CX_FN int get_halfmove_clock() const noexcept {
    return static_cast<int>(get_field(HALFMOVE_SHIFT, HALFMOVE_MASK));
  }

  /**
   * @brief Sets the halfmove clock.
   * @pre 0 <= @p clock <= MAX_HALFMOVE_CLOCK
   */
  CX_FN void set_halfmove_clock(int clock) noexcept {
    assert(clock >= 0 && clock <= MAX_HALFMOVE_CLOCK);
    set_field(HALFMOVE_SHIFT, HALFMOVE_MASK, static_cast<unsigned>(clock));
  }

  /** @brief Returns the fullmove number: 1 at the start, incremented after each Black move. */
  [[nodiscard]] CX_FN int get_fullmove_number() const noexcept {
    return static_cast<int>(get_field(FULLMOVE_SHIFT, FULLMOVE_MASK));
  }

  /**
   * @brief Sets the fullmove number.
   * @pre 1 <= @p number <= MAX_FULLMOVE_NUMBER
   */
  CX_FN void set_fullmove_number(int number) noexcept {
    assert(number >= 1 && number <= MAX_FULLMOVE_NUMBER);
    set_field(FULLMOVE_SHIFT, FULLMOVE_MASK, static_cast<unsigned>(number));
  }

  /** @brief Returns the packed 32-bit encoding (layout in BoardState). */
  [[nodiscard]] CX_FN std::uint32_t get_data() const noexcept { return m_data; }

  /**
   * @brief Returns true when both states describe the same position: same side to move, castling rights and en
   * passant square. The move counters are ignored, as they record game history rather than the position.
   */
  [[nodiscard]] CX_FN bool is_same_position(const BoardState& other) const noexcept {
    return ((m_data ^ other.m_data) & POSITION_BITS) == 0U;
  }

  /** @brief Returns true when every field matches, move counters included (see is_same_position()). */
  [[nodiscard]] CX_FN bool operator==(const BoardState& other) const noexcept = default;
};

static_assert(sizeof(BoardState) == 4, "A board state fits in 32 bits");
static_assert(std::is_trivially_copyable_v<BoardState>, "Board states are copied as plain integers");

}  // namespace bitbishop
