#include <bitbishop/board.hpp>
#include <bitbishop/constants.hpp>
#include <cassert>
#include <format>
#include <sstream>
#include <tuple>

namespace bitbishop {

Board::Board() : Board(std::string(STARTING_POSITION_FEN)) {}

Board::Board(const std::string& fen) {
  /*
   * https://en.wikipedia.org/wiki/Forsyth%E2%80%93Edwards_Notation
   * https://www.chess.com/terms/fen-chess
   *
   * FEN (Forsyth-Edwards Notation) has 6 fields separated by slashes and spaces:
   *
   * 1. Piece placement (ranks 8 → 1, separated by /).
   * 2. Side to move (w or b).
   * 3. Castling availability (KQkq or -).
   * 4. En passant target square (like e3 or -).
   * 5. Halfmove clock (for 50-move rule).
   * 6. Fullmove number (starts at 1).
   *
   * Example FEN for starting position: "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
   */
  std::istringstream iss(fen);
  std::string token;
  iss >> token;

  int index = BOARD_SIZE - BOARD_WIDTH;
  for (unsigned char character : token) {
    if (character == '/') {
      index -= 2 * BOARD_WIDTH;
      continue;
    }
    if (std::isdigit(character) != 0) {
      const int skip = character - '0';
      index += skip;
      continue;
    }
    const Square square(index);
    Piece piece(character);
    set_piece(square, piece);
    index++;
  }

  // Second token: side to move
  iss >> token;
  m_state.m_is_white_turn = (token == "w");

  // Third token: Castling Rights
  iss >> token;
  m_state.m_white_castle_kingside = token.contains('K');
  m_state.m_white_castle_queenside = token.contains('Q');
  m_state.m_black_castle_kingside = token.contains('k');
  m_state.m_black_castle_queenside = token.contains('q');

  // Fourth token: en passant
  iss >> token;
  if (token == "-") {
    m_state.m_en_passant_sq = std::nullopt;
  } else {
    m_state.m_en_passant_sq = Square(token);
  }

  // Fifth token: Halfmove clock
  iss >> m_state.m_halfmove_clock;

  // Sixth token: Fullmove number
  iss >> m_state.m_fullmove_number;

  m_zobrist_hash = zobrist::compute_hash(*this);
}

std::ostream& operator<<(std::ostream& out, const Board& board) noexcept {
  const std::string separator = "+---+---+---+---+---+---+---+---+\n";
  const std::string files = "  a   b   c   d   e   f   g   h  \n";

  out << "   " << files;
  out << "   " << separator;
  for (int rank = RANK_8_IND; rank >= RANK_1_IND; --rank) {
    out << " " << (rank + 1) << " |";
    for (int file = FILE_A_IND; file <= FILE_H_IND; ++file) {
      Square square(file, rank);
      std::optional<Piece> opt_p = board.get_piece(square);

      const char piece_char = opt_p ? opt_p->to_char() : ' ';
      out << " " << piece_char << " |";
    }

    out << " " << (rank + 1) << "\n";
    out << "   " << separator;
  }
  out << "   " << files;
  return out;
}

Bitboard Board::side_pieces(Color side) const noexcept {
  Bitboard bitboard;
  for (const Bitboard& pieces : m_pieces[to_index(side)]) {
    bitboard |= pieces;
  }
  return bitboard;
}

Bitboard Board::white_pieces() const noexcept { return side_pieces(Color::WHITE); }

Bitboard Board::black_pieces() const noexcept { return side_pieces(Color::BLACK); }

Bitboard Board::occupied() const noexcept { return white_pieces() | black_pieces(); }

std::optional<Piece> Board::get_piece(Square square) const noexcept {
  for (Color color : ALL_COLORS) {
    for (Piece::Type type : Piece::ALL_TYPES) {
      if (piece_bitboard(color, type).test(square)) {
        return Piece(type, color);
      }
    }
  }
  return std::nullopt;
}

void Board::move_piece(Square from, Square to) noexcept {
  if (from == to) {
    return;
  }

  const std::optional<Piece> moving_piece = get_piece(from);
  if (!moving_piece) {
    return;
  }

  remove_piece(from);
  set_piece(to, *moving_piece);  // set_piece() removes any piece standing on `to` (capture)
}

void Board::set_piece(Square square, Piece piece) noexcept {
  // Remove any existing piece if existent
  remove_piece(square);

  piece_bitboard(piece.color(), piece.type()).set(square);
  zobrist::mutate_piece(square, piece, m_zobrist_hash);
}

void Board::remove_piece(Square square) noexcept {
  if (const std::optional<Piece> existing_piece = get_piece(square)) {
    piece_bitboard(existing_piece->color(), existing_piece->type()).clear(square);
    zobrist::mutate_piece(square, *existing_piece, m_zobrist_hash);
  }
}

void Board::print() const noexcept { std::cout << *this; }

bool Board::can_castle_kingside(Color side) const noexcept {
  if (!this->has_kingside_castling_rights(side)) {
    return false;
  }

  Square king_sq = (side == Color::WHITE) ? squares::E1 : squares::E8;
  Square rook_sq = (side == Color::WHITE) ? squares::H1 : squares::H8;
  Square f_sq = (side == Color::WHITE) ? squares::F1 : squares::F8;
  Square g_sq = (side == Color::WHITE) ? squares::G1 : squares::G8;

  // Check if king is on the starting square
  if (!this->king(side).test(king_sq)) {
    return false;
  }

  // Check if rook is on the starting square
  if (!this->rooks(side).test(rook_sq)) {
    return false;
  }

  // Check if squares between king and rook are empty
  const Bitboard occupied = this->occupied();
  return !occupied.test(f_sq) && !occupied.test(g_sq);
}

bool Board::can_castle_queenside(Color side) const noexcept {
  if (!this->has_queenside_castling_rights(side)) {
    return false;
  }

  Square king_sq = (side == Color::WHITE) ? squares::E1 : squares::E8;
  Square rook_sq = (side == Color::WHITE) ? squares::A1 : squares::A8;
  Square b_sq = (side == Color::WHITE) ? squares::B1 : squares::B8;
  Square c_sq = (side == Color::WHITE) ? squares::C1 : squares::C8;
  Square d_sq = (side == Color::WHITE) ? squares::D1 : squares::D8;

  // Check that the king is on the starting square
  if (!this->king(side).test(king_sq)) {
    return false;
  }

  // Check if the rook is on the starting square
  if (!this->rooks(side).test(rook_sq)) {
    return false;
  }

  // Check if the squares between king and rook are empty
  const Bitboard occupied = this->occupied();
  return !occupied.test(b_sq) && !occupied.test(c_sq) && !occupied.test(d_sq);
}

bool Board::has_insufficient_material() const noexcept {
  // A valid board must always have exactly one king per side.
  // If this assertion fails, there is a bug upstream.
  assert(king(Color::WHITE).count() == 1 && king(Color::BLACK).count() == 1);

  const std::size_t nb_pieces = pieces_count();

  // K vs K
  if (nb_pieces == 2) {
    return true;
  }

  if (nb_pieces == 3) {
    // K + B vs K  or  K + N vs K
    const bool white_has_sole_minor = (bishops(Color::WHITE).count() + knights(Color::WHITE).count()) == 1;
    const bool black_has_sole_minor = (bishops(Color::BLACK).count() + knights(Color::BLACK).count()) == 1;
    return white_has_sole_minor || black_has_sole_minor;
  }

  if (nb_pieces == 4) {
    const bool have_one_bishop_each = bishops(Color::WHITE).count() == 1 && bishops(Color::BLACK).count() == 1;
    const bool have_one_knight_each = knights(Color::WHITE).count() == 1 && knights(Color::BLACK).count() == 1;

    // K + B vs K + B: insufficient only if bishops share the same square color
    if (have_one_bishop_each) {
      return bishops(Color::WHITE).lsb()->same_color(*bishops(Color::BLACK).lsb());
    }

    // K + N vs K + N: not theoretically impossible to force mate but
    // not recognized as sufficient material by FIDE - treated as a draw in practice.
    if (have_one_knight_each) {
      return true;
    }
  }

  return false;
}

std::string Board::get_fen() const noexcept {
  std::string fen;
  fen.reserve(FEN_NOTATION_MAX_CHAR_COUNT);

  // Board position
  for (int rank = RANK_8_IND; rank >= RANK_1_IND; --rank) {
    std::size_t empty = 0;

    for (int file = FILE_A_IND; file <= FILE_H_IND; ++file) {
      const auto opt_p = get_piece(Square(file, rank));
      if (opt_p) {
        if (empty > 0) {
          fen += std::to_string(empty);
          empty = 0;
        }
        fen += opt_p->to_char();
      } else {
        ++empty;
      }
    }
    if (empty > 0) {
      fen += std::to_string(empty);
    }
    if (rank != RANK_1_IND) {
      fen += '/';
    }
  }
  fen += ' ';

  // Side to move
  fen += (m_state.m_is_white_turn ? "w" : "b");
  fen += ' ';

  // Castling availability
  bool has_castling = false;
  // clang-format off
  if (m_state.m_white_castle_kingside)  { fen += 'K'; has_castling = true; }
  if (m_state.m_white_castle_queenside) { fen += 'Q'; has_castling = true; }
  if (m_state.m_black_castle_kingside)  { fen += 'k'; has_castling = true; }
  if (m_state.m_black_castle_queenside) { fen += 'q'; has_castling = true; }
  if (!has_castling) { fen += '-'; }
  // clang-format on
  fen += ' ';

  // En passant target
  fen += (m_state.m_en_passant_sq ? m_state.m_en_passant_sq->to_string() : "-");
  fen += ' ';

  // Halfmove clock
  fen += std::to_string(m_state.m_halfmove_clock);
  fen += ' ';

  // Fullmove number
  fen += std::to_string(m_state.m_fullmove_number);

  return fen;
}

bool Board::operator==(const Board& other) const noexcept {
  if (this == &other) {
    return true;
  }

  // Zobrist key is a fast, deterministic fingerprint of the position identity
  // fields we compare below (piece placement + side/castling/en-passant file).
  // If keys differ, boards cannot be equal.
  if (m_zobrist_hash != other.m_zobrist_hash) {
    return false;
  }

  // Equal keys: the fields can still differ, on a key collision or for en passant squares of the same file.
  // Do not compare half-move clock and full-move number
  // This is not relevant for position identity and we don't care about game history equality
  const auto identity = [](const Board& board) {
    return std::tie(board.m_pieces, board.m_state.m_is_white_turn, board.m_state.m_en_passant_sq,
                    board.m_state.m_white_castle_kingside, board.m_state.m_white_castle_queenside,
                    board.m_state.m_black_castle_kingside, board.m_state.m_black_castle_queenside);
  };
  return identity(*this) == identity(other);
}

}  // namespace bitbishop