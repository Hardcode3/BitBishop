#pragma once

#include <array>
#include <bitbishop/config.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cassert>
#include <cctype>
#include <cstddef>
#include <ostream>
#include <string>
#include <utility>

namespace bitbishop {

/**
 * @struct Move
 * @brief Represents a chess move, including metadata about its properties.
 *
 * This struct encapsulates all information required to describe a move in chess:
 * - The starting and target squares.
 * - The promotion piece (for pawn promotions), or pieces::NO_PIECE.
 * - Flags indicating special move types (capture, en passant, castling).
 *
 * A default-constructed move goes from NO_SQUARE to NO_SQUARE and is never legal: the default values only exist so
 * that MoveList can store its moves in a std::array.
 */
struct Move {
  Square from = squares::NO_SQUARE;    ///< The starting square of the move.
  Square to = squares::NO_SQUARE;      ///< The target square of the move.
  Piece promotion = pieces::NO_PIECE;  ///< The piece to promote to, or NO_PIECE if the move is not a promotion.
  bool is_capture = false;             ///< True if the move captures an opponent's piece.
  bool is_en_passant = false;          ///< True if the move is an en passant capture.
  bool is_castling = false;            ///< True if the move is a castling move (kingside or queenside)

  static CX_INLINE std::size_t UCI_MOVE_CHAR_REPR_SIZE = 4;
  static CX_INLINE std::size_t UCI_MOVE_PROMOTION_CHAR_REPR_SIZE = 5;

  /**
   * @brief Converts move to UCI notation.
   * @return String in UCI format (e.g., "e2e4", "e7e8q")
   */
  [[nodiscard]] std::string to_uci() const;

  /**
   * @brief Creates a move instance from its UCI (Universal Chess Interface) string notation.
   *
   * @param str The UCI string representing the move. It must have either 4 or 5 characters:
   *   - The first two characters denote the source square of the piece.
   *   - The next two characters denote the destination square of the piece.
   *   - The fifth character (optional) specifies the promoted piece type if this is a promotion move.
   *
   * @return Move A new Move object initialized with the provided UCI string.
   *
   * Note that promotion piece is always lowercase because its color is implicitly described by the destination
   * square.
   *
   * @warning The move is built without a position: is_capture and is_en_passant are never set, and is_castling
   * is guessed from the squares only (e1g1, e1c1, e8g8, e8c8), whatever piece moves. To play a move received
   * from a GUI, use uci::find_legal_move(), which returns the legal move of the position with every flag set.
   *
   * @see https://www.chessprogramming.org/Algebraic_Chess_Notation
   */
  [[nodiscard]] static Move from_uci(const std::string& str);

  /**
   * @brief Creates a normal (non-special) move.
   * @param from The starting square of the move.
   * @param to The target square of the move.
   * @param is_capture True if the move captures an opponent's piece; false otherwise.
   * @return A Move instance representing the normal move.
   */
  [[nodiscard]] static Move make(Square from, Square to, bool is_capture = false) noexcept;

  /**
   * @brief Creates a pawn promotion move.
   * @param from The starting square of the pawn.
   * @param to The target square where the promotion occurs.
   * @param piece The piece type to promote the pawn into.
   * @param is_capture True if the move captures an opponent's piece; false otherwise.
   * @return A Move instance representing the promotion move.
   */
  [[nodiscard]] static Move make_promotion(Square from, Square to, Piece piece, bool is_capture = false) noexcept;

  /**
   * @brief Creates an en passant capture move.
   * @param from The starting square of the capturing pawn.
   * @param to The target square where the capturing pawn lands.
   * @return A Move instance representing the en passant capture.
   */
  [[nodiscard]] static Move make_en_passant(Square from, Square to) noexcept;

  /**
   * @brief Creates a castling move.
   * @param from The starting square of the king.
   * @param to The target square of the king during castling.
   * @return A Move instance representing the castling move.
   */
  [[nodiscard]] static Move make_castling(Square from, Square to) noexcept;

  /**
   * @brief Two moves are equal when all their fields are: squares, promotion piece and flags.
   */
  [[nodiscard]] bool operator==(const Move& other) const noexcept = default;

  /**
   * @brief Writes the move in UCI notation (e.g. "e2e4", "e7e8q"), as Move::to_uci() returns it.
   */
  friend std::ostream& operator<<(std::ostream& out, const Move& move);
};

/**
 * @brief Fixed-capacity list of moves, stored inline: it never allocates.
 *
 * @note The capacity, MAX_MOVE_COUNT, is above the largest number of legal moves of any chess position (218), see
 * https://chessprogramming.org/Chess_Position.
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
   * @brief Appends a copy of @p move.
   * @pre The list is not full.
   */
  void push_back(const Move& move) noexcept {
    assert(m_size < MAX_MOVE_COUNT);
    m_moves[m_size++] = move;
  }

  /**
   * @brief Appends a move built from @p args, as Move(args...).
   * @return The appended move.
   * @pre The list is not full.
   */
  template <class... Args>
  Move& emplace_back(Args&&... args) noexcept {
    assert(m_size < MAX_MOVE_COUNT);
    return m_moves[m_size++] = Move(std::forward<Args>(args)...);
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
