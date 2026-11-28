#pragma once

#include <bitbishop/bitboard.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/zobrist.hpp>
#include <optional>
#include <vector>

namespace bitbishop {

/**
 * @brief Game state that is not encoded by piece placement (FEN fields 2 to 6).
 *
 * Every field has a default value so that a state is always fully initialized, even when it is built from
 * a partial FEN (e.g. an EPD-like FEN without the two clocks).
 */
struct BoardState {
  bool m_is_white_turn = true;                           ///< True if it is White's turn
  std::optional<Square> m_en_passant_sq = std::nullopt;  ///< En passant target square, or nullopt if none

  // Castling abilities
  // TODO: Use a 4-bits mask instead: same meaning but there is no conversion from booleans
  // to int to compute Zobrist hash.
  bool m_white_castle_kingside = false;   ///< White may castle kingside
  bool m_white_castle_queenside = false;  ///< White may castle queenside
  bool m_black_castle_kingside = false;   ///< Black may castle kingside
  bool m_black_castle_queenside = false;  ///< Black may castle queenside

  // 50-move rule state
  int m_halfmove_clock = 0;   ///< Counts halfmoves since last pawn move or capture
  int m_fullmove_number = 1;  ///< Move number (starts at 1, incremented after Black’s move)

  [[nodiscard]] bool operator==(const BoardState& other) const noexcept {
    if (this == &other) {
      return true;
    }
    return m_is_white_turn == other.m_is_white_turn && m_en_passant_sq == other.m_en_passant_sq &&
           m_white_castle_kingside == other.m_white_castle_kingside &&
           m_white_castle_queenside == other.m_white_castle_queenside &&
           m_black_castle_kingside == other.m_black_castle_kingside &&
           m_black_castle_queenside == other.m_black_castle_queenside && m_halfmove_clock == other.m_halfmove_clock &&
           m_fullmove_number == other.m_fullmove_number;
  }

  [[nodiscard]] bool operator!=(const BoardState& other) const noexcept { return !(*this == other); }
};

/**
 * @class Board
 * @brief Represents a complete chess position.
 *
 * Internally, each piece type for each color is stored in its own Bitboard:
 * - White: pawns, rooks, bishops, knights, king, queen
 * - Black: pawns, rooks, bishops, knights, king, queen
 *
 * Additional game state is tracked:
 * - Active color (white to move or black to move)
 * - En passant target square (if available)
 * - Castling rights (white/black kingside/queenside)
 * - Halfmove clock (for 50-move rule)
 * - Fullmove number (increments after Black’s move)
 *
 * The class provides utilities to query occupied squares,
 * retrieve/set/remove individual pieces, and print the board.
 */
class Board {
 private:
  // Piece bitboards
  Bitboard m_w_pawns, m_w_rooks, m_w_bishops, m_w_knights, m_w_king, m_w_queens;
  Bitboard m_b_pawns, m_b_rooks, m_b_bishops, m_b_knights, m_b_king, m_b_queens;

  // Game state
  BoardState m_state;
  Zobrist::Key m_zobrist_hash = Zobrist::NULL_HASH;

 public:
  /**
   * @brief Constructs an empty starting board.
   *
   * By default, initializes to the standard chess opening position.
   *
   * @see https://www.chess.com/terms/fen-chess
   */
  Board();

  /**
   * @brief Constructs a board from a FEN string.
   * @param fen Forsyth–Edwards Notation describing a chess position.
   *
   * @see https://www.chess.com/terms/fen-chess
   */
  explicit Board(const std::string& fen);

  [[nodiscard]] static Board StartingPosition() noexcept {
    return Board("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
  }

  [[nodiscard]] static Board Empty() noexcept { return Board("8/8/8/8/8/8/8/8 b - - 0 1"); }

  /**
   * @brief Retrieves the piece on a given square.
   * @param square The square to query.
   * @return Piece located on `sq' or std::nullopt if no piece lays on that square.
   */
  [[nodiscard]] std::optional<Piece> get_piece(Square square) const noexcept;

  /**
   * @brief Moves a piece from one square to another.
   *
   * The function will move the piece of any type/color from `from` to `to`.
   * If a piece already exists on `to`, it is removed (captured).
   * If no piece exists on `from`, sinlently returns.
   * If `from` and `to` are identical, silently returns.
   *
   * @param from Source square
   * @param to Destination square
   */
  void move_piece(Square from, Square to) noexcept;

  /**
   * @brief (Re)Places a piece on a given square.
   * @param square The square where the piece will be placed.
   * @param piece The piece type (including color).
   */
  void set_piece(Square square, Piece piece) noexcept;

  /**
   * @brief Removes any piece from a given square.
   * @param square The square to clear.
   */
  void remove_piece(Square square) noexcept;

  /**
   * @brief Prints the board to std::cout.
   *
   * Prints an ASCII board with ranks 8 → 1 and files A → H.
   * Example:
   * @code
   * r n b q k b n r
   * p p p p p p p p
   * . . . . . . . .
   * . . . . . . . .
   * . . . . . . . .
   * . . . . . . . .
   * P P P P P P P P
   * R N B Q K B N R
   * @endcode
   */
  void print() const noexcept;

  /**
   * @brief Returns a bitboard containing all white pieces.
   */
  [[nodiscard]] Bitboard white_pieces() const noexcept;

  /**
   * @brief Returns a bitboard containing all black pieces.
   */
  [[nodiscard]] Bitboard black_pieces() const noexcept;

  /**
   * @brief Returns a bitboard containing all occupied squares (both sides).
   */
  [[nodiscard]] Bitboard occupied() const noexcept;

  /**
   * @brief Returns a bitboard of all empty squares on the board.
   *
   * @return Bitboard with bits set where no piece occupies a square.
   */
  [[nodiscard]] Bitboard unoccupied() const noexcept { return ~occupied(); }

  /**
   * @brief Returns the square of the king for the given color.
   *
   * In standard chess, a king is always present. However, for tests, variants,
   * or incomplete board setups, the king may be missing. To handle this safely,
   * the result is returned as a std::optional.
   *
   * @param us Color of the king
   * @return std::optional<Square> containing the king's square if present, std::nullopt otherwise
   */
  [[nodiscard]] std::optional<Square> king_square(Color us) const noexcept { return king(us).pop_lsb(); }

  /**
   * @brief Returns a bitboard representing all pawns belonging to the given side to move.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's pawns.
   */
  [[nodiscard]] Bitboard pawns(Color side) const noexcept { return (side == Color::WHITE) ? m_w_pawns : m_b_pawns; }

  /**
   * @brief Returns a bitboard representing the king belonging to the given side to move.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing the square occupied by that side's king.
   */
  [[nodiscard]] Bitboard king(Color side) const noexcept { return (side == Color::WHITE) ? m_w_king : m_b_king; }

  /**
   * @brief Returns a bitboard representing all rooks belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's rooks.
   */
  [[nodiscard]] Bitboard rooks(Color side) const noexcept { return (side == Color::WHITE) ? m_w_rooks : m_b_rooks; }

  /**
   * @brief Returns a bitboard representing all knights belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's knights.
   */
  [[nodiscard]] Bitboard knights(Color side) const noexcept {
    return (side == Color::WHITE) ? m_w_knights : m_b_knights;
  }

  /**
   * @brief Returns a bitboard representing all bishops belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's bishop.
   */
  [[nodiscard]] Bitboard bishops(Color side) const noexcept {
    return (side == Color::WHITE) ? m_w_bishops : m_b_bishops;
  }

  /**
   * @brief Returns a bitboard representing the queen(s) belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's queen(s).
   */
  [[nodiscard]] Bitboard queens(Color side) const noexcept { return (side == Color::WHITE) ? m_w_queens : m_b_queens; }

  /**
   * @brief Returns a bitboard of all enemy pieces relative to the given side to move.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard of all opposing pieces.
   */
  [[nodiscard]] Bitboard enemy(Color side) const noexcept {
    return (side == Color::WHITE) ? black_pieces() : white_pieces();
  }

  /**
   * @brief Returns a bitboard of all friendly pieces relative to the given side to move.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard of all friendly pieces.
   */
  [[nodiscard]] Bitboard friendly(Color side) const noexcept {
    return (side == Color::WHITE) ? white_pieces() : black_pieces();
  }

  /**
   * @brief Returns the number of pieces on the board.
   *
   * @return Number of squares occupied by pieces on the board.
   */
  [[nodiscard]] std::size_t pieces_count() const noexcept { return occupied().count(); }

  [[nodiscard]] BoardState get_state() const noexcept { return m_state; }
  void set_state(BoardState state) noexcept {
    Zobrist::mutate_board_state_diff(m_state, state, m_zobrist_hash);
    m_state = state;
  }

  [[nodiscard]] Color get_side_to_move() const noexcept {
    return m_state.m_is_white_turn ? Color::WHITE : Color::BLACK;
  }
  void set_side_to_move(Color us) noexcept {
    const bool next_is_white_turn = (us == Color::WHITE);
    if (m_state.m_is_white_turn == next_is_white_turn) {
      return;
    }
    m_state.m_is_white_turn = next_is_white_turn;
    Zobrist::mutate_side_to_move(m_zobrist_hash);
  }

  /**
   * @brief Returns the current en passant target square, if any.
   *
   * @return Optional square indicating where an en passant capture is possible,
   * or `std::nullopt` if no en passant square is available.
   *
   * Example:
   * @code
   * if (auto sq = board.en_passant_square()) {
   *     std::cout << "En passant possible at " << *sq << "\n";
   * }
   * @endcode
   */
  [[nodiscard]] std::optional<Square> en_passant_square() const noexcept { return m_state.m_en_passant_sq; }

  /**
   * @brief Checks if the given side has kingside castling rights.
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return true if kingside castling rights is available, false otherwise
   */
  [[nodiscard]] bool has_kingside_castling_rights(Color side) const noexcept {
    return (side == Color::WHITE) ? m_state.m_white_castle_kingside : m_state.m_black_castle_kingside;
  }

  /**
   * @brief Checks if the given side has queenside castling rights.
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return true if queenside castling rights is available, false otherwise
   */
  [[nodiscard]] bool has_queenside_castling_rights(Color side) const noexcept {
    return (side == Color::WHITE) ? m_state.m_white_castle_queenside : m_state.m_black_castle_queenside;
  }

  /**
   * @brief Checks if kingside castling is legal.
   *
   * Kingside castling (also called short castling or O-O) is legal when:
   * - Neither the king nor the kingside rook have previously moved
   * - All squares between the king and the kingside rook are empty
   * - The king is not currently in check
   * - The king does not pass through or land on a square that is under attack
   *
   * @param side Color of the side to check
   * @return true if kingside castling is legal, false otherwise
   */
  [[nodiscard]] bool can_castle_kingside(Color side) const noexcept;

  /**
   * @brief Checks if queenside castling is legal.
   *
   * Queenside castling (also called long castling or O-O-O) is legal when:
   * - Neither the king nor the queenside rook have previously moved
   * - All squares between the king and the queenside rook are empty
   * - The king is not currently in check
   * - The king does not pass through or land on a square that is under attack
   *
   * @param side Color of the side to check
   * @return true if queenside castling is legal, false otherwise
   */
  [[nodiscard]] bool can_castle_queenside(Color side) const noexcept;

  [[nodiscard]] bool has_insufficient_material() const noexcept;

  [[nodiscard]] Zobrist::Key get_zobrist_hash() const noexcept { return m_zobrist_hash; }

  /**
   * @brief Retrieves Board's FEN.
   * @return FEN built from to the internal board representation.
   */
  [[nodiscard]] std::string get_fen() const noexcept;

  friend std::ostream& operator<<(std::ostream& out, const Board& board) noexcept;

  /**
   * @brief Checks if two boards represent the same chess position.
   *
   * Compares piece placement, side to move, en passant square, and castling rights.
   * Ignores half-move clock and full-move number.
   *
   * @param other The board to compare against
   * @return true if positions are identical, false otherwise
   */
  [[nodiscard]] bool operator==(const Board& other) const noexcept;

  /**
   * @brief Checks if two boards represent different positions.
   *
   * Logical negation of operator==().
   *
   * @param other The board to compare against
   * @return true if positions differ, false otherwise
   */
  [[nodiscard]] bool operator!=(const Board& other) const noexcept;
};

}  // namespace bitbishop