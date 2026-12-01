#pragma once

#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cctype>
#include <format>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>

namespace bitbishop {

/**
 * @struct Move
 * @brief Represents a chess move, including metadata about its properties.
 *
 * This struct encapsulates all information required to describe a move in chess:
 * - The starting and target squares.
 * - Optional promotion piece (for pawn promotions).
 * - Flags indicating special move types (capture, en passant, castling).
 */
struct Move {
  Square from;                                    ///< The starting square of the move.
  Square to;                                      ///< The target square of the move.
  std::optional<Piece> promotion = std::nullopt;  ///< The piece to promote to (if applicable, e.g., for pawns).
  bool is_capture = false;                        ///< True if the move captures an opponent's piece.
  bool is_en_passant = false;                     ///< True if the move is an en passant capture.
  bool is_castling = false;                       ///< True if the move is a castling move (kingside or queenside)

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
};

/**
 * @brief Writes the move in UCI notation (e.g. "e2e4", "e7e8q"), as Move::to_uci() returns it.
 */
std::ostream& operator<<(std::ostream& out, const Move& move);

}  // namespace bitbishop