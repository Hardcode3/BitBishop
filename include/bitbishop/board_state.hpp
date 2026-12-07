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
 * @brief A castling right, given as its bit in BoardState::castling_rights().
 *
 * The bits follow the order of the FEN (KQkq), from the lowest: the mask of the rights indexes the castling keys of
 * zobrist::Tables.
 */
enum class CastlingRight : std::uint8_t {
  WHITE_KINGSIDE = 1U << 0U,   ///< K
  WHITE_QUEENSIDE = 1U << 1U,  ///< Q
  BLACK_KINGSIDE = 1U << 2U,   ///< k
  BLACK_QUEENSIDE = 1U << 3U,  ///< q
};

/**
 * @class BoardState
 * @brief Game state that is not encoded by piece placement (FEN fields 2 to 6), packed in 32 bits.
 *
 * Layout, most significant bit on the left:
 * @code
 *   31 ... 20 | 19 ... 12 | 11 ... 5 |   4   |  3  2  1  0
 *   fullmove  | halfmove  | en pass. | white |  q  k  Q  K
 * @endcode
 * - castling rights: one bit per CastlingRight, the mask read by castling_rights();
 * - white: set when White is to move;
 * - en passant: the flat index of the en passant square, 64 (NO_SQUARE) when there is none;
 * - halfmove clock: 8 bits, up to MAX_HALFMOVE_CLOCK (the 75-move rule ends a game at 150);
 * - fullmove number: 12 bits, up to MAX_FULLMOVE_NUMBER.
 *
 * The default state is a complete one, so that a state built from a partial FEN (e.g. an EPD-like FEN without the two
 * counters) is always fully initialized: White to move, no castling right, no en passant square, the halfmove clock at
 * 0 and the fullmove number at 1.
 *
 * Kept in its own header, separate from Board, so that bitbishop/zobrist.hpp can define the state toggles of
 * zobrist::Hash inline without including bitbishop/board.hpp (which itself includes bitbishop/zobrist.hpp).
 */
class BoardState {
 public:
  static CX_INLINE int MAX_HALFMOVE_CLOCK = 0xFF;    ///< Largest halfmove clock, on 8 bits
  static CX_INLINE int MAX_FULLMOVE_NUMBER = 0xFFF;  ///< Largest fullmove number, on 12 bits

 private:
  static CX_INLINE unsigned CASTLING_MASK = 0xFU;  ///< Bits of the castling rights, from bit 0
  static CX_INLINE unsigned WHITE_TO_MOVE_SHIFT = 4;
  static CX_INLINE unsigned EN_PASSANT_SHIFT = 5;
  static CX_INLINE unsigned EN_PASSANT_MASK = 0x7FU;
  static CX_INLINE unsigned HALFMOVE_SHIFT = 12;
  static CX_INLINE unsigned HALFMOVE_MASK = 0xFFU;
  static CX_INLINE unsigned FULLMOVE_SHIFT = 20;
  static CX_INLINE unsigned FULLMOVE_MASK = 0xFFFU;

  /// Bits of the state that tell positions apart: side to move, castling rights and en passant square
  static CX_INLINE std::uint32_t POSITION_BITS = (1U << HALFMOVE_SHIFT) - 1U;

  /// White to move, no castling right, no en passant square, halfmove clock 0, fullmove number 1
  static CX_INLINE std::uint32_t DEFAULT_DATA = (1U << WHITE_TO_MOVE_SHIFT) |
                                                (static_cast<unsigned>(Square::NO_SQUARE) << EN_PASSANT_SHIFT) |
                                                (1U << FULLMOVE_SHIFT);

  std::uint32_t m_data = DEFAULT_DATA;  ///< The fields, see the layout of BoardState

  /// The field of @p mask at bit @p shift
  [[nodiscard]] CX_FN unsigned field(unsigned shift, unsigned mask) const noexcept { return (m_data >> shift) & mask; }

  /// Writes @p value in the field of @p mask at bit @p shift, leaving the others untouched
  CX_FN void set_field(unsigned shift, unsigned mask, unsigned value) noexcept {
    assert((value & ~mask) == 0U);
    m_data = (m_data & ~(mask << shift)) | ((value & mask) << shift);
  }

  /// A castling right as its bit
  [[nodiscard]] static CX_FN unsigned bit_of(CastlingRight right) noexcept { return static_cast<unsigned>(right); }

 public:
  /** @brief Builds the default state, see BoardState. */
  BoardState() noexcept = default;

  /** @brief The side to move. */
  [[nodiscard]] CX_FN Color side_to_move() const noexcept { return is_white_to_move() ? Color::WHITE : Color::BLACK; }

  /** @brief Whether White is to move. */
  [[nodiscard]] CX_FN bool is_white_to_move() const noexcept { return field(WHITE_TO_MOVE_SHIFT, 1U) != 0U; }

  /**
   * @brief Sets the side to move.
   * @pre @p side is Color::WHITE or Color::BLACK.
   */
  CX_FN void set_side_to_move(Color side) noexcept {
    assert(is_valid(side));
    set_field(WHITE_TO_MOVE_SHIFT, 1U, side == Color::WHITE ? 1U : 0U);
  }

  /** @brief Gives the move to the other side. */
  CX_FN void flip_side_to_move() noexcept { m_data ^= 1U << WHITE_TO_MOVE_SHIFT; }

  /** @brief The castling rights, as a mask of CastlingRight bits (0 to 15). */
  [[nodiscard]] CX_FN std::uint8_t castling_rights() const noexcept {
    return static_cast<std::uint8_t>(m_data & CASTLING_MASK);
  }

  /** @brief Whether @p right is held. */
  [[nodiscard]] CX_FN bool has_castling_right(CastlingRight right) const noexcept {
    return (m_data & bit_of(right)) != 0U;
  }

  /** @brief Grants or removes @p right. */
  CX_FN void set_castling_right(CastlingRight right, bool allowed) noexcept {
    m_data = allowed ? (m_data | bit_of(right)) : (m_data & ~bit_of(right));
  }

  /**
   * @brief Removes every castling right missing from @p kept, a mask of CastlingRight bits: the rights left are those
   * held and kept.
   */
  CX_FN void keep_castling_rights(std::uint8_t kept) noexcept { m_data &= ~CASTLING_MASK | kept; }

  /** @brief The en passant target square, or NO_SQUARE when there is none. */
  [[nodiscard]] CX_FN Square en_passant_square() const noexcept {
    return Square(static_cast<int>(field(EN_PASSANT_SHIFT, EN_PASSANT_MASK)), std::in_place);
  }

  /** @brief Sets the en passant target square, NO_SQUARE for none. */
  CX_FN void set_en_passant_square(Square square) noexcept {
    set_field(EN_PASSANT_SHIFT, EN_PASSANT_MASK, square.flat_index());
  }

  /** @brief Halfmoves since the last pawn move or capture (50-move rule). */
  [[nodiscard]] CX_FN int halfmove_clock() const noexcept {
    return static_cast<int>(field(HALFMOVE_SHIFT, HALFMOVE_MASK));
  }

  /**
   * @brief Sets the halfmove clock.
   * @pre 0 <= @p clock <= MAX_HALFMOVE_CLOCK
   */
  CX_FN void set_halfmove_clock(int clock) noexcept {
    assert(clock >= 0 && clock <= MAX_HALFMOVE_CLOCK);
    set_field(HALFMOVE_SHIFT, HALFMOVE_MASK, static_cast<unsigned>(clock));
  }

  /** @brief Move number: starts at 1, incremented after each move of Black. */
  [[nodiscard]] CX_FN int fullmove_number() const noexcept {
    return static_cast<int>(field(FULLMOVE_SHIFT, FULLMOVE_MASK));
  }

  /**
   * @brief Sets the fullmove number.
   * @pre 0 <= @p number <= MAX_FULLMOVE_NUMBER
   */
  CX_FN void set_fullmove_number(int number) noexcept {
    assert(number >= 0 && number <= MAX_FULLMOVE_NUMBER);
    set_field(FULLMOVE_SHIFT, FULLMOVE_MASK, static_cast<unsigned>(number));
  }

  /** @brief The 32 bits of the state, see the layout of BoardState. */
  [[nodiscard]] CX_FN std::uint32_t raw() const noexcept { return m_data; }

  /**
   * @brief Whether both states give the same position: same side to move, castling rights and en passant square.
   * The two move counters are ignored, they record the history of the game, not the position.
   */
  [[nodiscard]] CX_FN bool same_position(const BoardState& other) const noexcept {
    return ((m_data ^ other.m_data) & POSITION_BITS) == 0U;
  }

  /** @brief Two states are equal when all their fields are, the move counters included. */
  [[nodiscard]] bool operator==(const BoardState& other) const noexcept = default;
};

static_assert(sizeof(BoardState) == 4, "A board state fits in 32 bits");
static_assert(std::is_trivially_copyable_v<BoardState>, "Board states are copied as plain integers");

}  // namespace bitbishop
