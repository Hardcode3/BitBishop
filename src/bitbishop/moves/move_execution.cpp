#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/moves/move_execution.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cassert>
#include <utility>

namespace bitbishop::moves {

namespace {

/**
 * @brief Removes the castling rights tied to a square: its king or rook home square.
 *
 * A right is lost for good as soon as its king or rook leaves its home square, or is captured there. Called with both
 * squares of every move, this covers king moves, rook moves and rook captures: while a right holds, its king and rook
 * stand on their home squares, so any move leaving or entering one of them moves or captures that piece.
 */
void revoke_castling_rights(BoardState& state, Square sq) noexcept {
  using squares::A1, squares::E1, squares::H1, squares::A8, squares::E8, squares::H8;

  if (sq == E1 || sq == H1) {
    state.m_white_castle_kingside = false;
  }
  if (sq == E1 || sq == A1) {
    state.m_white_castle_queenside = false;
  }
  if (sq == E8 || sq == H8) {
    state.m_black_castle_kingside = false;
  }
  if (sq == E8 || sq == A8) {
    state.m_black_castle_queenside = false;
  }
}

/**
 * @brief Game state after a move.
 * @param before Game state before the move
 * @param move Move played
 * @param moving Piece that moves
 * @param captured Piece the move captures, or NO_PIECE
 */
BoardState state_after(const BoardState& before, const Move& move, Piece moving, Piece captured) {
  BoardState after = before;

  after.m_is_white_turn = !before.m_is_white_turn;

  // FEN fullmove number: starts at 1 and is incremented after Black's move
  if (!before.m_is_white_turn) {
    ++after.m_fullmove_number;
  }

  // 50-move rule: a pawn move or a capture resets the clock
  after.m_halfmove_clock = (moving.is_pawn() || captured) ? 0 : before.m_halfmove_clock + 1;

  // A double pawn push opens the square it crosses to en passant, for the next move only. On the file of the pawn,
  // that square is halfway between the two squares of the move.
  after.m_en_passant_sq = move.is_double_pawn_push()
                              ? Square((move.from().flat_index() + move.to().flat_index()) / 2, std::in_place)
                              : squares::NO_SQUARE;

  revoke_castling_rights(after, move.from());
  revoke_castling_rights(after, move.to());

  return after;
}

/**
 * @brief Square of the piece a move captures, if any: its destination, or for an en passant capture the square of the
 * pawn taken, beside the moving pawn (on the file it moves to, on the rank it leaves).
 */
Square captured_square(const Move& move) noexcept {
  if (!move.is_en_passant()) {
    return move.to();
  }
  return Square((move.from().rank() * BOARD_WIDTH) + move.to().file(), std::in_place);
}

/// Squares a castling rook leaves and lands on
struct RookMove {
  Square from;
  Square to;
};

/**
 * @brief Move of the rook of a castling move, found from the destination of the king: kingside the king lands on the
 * G file and the rook goes from H to F, queenside the king lands on the C file and the rook goes from A to D.
 * @pre move.is_castling()
 */
RookMove castling_rook_move(const Move& move) noexcept {
  const int king_to = move.to().flat_index();
  if (move.flag() == Move::Flag::KING_CASTLE) {
    return {.from = Square(king_to + 1, std::in_place), .to = Square(king_to - 1, std::in_place)};
  }
  return {.from = Square(king_to - 2, std::in_place), .to = Square(king_to + 1, std::in_place)};
}

}  // namespace

MoveExecution::MoveExecution(const Board& board, const Move& move)
    : move(move),
      moving(board.get_piece(move.from())),
      captured(board.get_piece(captured_square(move))),
      prev_state(board.get_state()),
      next_state(state_after(prev_state, move, moving, captured)) {
  assert(moving.is_valid());
}

Piece MoveExecution::placed() const noexcept {
  return move.is_promotion() ? Piece(move.promotion_type(), moving.color()) : moving;
}

void MoveExecution::apply(Board& board) const noexcept {
  // Fails when the board is not in the position the execution was built from (e.g. the move is applied twice)
  assert(board.get_state() == prev_state && board.get_piece(move.from()) == moving);

  board.remove_piece(move.from());
  if (captured) {
    board.remove_piece(captured_square(move));
  }
  board.set_piece(move.to(), placed());
  if (move.is_castling()) {
    const RookMove rook = castling_rook_move(move);
    board.move_piece(rook.from, rook.to);
  }
  board.set_state(next_state);
}

void MoveExecution::revert(Board& board) const noexcept {
  // Fails when the board is not in the position apply() left it in (e.g. the move is reverted twice)
  assert(board.get_state() == next_state && board.get_piece(move.to()) == placed());

  // The exact mirror of apply(): the same steps, undone in reverse order
  board.set_state(prev_state);
  if (move.is_castling()) {
    const RookMove rook = castling_rook_move(move);
    board.move_piece(rook.to, rook.from);
  }
  board.remove_piece(move.to());
  if (captured) {
    board.set_piece(captured_square(move), captured);
  }
  board.set_piece(move.from(), moving);
}

}  // namespace bitbishop::moves
