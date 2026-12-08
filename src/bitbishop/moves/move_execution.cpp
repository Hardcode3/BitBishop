#include <algorithm>
#include <array>
#include <bitbishop/board.hpp>
#include <bitbishop/board_state.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/moves/move_execution.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cassert>
#include <cstdint>
#include <utility>

namespace bitbishop::moves {

namespace {

/**
 * @brief Castling rights kept by a move that leaves or enters each square, as masks of CastlingRight bits.
 *
 * A right is lost for good as soon as its king or rook leaves its home square, or is captured there. Applied with both
 * squares of every move, this covers king moves, rook moves and rook captures: while a right holds, its king and rook
 * stand on their home squares, so any move leaving or entering one of them moves or captures that piece. Every other
 * square keeps all the rights.
 */
CX_INLINE std::array<std::uint8_t, BOARD_SIZE> CASTLING_RIGHTS_KEPT = [] CX_EXEC noexcept {
  const unsigned all = to_mask(CastlingRight::WHITE_KINGSIDE) | to_mask(CastlingRight::WHITE_QUEENSIDE) |
                       to_mask(CastlingRight::BLACK_KINGSIDE) | to_mask(CastlingRight::BLACK_QUEENSIDE);

  std::array<std::uint8_t, BOARD_SIZE> kept{};
  for (std::uint8_t& rights : kept) {  // std::array::fill() is not noexcept
    rights = static_cast<std::uint8_t>(all);
  }
  const auto lose = [&](Square square, unsigned rights)
                        CX_EXEC noexcept { kept[square.flat_index()] = static_cast<std::uint8_t>(all & ~rights); };
  lose(squares::E1, to_mask(CastlingRight::WHITE_KINGSIDE) | to_mask(CastlingRight::WHITE_QUEENSIDE));
  lose(squares::H1, to_mask(CastlingRight::WHITE_KINGSIDE));
  lose(squares::A1, to_mask(CastlingRight::WHITE_QUEENSIDE));
  lose(squares::E8, to_mask(CastlingRight::BLACK_KINGSIDE) | to_mask(CastlingRight::BLACK_QUEENSIDE));
  lose(squares::H8, to_mask(CastlingRight::BLACK_KINGSIDE));
  lose(squares::A8, to_mask(CastlingRight::BLACK_QUEENSIDE));
  return kept;
}();

/**
 * @brief Game state after a move.
 * @param before Game state before the move
 * @param move Move played
 * @param moving Piece that moves
 * @param captured Piece the move captures, or NO_PIECE
 */
BoardState state_after(const BoardState& before, const Move& move, Piece moving, Piece captured) {
  BoardState after = before;

  after.toggle_side_to_move();

  // FEN fullmove number: starts at 1 and is incremented after Black's move. Both counters stop at their largest value
  // rather than overflow their bits: a game never gets there, but a FEN may start close to it.
  if (!before.is_white_to_move()) {
    after.set_fullmove_number(std::min(before.get_fullmove_number() + 1, BoardState::MAX_FULLMOVE_NUMBER));
  }

  // 50-move rule: a pawn move or a capture resets the clock
  after.set_halfmove_clock(
      (moving.is_pawn() || captured) ? 0 : std::min(before.get_halfmove_clock() + 1, BoardState::MAX_HALFMOVE_CLOCK));

  // A double pawn push opens the square it crosses to en passant, for the next move only. On the file of the pawn,
  // that square is halfway between the two squares of the move.
  after.set_en_passant_square(move.is_double_pawn_push()
                                  ? Square((move.from().flat_index() + move.to().flat_index()) / 2, std::in_place)
                                  : squares::NO_SQUARE);

  after.keep_castling_rights(CASTLING_RIGHTS_KEPT[move.from().flat_index()] &
                             CASTLING_RIGHTS_KEPT[move.to().flat_index()]);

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

  // Each piece is placed on a square left empty: the destination of a capture is cleared first, and the castling
  // rook lands next to the king, on a square castling requires empty
  board.remove_piece(move.from());
  if (captured) {
    board.remove_piece(captured_square(move));
  }
  board.add_piece(move.to(), placed());
  if (move.is_castling()) {
    const RookMove rook = castling_rook_move(move);
    board.remove_piece(rook.from);
    board.add_piece(rook.to, Piece(Piece::ROOK, moving.color()));
  }
  board.set_state(next_state);
}

void MoveExecution::revert(Board& board) const noexcept {
  // Fails when the board is not in the position apply() left it in (e.g. the move is reverted twice)
  assert(board.get_state() == next_state && board.get_piece(move.to()) == placed());

  // The exact mirror of apply(): the same steps, undone in reverse order. Each piece goes back to a square apply()
  // emptied.
  board.set_state(prev_state);
  if (move.is_castling()) {
    const RookMove rook = castling_rook_move(move);
    board.remove_piece(rook.to);
    board.add_piece(rook.from, Piece(Piece::ROOK, moving.color()));
  }
  board.remove_piece(move.to());
  if (captured) {
    board.add_piece(captured_square(move), captured);
  }
  board.add_piece(move.from(), moving);
}

}  // namespace bitbishop::moves
