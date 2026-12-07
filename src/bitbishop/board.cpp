#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cassert>
#include <cctype>
#include <cstddef>
#include <format>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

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
  for (const char character : token) {
    if (character == '/') {
      index -= 2 * BOARD_WIDTH;
      continue;
    }
    // std::isdigit() takes the character as an unsigned char: a negative char would be undefined behavior
    if (std::isdigit(static_cast<unsigned char>(character)) != 0) {
      const int skip = character - '0';
      index += skip;
      continue;
    }
    set_piece(Square(index), Piece(character));
    index++;
  }

  // Second token: side to move
  iss >> token;
  m_state.set_side_to_move(token == "w" ? Color::WHITE : Color::BLACK);

  // Third token: Castling Rights
  iss >> token;
  m_state.set_castling_right(CastlingRight::WHITE_KINGSIDE, token.contains('K'));
  m_state.set_castling_right(CastlingRight::WHITE_QUEENSIDE, token.contains('Q'));
  m_state.set_castling_right(CastlingRight::BLACK_KINGSIDE, token.contains('k'));
  m_state.set_castling_right(CastlingRight::BLACK_QUEENSIDE, token.contains('q'));

  // Fourth token: en passant
  iss >> token;
  m_state.set_en_passant_square(token == "-" ? squares::NO_SQUARE : Square(token));

  // Fifth and sixth tokens: halfmove clock and fullmove number, kept at their default when the FEN omits them. Each is
  // stored on a few bits (see BoardState), so a value out of their range is refused.
  int halfmove_clock = m_state.get_halfmove_clock();
  int fullmove_number = m_state.get_fullmove_number();
  iss >> halfmove_clock >> fullmove_number;
  if (halfmove_clock < 0 || halfmove_clock > BoardState::MAX_HALFMOVE_CLOCK) {
    throw std::invalid_argument(std::format("Invalid FEN '{}', the halfmove clock must stay in range [0, {}]", fen,
                                            BoardState::MAX_HALFMOVE_CLOCK));
  }
  if (fullmove_number < 0 || fullmove_number > BoardState::MAX_FULLMOVE_NUMBER) {
    throw std::invalid_argument(std::format("Invalid FEN '{}', the fullmove number must stay in range [0, {}]", fen,
                                            BoardState::MAX_FULLMOVE_NUMBER));
  }
  m_state.set_halfmove_clock(halfmove_clock);
  m_state.set_fullmove_number(fullmove_number);

  // Only the pieces were hashed incrementally; the state fields were written directly, so the full hash is recomputed.
  m_zobrist_hash = zobrist::Hash::compute(*this);
}

Board Board::StartingPosition() { return Board(std::string(STARTING_POSITION_FEN)); }

Board Board::Empty() { return Board("8/8/8/8/8/8/8/8 b - - 0 1"); }

void Board::set_piece(Square square, Piece piece) noexcept {
  remove_piece(square);

  m_pieces[to_index(piece.color())][to_index(piece.type())].set(square);
  m_side_occupancy[to_index(piece.color())].set(square);
  m_mailbox[square.flat_index()] = piece;
  m_zobrist_hash.toggle_piece(square, piece);
}

void Board::remove_piece(Square square) noexcept {
  const Piece piece = get_piece(square);
  if (!piece) {
    return;
  }

  m_pieces[to_index(piece.color())][to_index(piece.type())].clear(square);
  m_side_occupancy[to_index(piece.color())].clear(square);
  m_mailbox[square.flat_index()] = pieces::NO_PIECE;
  m_zobrist_hash.toggle_piece(square, piece);
}

void Board::move_piece(Square from, Square to) noexcept {
  if (from == to) {
    return;
  }

  const Piece moving_piece = get_piece(from);
  if (!moving_piece) {
    return;
  }

  remove_piece(from);
  set_piece(to, moving_piece);
}

bool Board::can_castle_kingside(Color side) const noexcept {
  if (!this->has_kingside_castling_rights(side)) {
    return false;
  }

  const Square king_sq = (side == Color::WHITE) ? squares::E1 : squares::E8;
  const Square rook_sq = (side == Color::WHITE) ? squares::H1 : squares::H8;
  const Square f_sq = (side == Color::WHITE) ? squares::F1 : squares::F8;
  const Square g_sq = (side == Color::WHITE) ? squares::G1 : squares::G8;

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

  const Square king_sq = (side == Color::WHITE) ? squares::E1 : squares::E8;
  const Square rook_sq = (side == Color::WHITE) ? squares::A1 : squares::A8;
  const Square b_sq = (side == Color::WHITE) ? squares::B1 : squares::B8;
  const Square c_sq = (side == Color::WHITE) ? squares::C1 : squares::C8;
  const Square d_sq = (side == Color::WHITE) ? squares::D1 : squares::D8;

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
      return bishops(Color::WHITE).lsb().same_color(bishops(Color::BLACK).lsb());
    }

    // K + N vs K + N: not theoretically impossible to force mate but
    // not recognized as sufficient material by FIDE - treated as a draw in practice.
    if (have_one_knight_each) {
      return true;
    }
  }

  return false;
}

bool Board::operator==(const Board& other) const noexcept {
  if (this == &other) {
    return true;
  }

  // Zobrist hash is a fast, deterministic fingerprint of the position identity
  // fields we compare below (piece placement + side/castling/en-passant file).
  // If hashes differ, boards cannot be equal.
  if (m_zobrist_hash != other.m_zobrist_hash) {
    return false;
  }

  // Equal hashes: the fields can still differ, on a hash collision or for en passant squares of the same file.
  // Only the piece bitboards are compared: the mailbox and the side occupancy are caches derived from them.
  // Do not compare half-move clock and full-move number
  // This is not relevant for position identity and we don't care about game history equality
  return m_pieces == other.m_pieces && m_state.is_same_position(other.m_state);
}

std::string Board::get_fen() const {
  std::string fen;
  fen.reserve(FEN_NOTATION_MAX_CHAR_COUNT);

  // Board position
  for (int rank = RANK_8_IND; rank >= RANK_1_IND; --rank) {
    std::size_t empty = 0;

    for (int file = FILE_A_IND; file <= FILE_H_IND; ++file) {
      const Piece piece = get_piece(Square(file, rank));
      if (piece) {
        if (empty > 0) {
          fen += std::to_string(empty);
          empty = 0;
        }
        fen += piece.to_char();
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
  fen += (m_state.is_white_to_move() ? "w" : "b");
  fen += ' ';

  // Castling availability
  bool has_castling = false;
  // clang-format off
  if (m_state.has_castling_right(CastlingRight::WHITE_KINGSIDE))  { fen += 'K'; has_castling = true; }
  if (m_state.has_castling_right(CastlingRight::WHITE_QUEENSIDE)) { fen += 'Q'; has_castling = true; }
  if (m_state.has_castling_right(CastlingRight::BLACK_KINGSIDE))  { fen += 'k'; has_castling = true; }
  if (m_state.has_castling_right(CastlingRight::BLACK_QUEENSIDE)) { fen += 'q'; has_castling = true; }
  if (!has_castling) { fen += '-'; }
  // clang-format on
  fen += ' ';

  // En passant target
  const Square epsq = m_state.get_en_passant_square();
  fen += (epsq ? epsq.to_string() : "-");
  fen += ' ';

  // Halfmove clock
  fen += std::to_string(m_state.get_halfmove_clock());
  fen += ' ';

  // Fullmove number
  fen += std::to_string(m_state.get_fullmove_number());

  return fen;
}

void Board::print() const { std::cout << *this; }

std::ostream& operator<<(std::ostream& out, const Board& board) {
  const std::string separator = "+---+---+---+---+---+---+---+---+\n";
  const std::string files = "  a   b   c   d   e   f   g   h  \n";

  out << "   " << files;
  out << "   " << separator;
  for (int rank = RANK_8_IND; rank >= RANK_1_IND; --rank) {
    out << " " << (rank + 1) << " |";
    for (int file = FILE_A_IND; file <= FILE_H_IND; ++file) {
      const Piece piece = board.get_piece(Square(file, rank));

      const char piece_char = piece ? piece.to_char() : ' ';
      out << " " << piece_char << " |";
    }

    out << " " << (rank + 1) << "\n";
    out << "   " << separator;
  }
  out << "   " << files;
  return out;
}

}  // namespace bitbishop
