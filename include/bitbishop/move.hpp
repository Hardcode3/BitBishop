#pragma once

#include <array>
#include <bitbishop/color.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>
#include <type_traits>
#include <utility>

namespace bitbishop {

/**
 * @class Move
 * @brief A chess move packed in 16 bits: its two squares and a 4-bit flag giving its kind.
 *
 * Layout, most significant bit on the left:
 * @code
 *   15  14  13  12 | 11  10  9  8  7  6 | 5  4  3  2  1  0
 *        flag      |     to square      |   from square
 * @endcode
 *
 * The flag is the one of https://www.chessprogramming.org/Encoding_Moves, see Move::Flag. Its bits read:
 * - bit 3 (promotion): the move is a promotion, and bits 0-1 give the promotion piece (knight, bishop, rook, queen);
 * - bit 2 (capture): the move captures a piece, en passant included;
 * - otherwise bits 0-1 tell the special moves apart (double pawn push, castling, en passant).
 *
 * The promotion piece is stored without its color, which is the color of the promoting pawn: only a white pawn
 * reaches rank 8 and only a black one rank 1, so promotion() derives it from the destination square.
 *
 * Move::null() is all zeros: from A1 to A1, never legal. It stands for "no move". Move{} builds it too, but a
 * default-initialized move (`Move move;`) holds no value at all, see Move().
 *
 * A move is a value: two moves are equal when they have the same squares and the same flag.
 */
class Move {
 public:
  /**
   * @brief Kind of a move, stored in its 4 high bits.
   *
   * | value | promotion | capture | bit 1 | bit 0 | kind                                     |
   * |-------|-----------|---------|-------|-------|------------------------------------------|
   * |   0   |     0     |    0    |   0   |   0   | quiet move                               |
   * |   1   |     0     |    0    |   0   |   1   | double pawn push                         |
   * |   2   |     0     |    0    |   1   |   0   | kingside castling                        |
   * |   3   |     0     |    0    |   1   |   1   | queenside castling                       |
   * |   4   |     0     |    1    |   0   |   0   | capture                                  |
   * |   5   |     0     |    1    |   0   |   1   | en passant capture                       |
   * |  8-11 |     1     |    0    |   x   |   x   | promotion to knight, bishop, rook, queen |
   * | 12-15 |     1     |    1    |   x   |   x   | the same promotions, with a capture      |
   *
   * The values 6 and 7 are unused.
   */
  enum class Flag : std::uint8_t {
    QUIET = 0,                      ///< Any move of none of the kinds below
    DOUBLE_PAWN_PUSH = 1,           ///< Pawn pushed two squares from its starting rank
    KING_CASTLE = 2,                ///< Kingside castling, given as the move of the king
    QUEEN_CASTLE = 3,               ///< Queenside castling, given as the move of the king
    CAPTURE = 4,                    ///< Capture, other than en passant or with a promotion
    EN_PASSANT = 5,                 ///< En passant capture
    KNIGHT_PROMOTION = 8,           ///< Pawn push promoting to a knight
    BISHOP_PROMOTION = 9,           ///< Pawn push promoting to a bishop
    ROOK_PROMOTION = 10,            ///< Pawn push promoting to a rook
    QUEEN_PROMOTION = 11,           ///< Pawn push promoting to a queen
    KNIGHT_PROMOTION_CAPTURE = 12,  ///< Pawn capture promoting to a knight
    BISHOP_PROMOTION_CAPTURE = 13,  ///< Pawn capture promoting to a bishop
    ROOK_PROMOTION_CAPTURE = 14,    ///< Pawn capture promoting to a rook
    QUEEN_PROMOTION_CAPTURE = 15,   ///< Pawn capture promoting to a queen
  };

 private:
  static CX_INLINE unsigned TO_SHIFT = 6;                 ///< Position of the to square
  static CX_INLINE unsigned FLAG_SHIFT = 12;              ///< Position of the flag
  static CX_INLINE unsigned SQUARE_MASK = 0x3FU;          ///< Mask of a square, once shifted down
  static CX_INLINE unsigned CAPTURE_FLAG_BIT = 0x4U;      ///< Flag bit of every capture
  static CX_INLINE unsigned PROMOTION_FLAG_BIT = 0x8U;    ///< Flag bit of every promotion
  static CX_INLINE unsigned PROMOTION_PIECE_MASK = 0x3U;  ///< Flag bits of the promotion piece
  static CX_INLINE unsigned CASTLING_KIND_MASK = 0xEU;    ///< Flag bits telling castling from other moves...
  static CX_INLINE unsigned CASTLING_KIND = 0x2U;         ///< ...and their value for both castling flags

  /// Offset from a promotion piece in a flag (0 for a knight) to its Piece::Type (KNIGHT is 1)
  static CX_INLINE unsigned PROMOTION_TYPE_OFFSET = static_cast<unsigned>(Piece::Type::KNIGHT);

  /// Promotion type of each value of the promotion piece bits
  static CX_INLINE std::array<Piece::Type, 4> PROMOTION_TYPES = {
      Piece::KNIGHT,
      Piece::BISHOP,
      Piece::ROOK,
      Piece::QUEEN,
  };

  std::uint16_t m_data;  ///< from | (to << TO_SHIFT) | (flag << FLAG_SHIFT). No initializer: see Move().

  CX_FN explicit Move(std::uint16_t data) noexcept : m_data(data) {}

  /// The flag as an integer, for bit tests
  [[nodiscard]] CX_FN unsigned flag_bits() const noexcept { return static_cast<unsigned>(m_data) >> FLAG_SHIFT; }

  /// A flag as an integer, to compare with flag_bits()
  [[nodiscard]] static CX_FN unsigned bits_of(Flag flag) noexcept { return static_cast<unsigned>(flag); }

  /**
   * @brief The flag bits of a promotion to @p type, capture bit unset: the promotion bit and the piece in bits 0-1.
   * @pre type is KNIGHT, BISHOP, ROOK or QUEEN.
   */
  [[nodiscard]] static CX_FN unsigned promotion_bits(Piece::Type type) noexcept {
    assert(Piece(type, Color::WHITE).is_promotion());
    return PROMOTION_FLAG_BIT | (static_cast<unsigned>(type) - PROMOTION_TYPE_OFFSET);
  }

 public:
  /**
   * @brief Leaves the move uninitialized: `Move move;` holds no value until one is assigned.
   *
   * The constructor is trivial so that MoveList, a std::array of moves, costs nothing to create: with a zero
   * initializer, every MoveList would be zero-filled (512 bytes) before move generation overwrites it.
   * Value-initialization still zeroes the bits: Move{} is Move::null().
   */
  Move() noexcept = default;

  /**
   * @brief Packs a move from its squares and kind.
   * @param from Square the piece leaves
   * @param to Square the piece lands on
   * @param flag Kind of the move
   * @pre from and to are squares of the board, not NO_SQUARE.
   */
  CX_FN Move(Square from, Square to, Flag flag) noexcept
      : m_data(static_cast<std::uint16_t>(static_cast<unsigned>(from.flat_index()) |
                                          (static_cast<unsigned>(to.flat_index()) << TO_SHIFT) |
                                          (static_cast<unsigned>(flag) << FLAG_SHIFT))) {
    assert(from.is_valid() && to.is_valid());
  }

  /**
   * @brief The null move: all zeros, from A1 to A1, never legal.
   *
   * It stands for "no move", and is what Move{} builds. UCI writes it "0000".
   */
  [[nodiscard]] static CX_FN Move null() noexcept { return Move{}; }

  /**
   * @brief Rebuilds a move from its 16 bits, as raw() returns them (e.g. read back from a transposition table).
   */
  [[nodiscard]] static CX_FN Move from_raw(std::uint16_t data) noexcept { return Move(data); }

  /**
   * @brief Creates a quiet move: no capture, and none of the special moves below.
   * @param from The starting square of the move.
   * @param to The target square of the move, empty.
   */
  [[nodiscard]] static CX_FN Move make_quiet(Square from, Square to) noexcept { return {from, to, Flag::QUIET}; }

  /**
   * @brief Creates a capture that is neither en passant nor a promotion.
   * @param from The starting square of the move.
   * @param to The target square of the move, holding the captured piece.
   */
  [[nodiscard]] static CX_FN Move make_capture(Square from, Square to) noexcept { return {from, to, Flag::CAPTURE}; }

  /**
   * @brief Creates a double pawn push, the move that opens the square it crosses to en passant.
   * @param from The starting square of the pawn, on its starting rank.
   * @param to The target square of the pawn, two ranks ahead.
   */
  [[nodiscard]] static CX_FN Move make_double_pawn_push(Square from, Square to) noexcept {
    return {from, to, Flag::DOUBLE_PAWN_PUSH};
  }

  /**
   * @brief Creates a pawn promotion that does not capture.
   * @param from The starting square of the pawn.
   * @param to The target square, empty, on rank 8 or 1: it gives the color of the promotion piece.
   * @param type The type to promote the pawn into: KNIGHT, BISHOP, ROOK or QUEEN.
   */
  [[nodiscard]] static CX_FN Move make_promotion(Square from, Square to, Piece::Type type) noexcept {
    return {from, to, static_cast<Flag>(promotion_bits(type))};
  }

  /**
   * @brief Creates a pawn promotion that captures.
   * @param from The starting square of the pawn.
   * @param to The target square, holding the captured piece, on rank 8 or 1: it gives the color of the promotion
   * piece.
   * @param type The type to promote the pawn into: KNIGHT, BISHOP, ROOK or QUEEN.
   */
  [[nodiscard]] static CX_FN Move make_promotion_capture(Square from, Square to, Piece::Type type) noexcept {
    return {from, to, static_cast<Flag>(promotion_bits(type) | CAPTURE_FLAG_BIT)};
  }

  /**
   * @brief Creates an en passant capture move.
   * @param from The starting square of the capturing pawn.
   * @param to The target square where the capturing pawn lands.
   */
  [[nodiscard]] static CX_FN Move make_en_passant(Square from, Square to) noexcept {
    return {from, to, Flag::EN_PASSANT};
  }

  /**
   * @brief Creates a castling move, given as the move of the king.
   * @param from The starting square of the king, E1 or E8.
   * @param to The target square of the king: G1 or G8 to castle kingside, C1 or C8 to castle queenside.
   */
  [[nodiscard]] static CX_FN Move make_castling(Square from, Square to) noexcept {
    return {from, to, to.file() > from.file() ? Flag::KING_CASTLE : Flag::QUEEN_CASTLE};
  }

  /**
   * @brief Converts move to UCI notation.
   * @return String in UCI format (e.g., "e2e4", "e7e8q"), "0000" for the null move
   */
  [[nodiscard]] std::string to_uci() const;

  /** @brief The starting square of the move. */
  [[nodiscard]] CX_FN Square from() const noexcept {
    return Square(static_cast<int>(m_data & SQUARE_MASK), std::in_place);
  }

  /** @brief The target square of the move. */
  [[nodiscard]] CX_FN Square to() const noexcept {
    return Square(static_cast<int>((static_cast<unsigned>(m_data) >> TO_SHIFT) & SQUARE_MASK), std::in_place);
  }

  /** @brief The kind of the move. */
  [[nodiscard]] CX_FN Flag flag() const noexcept {
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange): the bits come from a Flag, or from raw() of a move
    return static_cast<Flag>(flag_bits());
  }

  /** @brief The 16 bits of the move, see the layout of Move. */
  [[nodiscard]] CX_FN std::uint16_t raw() const noexcept { return m_data; }

  /** @brief Whether this is Move::null(). */
  [[nodiscard]] CX_FN bool is_null() const noexcept { return m_data == 0; }

  /** @brief True if the move captures an opponent's piece, en passant and promotions included. */
  [[nodiscard]] CX_FN bool is_capture() const noexcept { return (flag_bits() & CAPTURE_FLAG_BIT) != 0; }

  /** @brief True if the move is a pawn promotion, with or without a capture. */
  [[nodiscard]] CX_FN bool is_promotion() const noexcept { return (flag_bits() & PROMOTION_FLAG_BIT) != 0; }

  /** @brief True if the move is an en passant capture. */
  [[nodiscard]] CX_FN bool is_en_passant() const noexcept { return flag_bits() == bits_of(Flag::EN_PASSANT); }

  /** @brief True if the move is a castling move (kingside or queenside). */
  [[nodiscard]] CX_FN bool is_castling() const noexcept { return (flag_bits() & CASTLING_KIND_MASK) == CASTLING_KIND; }

  /** @brief True if the move is a double pawn push. */
  [[nodiscard]] CX_FN bool is_double_pawn_push() const noexcept {
    return flag_bits() == bits_of(Flag::DOUBLE_PAWN_PUSH);
  }

  /**
   * @brief The type the pawn promotes to.
   * @return KNIGHT, BISHOP, ROOK or QUEEN for a promotion, NO_TYPE otherwise.
   */
  [[nodiscard]] CX_FN Piece::Type promotion_type() const noexcept {
    if (!is_promotion()) {
      return Piece::NO_TYPE;
    }
    return PROMOTION_TYPES[flag_bits() & PROMOTION_PIECE_MASK];
  }

  /**
   * @brief The piece the pawn promotes to, with its color, given by the destination rank.
   * @return The promotion piece, or NO_PIECE if the move is not a promotion.
   */
  [[nodiscard]] CX_FN Piece promotion() const noexcept {
    if (!is_promotion()) {
      return pieces::NO_PIECE;
    }
    return Piece(promotion_type(), to().rank() == RANK_8_IND ? Color::WHITE : Color::BLACK);
  }

  /**
   * @brief Two moves are equal when they have the same squares and the same flag.
   */
  [[nodiscard]] bool operator==(const Move& other) const noexcept = default;

  /**
   * @brief Writes the move in UCI notation (e.g. "e2e4", "e7e8q"), as Move::to_uci() returns it.
   */
  friend std::ostream& operator<<(std::ostream& out, const Move& move);
};

static_assert(sizeof(Move) == 2, "A move fits in 16 bits");
static_assert(std::is_trivially_copyable_v<Move>, "Moves are copied as plain integers");
static_assert(std::is_trivially_default_constructible_v<Move>, "A MoveList is created without filling its storage");

/**
 * @brief Fixed-capacity list of moves, stored inline: it never allocates.
 *
 * Creating a list costs nothing: its storage is left uninitialized, and only the moves appended are written.
 *
 * @note The capacity, MAX_MOVE_COUNT, is above the largest number of legal moves of any position a game can reach
 * (218), see https://chessprogramming.org/Chess_Position. A position no game can reach (a FEN with 26 queens, say) can
 * have more, so such positions must be rejected before generating their moves.
 * @note Appending to a full list, or accessing an element out of [0, size()), is caught by an assertion.
 */
class MoveList {
 public:
  static CX_VALUE std::size_t MAX_MOVE_COUNT = 256;  ///< Capacity of the list

 private:
  std::array<Move, MAX_MOVE_COUNT> m_moves;  ///< Storage, of which only the first m_size moves are meaningful
  std::size_t m_size = 0;                    ///< Number of moves in the list

 public:
  using value_type = Move;
  using size_type = std::size_t;
  using iterator = Move*;
  using const_iterator = const Move*;

  /**
   * @brief Builds an empty list, its storage left uninitialized.
   *
   * The constructor is user-provided, and not defaulted, so that value-initialization (`MoveList list{};`) does not
   * zero-fill the storage either, and so that a `const MoveList` can be default-initialized.
   */
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-member-init,modernize-use-equals-default): see above
  MoveList() noexcept {}

  /**
   * @brief Appends @p move.
   * @pre The list is not full.
   */
  void push_back(Move move) noexcept {
    assert(m_size < MAX_MOVE_COUNT);
    m_moves[m_size++] = move;
  }

  /**
   * @brief Removes every move. The storage is kept: this only resets the size.
   */
  void clear() noexcept { m_size = 0; }

  /**
   * @brief Number of moves in the list.
   */
  [[nodiscard]] std::size_t size() const noexcept { return m_size; }

  /**
   * @brief Whether the list holds no move.
   */
  [[nodiscard]] bool empty() const noexcept { return m_size == 0; }

  /**
   * @brief Capacity of the list, MAX_MOVE_COUNT.
   */
  [[nodiscard]] static std::size_t max_size() noexcept { return MAX_MOVE_COUNT; }

  /**
   * @brief Move at @p idx.
   * @pre idx < size()
   */
  [[nodiscard]] Move& operator[](std::size_t idx) noexcept {
    assert(idx < m_size);
    return m_moves[idx];
  }

  /**
   * @brief Move at @p idx.
   * @pre idx < size()
   */
  [[nodiscard]] const Move& operator[](std::size_t idx) const noexcept {
    assert(idx < m_size);
    return m_moves[idx];
  }

  /**
   * @brief First move of the list.
   * @pre The list is not empty.
   */
  [[nodiscard]] const Move& front() const noexcept {
    assert(m_size > 0);
    return m_moves[0];
  }

  /**
   * @brief Last move of the list.
   * @pre The list is not empty.
   */
  [[nodiscard]] const Move& back() const noexcept {
    assert(m_size > 0);
    return m_moves[m_size - 1];
  }

  // The iterators are raw pointers into m_moves: end() is one past its last meaningful move
  // NOLINTBEGIN(cppcoreguidelines-pro-bounds-pointer-arithmetic)
  [[nodiscard]] iterator begin() noexcept { return m_moves.data(); }
  [[nodiscard]] iterator end() noexcept { return m_moves.data() + m_size; }
  [[nodiscard]] const_iterator begin() const noexcept { return m_moves.data(); }
  [[nodiscard]] const_iterator end() const noexcept { return m_moves.data() + m_size; }
  // NOLINTEND(cppcoreguidelines-pro-bounds-pointer-arithmetic)
};

}  // namespace bitbishop
