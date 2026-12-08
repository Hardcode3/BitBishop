#pragma once

#include <array>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/zobrist.hpp>
#include <cstddef>
#include <ostream>
#include <string>

namespace bitbishop {

/**
 * @class Board
 * @brief Represents a complete chess position.
 *
 * Piece placement is stored in three representations, each one answering a different query in constant time:
 * - one Bitboard per color and piece type (the reference representation, used by move generation);
 * - a mailbox, giving the piece standing on each square (cache for get_piece());
 * - one occupancy Bitboard per color (cache for friendly(), enemy() and occupied()).
 *
 * The three representations and the Zobrist hash are only modified together, by add_piece() and remove_piece():
 * every other edit (set_piece(), move_piece(), the FEN constructor) goes through them, so the caches can never drift
 * from the piece bitboards.
 *
 * Additional game state is tracked in a BoardState:
 * - Active color (white to move or black to move)
 * - En passant target square (if available)
 * - Castling rights (white/black kingside/queenside)
 * - Halfmove clock (for 50-move rule)
 * - Fullmove number (increments after Black’s move)
 *
 * Small getters called in move generation hot loops are defined inline below the class definition.
 */
class Board {
 private:
  /// Piece bitboards, indexed by Piece::index(). The entries of no piece (see Piece::TABLE_SIZE) stay empty.
  std::array<Bitboard, Piece::TABLE_SIZE> m_pieces{};

  /// Cache: piece standing on each square, indexed by Square::flat_index()
  std::array<Piece, BOARD_SIZE> m_mailbox{};  // NO_PIECE on empty squares

  /// Cache: all the pieces of a color, indexed by color (to_index())
  std::array<Bitboard, COLOR_COUNT> m_side_occupancy{};

  // Game state
  BoardState m_state;
  zobrist::Hash m_zobrist_hash;

 public:
  /**
   * @brief Constructs a board set to the standard chess starting position.
   *
   * @see https://www.chess.com/terms/fen-chess
   */
  Board();

  /**
   * @brief Constructs a board from a FEN string.
   *
   * The two counters are optional: a missing, unreadable or out-of-range one (halfmove clock outside
   * [0, BoardState::MAX_HALFMOVE_CLOCK], fullmove number outside [1, BoardState::MAX_FULLMOVE_NUMBER]) keeps its
   * default value, 0 for the halfmove clock and 1 for the fullmove number.
   *
   * @param fen Forsyth–Edwards Notation describing a chess position.
   *
   * @see https://www.chess.com/terms/fen-chess
   */
  explicit Board(const std::string& fen);

  /**
   * @brief Returns a board set to the standard chess starting position.
   */
  [[nodiscard]] static Board StartingPosition();

  /**
   * @brief Returns a board without any piece, Black to move.
   */
  [[nodiscard]] static Board Empty();

  /**
   * @brief Returns a bitboard of the pieces of a given color and type.
   *
   * @param side The color of the pieces.
   * @param type The type of the pieces.
   * @return Bitboard containing all squares occupied by these pieces.
   */
  [[nodiscard]] Bitboard get_pieces(Color side, Piece::Type type) const noexcept;

  /**
   * @brief Returns a bitboard of all the pieces of a given color.
   *
   * @param side The color of the pieces.
   * @return Bitboard containing all squares occupied by that side's pieces.
   */
  [[nodiscard]] Bitboard get_pieces(Color side) const noexcept;

  /**
   * @brief Retrieves the piece on a given square.
   * @param square The square to query.
   * @return Piece located on `square`, or pieces::NO_PIECE if the square is empty.
   */
  [[nodiscard]] Piece get_piece(Square square) const noexcept;

  /**
   * @brief Returns a bitboard representing all pawns belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's pawns.
   */
  [[nodiscard]] Bitboard pawns(Color side) const noexcept;

  /**
   * @brief Returns a bitboard representing all knights belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's knights.
   */
  [[nodiscard]] Bitboard knights(Color side) const noexcept;

  /**
   * @brief Returns a bitboard representing all bishops belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's bishops.
   */
  [[nodiscard]] Bitboard bishops(Color side) const noexcept;

  /**
   * @brief Returns a bitboard representing all rooks belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's rooks.
   */
  [[nodiscard]] Bitboard rooks(Color side) const noexcept;

  /**
   * @brief Returns a bitboard representing the queen(s) belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing all squares occupied by that side's queen(s).
   */
  [[nodiscard]] Bitboard queens(Color side) const noexcept;

  /**
   * @brief Returns a bitboard representing the king belonging to the given side.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard containing the square occupied by that side's king.
   */
  [[nodiscard]] Bitboard king(Color side) const noexcept;

  /**
   * @brief Returns the square of the king for the given color.
   *
   * In standard chess, a king is always present. However, for tests, variants,
   * or incomplete board setups, the king may be missing.
   *
   * @param us Color of the king
   * @return The king's square, or squares::NO_SQUARE if `us` has no king
   */
  [[nodiscard]] Square king_square(Color us) const noexcept;

  /**
   * @brief Returns a bitboard containing all white pieces.
   */
  [[nodiscard]] Bitboard white_pieces() const noexcept;

  /**
   * @brief Returns a bitboard containing all black pieces.
   */
  [[nodiscard]] Bitboard black_pieces() const noexcept;

  /**
   * @brief Returns a bitboard of all friendly pieces relative to the given side to move.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard of all friendly pieces.
   */
  [[nodiscard]] Bitboard friendly(Color side) const noexcept;

  /**
   * @brief Returns a bitboard of all enemy pieces relative to the given side to move.
   *
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return Bitboard of all opposing pieces.
   */
  [[nodiscard]] Bitboard enemy(Color side) const noexcept;

  /**
   * @brief Returns a bitboard containing all occupied squares (both sides).
   */
  [[nodiscard]] Bitboard occupied() const noexcept;

  /**
   * @brief Returns a bitboard of all empty squares on the board.
   *
   * @return Bitboard with bits set where no piece occupies a square.
   */
  [[nodiscard]] Bitboard unoccupied() const noexcept;

  /**
   * @brief Returns the number of pieces on the board.
   *
   * @return Number of squares occupied by pieces on the board.
   */
  [[nodiscard]] std::size_t pieces_count() const noexcept;

  /**
   * @brief (Re)Places a piece on a given square.
   *
   * Any piece already standing on `square` is removed first.
   *
   * @pre `piece` is valid (see Piece::is_valid()): use remove_piece() to empty a square.
   * @param square The square where the piece will be placed.
   * @param piece The piece type (including color).
   */
  void set_piece(Square square, Piece piece) noexcept;

  /**
   * @brief Places a piece on an empty square.
   *
   * Cheaper than set_piece(), which first removes the piece standing on the square, if any: for callers that know the
   * square is empty, such as moves::MoveExecution.
   *
   * @pre `square` is empty (asserted).
   * @pre `piece` is valid (see Piece::is_valid()).
   * @param square The empty square where the piece will be placed.
   * @param piece The piece type (including color).
   */
  void add_piece(Square square, Piece piece) noexcept;

  /**
   * @brief Removes any piece from a given square.
   *
   * If no piece stands on `square`, silently returns.
   *
   * @param square The square to clear.
   */
  void remove_piece(Square square) noexcept;

  /**
   * @brief Moves a piece from one square to another.
   *
   * The function will move the piece of any type/color from `from` to `to`.
   * If a piece already exists on `to`, it is removed (captured).
   * If no piece exists on `from`, silently returns.
   * If `from` and `to` are identical, silently returns.
   *
   * @param from Source square
   * @param to Destination square
   */
  void move_piece(Square from, Square to) noexcept;

  /**
   * @brief Returns a copy of the game state (side to move, castling rights, en passant square, clocks).
   */
  [[nodiscard]] BoardState get_state() const noexcept;

  /**
   * @brief Replaces the game state, updating the Zobrist hash accordingly.
   * @param state The new game state.
   */
  void set_state(BoardState state) noexcept;

  /**
   * @brief Returns the color of the side to move.
   */
  [[nodiscard]] Color get_side_to_move() const noexcept;

  /**
   * @brief Sets the side to move, updating the Zobrist hash accordingly.
   * @param us The color of the side to move.
   */
  void set_side_to_move(Color us) noexcept;

  /**
   * @brief Returns the current en passant target square, if any.
   *
   * @return Square where an en passant capture is possible, or squares::NO_SQUARE if there is none.
   *
   * Example:
   * @code
   * if (const Square sq = board.en_passant_square()) {
   *     std::cout << "En passant possible at " << sq.to_string() << "\n";
   * }
   * @endcode
   */
  [[nodiscard]] Square en_passant_square() const noexcept;

  /**
   * @brief Checks if the given side has kingside castling rights.
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return true if kingside castling rights is available, false otherwise
   */
  [[nodiscard]] bool has_kingside_castling_rights(Color side) const noexcept;

  /**
   * @brief Checks if the given side has queenside castling rights.
   * @param side The color corresponding to the side to move (Color::WHITE or Color::BLACK).
   * @return true if queenside castling rights is available, false otherwise
   */
  [[nodiscard]] bool has_queenside_castling_rights(Color side) const noexcept;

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

  /**
   * @brief Checks if neither side has enough material to deliver checkmate (FIDE dead position subset).
   *
   * Recognized cases: K vs K, K+B vs K, K+N vs K, K+B vs K+B with same-colored bishops, K+N vs K+N.
   */
  [[nodiscard]] bool has_insufficient_material() const noexcept;

  /**
   * @brief Returns the Zobrist hash of the position, maintained incrementally.
   */
  [[nodiscard]] zobrist::Hash get_zobrist_hash() const noexcept;

  /**
   * @brief Checks if two boards represent the same chess position.
   *
   * Compares piece placement, side to move, en passant square, and castling rights.
   * Ignores half-move clock and full-move number.
   * Since C++20, `a != b` is rewritten as `!(a == b)`: no operator!= needs to be written.
   *
   * @param other The board to compare against
   * @return true if positions are identical, false otherwise
   */
  [[nodiscard]] bool operator==(const Board& other) const noexcept;

  /**
   * @brief Retrieves Board's FEN.
   * @return FEN built from to the internal board representation.
   */
  [[nodiscard]] std::string get_fen() const;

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
  void print() const;

  friend std::ostream& operator<<(std::ostream& out, const Board& board);
};

inline Bitboard Board::get_pieces(Color side, Piece::Type type) const noexcept {
  return m_pieces[Piece(type, side).index()];
}

inline Bitboard Board::get_pieces(Color side) const noexcept { return m_side_occupancy[to_index(side)]; }

inline Piece Board::get_piece(Square square) const noexcept { return m_mailbox[square.flat_index()]; }

inline Bitboard Board::pawns(Color side) const noexcept { return get_pieces(side, Piece::PAWN); }

inline Bitboard Board::knights(Color side) const noexcept { return get_pieces(side, Piece::KNIGHT); }

inline Bitboard Board::bishops(Color side) const noexcept { return get_pieces(side, Piece::BISHOP); }

inline Bitboard Board::rooks(Color side) const noexcept { return get_pieces(side, Piece::ROOK); }

inline Bitboard Board::queens(Color side) const noexcept { return get_pieces(side, Piece::QUEEN); }

inline Bitboard Board::king(Color side) const noexcept { return get_pieces(side, Piece::KING); }

inline Square Board::king_square(Color us) const noexcept { return king(us).lsb(); }

inline Bitboard Board::white_pieces() const noexcept { return get_pieces(Color::WHITE); }

inline Bitboard Board::black_pieces() const noexcept { return get_pieces(Color::BLACK); }

inline Bitboard Board::friendly(Color side) const noexcept { return get_pieces(side); }

inline Bitboard Board::enemy(Color side) const noexcept { return get_pieces(opposite(side)); }

inline Bitboard Board::occupied() const noexcept { return white_pieces() | black_pieces(); }

inline Bitboard Board::unoccupied() const noexcept { return ~occupied(); }

inline std::size_t Board::pieces_count() const noexcept { return occupied().count(); }

inline BoardState Board::get_state() const noexcept { return m_state; }

inline void Board::set_state(BoardState state) noexcept {
  m_zobrist_hash.apply_state_change(m_state, state);
  m_state = state;
}

inline Color Board::get_side_to_move() const noexcept { return m_state.get_side_to_move(); }

inline void Board::set_side_to_move(Color us) noexcept {
  if (m_state.get_side_to_move() == us) {
    return;
  }
  m_state.set_side_to_move(us);
  m_zobrist_hash.toggle_side_to_move();
}

inline Square Board::en_passant_square() const noexcept { return m_state.get_en_passant_square(); }

inline bool Board::has_kingside_castling_rights(Color side) const noexcept {
  return m_state.has_castling_right((side == Color::WHITE) ? CastlingRight::WHITE_KINGSIDE
                                                           : CastlingRight::BLACK_KINGSIDE);
}

inline bool Board::has_queenside_castling_rights(Color side) const noexcept {
  return m_state.has_castling_right((side == Color::WHITE) ? CastlingRight::WHITE_QUEENSIDE
                                                           : CastlingRight::BLACK_QUEENSIDE);
}

inline zobrist::Hash Board::get_zobrist_hash() const noexcept { return m_zobrist_hash; }

}  // namespace bitbishop
