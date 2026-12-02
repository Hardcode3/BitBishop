#pragma once

#include <array>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <bitbishop/zobrist.hpp>
#include <cstddef>
#include <optional>
#include <ostream>
#include <string>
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

  /// Two states are equal when all their fields are equal (operator!= is generated from it).
  [[nodiscard]] bool operator==(const BoardState& other) const noexcept = default;
};

/**
 * @class Board
 * @brief Represents a complete chess position.
 *
 * Piece placement is stored in three representations, each one answering a different query in constant time:
 * - one Bitboard per color and piece type (the reference representation, used by move generation);
 * - a mailbox, giving the piece standing on each square (cache for get_piece());
 * - one occupancy Bitboard per color (cache for friendly(), enemy() and occupied()).
 *
 * The three representations and the Zobrist hash are only modified together, by the two private primitives
 * add_piece_unchecked() and remove_piece_unchecked(): every public edit (set_piece(), remove_piece(),
 * move_piece()) goes through them, so the caches can never drift from the piece bitboards.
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
  /// Piece bitboards, indexed by color (to_index()) then by piece type (Piece::Type)
  std::array<std::array<Bitboard, Piece::TYPE_COUNT>, COLOR_COUNT> m_pieces{};

  /// Cache: piece standing on each square, indexed by Square::flat_index()
  std::array<std::optional<Piece>, BOARD_SIZE> m_mailbox{};

  /// Cache: all the pieces of a color, indexed by color (to_index())
  std::array<Bitboard, COLOR_COUNT> m_side_occupancy{};

  // Game state
  BoardState m_state;
  zobrist::Key m_zobrist_hash = zobrist::NULL_HASH;

  /**
   * @brief Adds a piece on an empty square.
   *
   * Updates the piece bitboards, both caches and the Zobrist hash.
   * Precondition checked in debug builds only.
   *
   * @pre `square` is empty.
   * @param square The square where the piece is added.
   * @param piece The piece to add.
   */
  void place_piece(Square square, Piece piece) noexcept;

  /**
   * @brief Removes a piece known to stand on a square.
   *
   * Updates the piece bitboards, both caches and the Zobrist hash.
   * Precondition checked in debug builds only.
   *
   * @pre `piece` stands on `square`.
   * @param square The square to clear.
   * @param piece The piece standing on `square`.
   */
  void lift_piece(Square square, Piece piece) noexcept;

 public:
  /**
   * @brief Constructs a board set to the standard chess starting position.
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

  /**
   * @brief Returns a board set to the standard chess starting position.
   */
  [[nodiscard]] static Board StartingPosition() noexcept;

  /**
   * @brief Returns a board without any piece, Black to move.
   */
  [[nodiscard]] static Board Empty() noexcept;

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
   * @return Piece located on `square`, or std::nullopt if no piece lies on that square.
   */
  [[nodiscard]] std::optional<Piece> get_piece(Square square) const noexcept;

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
   * or incomplete board setups, the king may be missing. To handle this safely,
   * the result is returned as a std::optional.
   *
   * @param us Color of the king
   * @return std::optional<Square> containing the king's square if present, std::nullopt otherwise
   */
  [[nodiscard]] std::optional<Square> king_square(Color us) const noexcept;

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
   * @param square The square where the piece will be placed.
   * @param piece The piece type (including color).
   */
  void set_piece(Square square, Piece piece) noexcept;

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
  [[nodiscard]] std::optional<Square> en_passant_square() const noexcept;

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
  [[nodiscard]] zobrist::Key get_zobrist_hash() const noexcept;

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
  [[nodiscard]] std::string get_fen() const noexcept;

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

  friend std::ostream& operator<<(std::ostream& out, const Board& board) noexcept;
};

inline Bitboard Board::get_pieces(Color side, Piece::Type type) const noexcept {
  return m_pieces[to_index(side)][type];
}

inline Bitboard Board::get_pieces(Color side) const noexcept { return m_side_occupancy[to_index(side)]; }

inline std::optional<Piece> Board::get_piece(Square square) const noexcept { return m_mailbox[square.flat_index()]; }

inline Bitboard Board::pawns(Color side) const noexcept { return get_pieces(side, Piece::PAWN); }

inline Bitboard Board::knights(Color side) const noexcept { return get_pieces(side, Piece::KNIGHT); }

inline Bitboard Board::bishops(Color side) const noexcept { return get_pieces(side, Piece::BISHOP); }

inline Bitboard Board::rooks(Color side) const noexcept { return get_pieces(side, Piece::ROOK); }

inline Bitboard Board::queens(Color side) const noexcept { return get_pieces(side, Piece::QUEEN); }

inline Bitboard Board::king(Color side) const noexcept { return get_pieces(side, Piece::KING); }

inline std::optional<Square> Board::king_square(Color us) const noexcept { return king(us).lsb(); }

inline Bitboard Board::white_pieces() const noexcept { return get_pieces(Color::WHITE); }

inline Bitboard Board::black_pieces() const noexcept { return get_pieces(Color::BLACK); }

inline Bitboard Board::friendly(Color side) const noexcept { return get_pieces(side); }

inline Bitboard Board::enemy(Color side) const noexcept { return get_pieces(opposite(side)); }

inline Bitboard Board::occupied() const noexcept { return white_pieces() | black_pieces(); }

inline Bitboard Board::unoccupied() const noexcept { return ~occupied(); }

inline std::size_t Board::pieces_count() const noexcept { return occupied().count(); }

inline BoardState Board::get_state() const noexcept { return m_state; }

inline void Board::set_state(BoardState state) noexcept {
  zobrist::mutate_board_state_diff(m_state, state, m_zobrist_hash);
  m_state = state;
}

inline Color Board::get_side_to_move() const noexcept { return m_state.m_is_white_turn ? Color::WHITE : Color::BLACK; }

inline void Board::set_side_to_move(Color us) noexcept {
  const bool next_is_white_turn = (us == Color::WHITE);
  if (m_state.m_is_white_turn == next_is_white_turn) {
    return;
  }
  m_state.m_is_white_turn = next_is_white_turn;
  zobrist::mutate_side_to_move(m_zobrist_hash);
}

inline std::optional<Square> Board::en_passant_square() const noexcept { return m_state.m_en_passant_sq; }

inline bool Board::has_kingside_castling_rights(Color side) const noexcept {
  return (side == Color::WHITE) ? m_state.m_white_castle_kingside : m_state.m_black_castle_kingside;
}

inline bool Board::has_queenside_castling_rights(Color side) const noexcept {
  return (side == Color::WHITE) ? m_state.m_white_castle_queenside : m_state.m_black_castle_queenside;
}

inline zobrist::Key Board::get_zobrist_hash() const noexcept { return m_zobrist_hash; }

}  // namespace bitbishop
