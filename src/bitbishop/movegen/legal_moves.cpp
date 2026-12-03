#include <bitbishop/attacks/checkers.hpp>
#include <bitbishop/attacks/generate_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/bishop_moves.hpp>
#include <bitbishop/movegen/castling_moves.hpp>
#include <bitbishop/movegen/check_mask.hpp>
#include <bitbishop/movegen/king_moves.hpp>
#include <bitbishop/movegen/knight_moves.hpp>
#include <bitbishop/movegen/legal_moves.hpp>
#include <bitbishop/movegen/pawn_moves.hpp>
#include <bitbishop/movegen/pins.hpp>
#include <bitbishop/movegen/queen_moves.hpp>
#include <bitbishop/movegen/rook_moves.hpp>
#include <bitbishop/square.hpp>
#include <stdexcept>

namespace bitbishop::movegen {

void generate_legal_moves_with_scope(MoveList& moves, const Board& board, Scope scope) {
  const bool captures_only = scope == Scope::CapturesOnly;

  const Color us = board.get_side_to_move();
  const Color them = opposite(us);

  const Square king_sq = board.king_square(us);
  if (!king_sq) {
    throw std::invalid_argument("Cannot generate legal moves: the side to move has no king");
  }

  const Bitboard checkers = attacks::compute_checkers(board, king_sq, them);
  const Bitboard check_mask = compute_check_mask(king_sq, checkers, board);
  const PinResult pins = compute_pins(king_sq, board, us);
  const Bitboard enemy_attacks = attacks::generate_attacks(board, them);
  const Bitboard allowed_targets = captures_only ? board.enemy(us) : Bitboard::Ones();

  generate_king_legal_moves(moves, board, us, king_sq, enemy_attacks, allowed_targets);

  if (!captures_only) {
    generate_castling_moves(moves, board, us, checkers, enemy_attacks);
  }

  // In double check, only the king can move.
  if (checkers.count() > 1) {
    return;
  }

  generate_knight_legal_moves(moves, board, us, check_mask, pins, allowed_targets);
  generate_bishop_legal_moves(moves, board, us, check_mask, pins, allowed_targets);
  generate_rook_legal_moves(moves, board, us, check_mask, pins, allowed_targets);
  generate_queen_legal_moves(moves, board, us, check_mask, pins, allowed_targets);
  generate_pawn_legal_moves(moves, board, us, king_sq, check_mask, pins, captures_only);
}

void generate_legal_moves(MoveList& moves, const Board& board) {
  generate_legal_moves_with_scope(moves, board, Scope::AllMoves);
}

void generate_legal_capture_moves(MoveList& moves, const Board& board) {
  generate_legal_moves_with_scope(moves, board, Scope::CapturesOnly);
}

}  // namespace bitbishop::movegen
