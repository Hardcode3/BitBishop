#include <bitbishop/attacks/bishop_attacks.hpp>
#include <bitbishop/attacks/rook_attacks.hpp>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/board.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/lookups/knight_attacks.hpp>
#include <bitbishop/lookups/pawn_attacks.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/movegen/pawn_moves.hpp>
#include <bitbishop/movegen/pins.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>

namespace bitbishop::movegen {

void add_pawn_promotions(MoveList& moves, Square from, Square to, bool is_capture) {
  for (const Piece::Type type : PROMOTION_TYPES) {
    moves.emplace_back(Move::make_promotion(from, to, type, is_capture));
  }
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): masks with distinct roles, a swap fails the perft tests
void generate_pawn_single_push(MoveList& moves, Square from, Color us, const Bitboard& occupied,
                               const Bitboard& check_mask, const Bitboard& pin_mask) {
  const auto& single_push = lookups::PAWN_SINGLE_PUSH[to_index(us)];

  Bitboard bb = single_push[from.flat_index()];
  bb &= ~occupied;
  bb &= check_mask;
  bb &= pin_mask;

  if (bb) {
    const Square to = bb.pop_lsb();
    if (is_promotion_rank(to, us)) {
      add_pawn_promotions(moves, from, to, false);
    } else {
      moves.emplace_back(Move::make(from, to));
    }
  }
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters): masks with distinct roles, a swap fails the perft tests
void generate_pawn_double_push(MoveList& moves, Square from, Color us, const Bitboard& occupied,
                               const Bitboard& check_mask, const Bitboard& pin_mask) {
  const auto& single_push = lookups::PAWN_SINGLE_PUSH[to_index(us)];
  const auto& double_push = lookups::PAWN_DOUBLE_PUSH[to_index(us)];

  if (!is_pawn_starting_rank(from, us)) {
    return;
  }

  Bitboard bb = double_push[from.flat_index()];
  bb &= ~occupied;
  bb &= check_mask;
  bb &= pin_mask;

  const Bitboard single_bb = single_push[from.flat_index()] & occupied;
  if (single_bb.empty() && bb) {
    const Square to = bb.pop_lsb();
    moves.emplace_back(Move::make_double_pawn_push(from, to));
  }
}

void generate_pawn_captures(MoveList& moves, Square from, Color us, const Bitboard& enemy, const Bitboard& check_mask,
                            const Bitboard& pin_mask) {
  const auto& captures = lookups::PAWN_ATTACKS[to_index(us)];

  Bitboard bb = captures[from.flat_index()];
  bb &= enemy;
  bb &= check_mask;
  bb &= pin_mask;

  const bool is_capture = true;
  for (const Square to : bb) {
    if (is_promotion_rank(to, us)) {
      add_pawn_promotions(moves, from, to, is_capture);
    } else {
      moves.emplace_back(Move::make(from, to, is_capture));
    }
  }
}

void generate_pawn_en_passant(MoveList& moves, Square from, Color us, const Board& board, Square king_sq) {
  const Square epsq = board.en_passant_square();

  if (!epsq || !can_capture_en_passant(from, epsq, us)) {
    return;
  }

  const Color them = opposite(us);
  const Square cap_sq =
      (us == Color::WHITE) ? Square(epsq.flat_index() - BOARD_WIDTH) : Square(epsq.flat_index() + BOARD_WIDTH);

  // The move only changes the occupancy: our pawn goes from `from` to `epsq`, and the captured pawn leaves `cap_sq`.
  // Sliders are looked up from the king with that occupancy, which catches our pawn pinned on its diagonal, the two
  // pawns leaving a rank between the king and a rook or queen, and a slider check that the move does not block.
  Bitboard occupied = board.occupied();
  occupied.clear(from);
  occupied.clear(cap_sq);
  occupied.set(epsq);

  const Bitboard queens = board.queens(them);
  Bitboard attackers = attacks::rook_attacks(king_sq, occupied) & (board.rooks(them) | queens);
  attackers |= attacks::bishop_attacks(king_sq, occupied) & (board.bishops(them) | queens);

  // A knight, or a pawn other than the captured one, still gives check after the move. An enemy pawn attacks the king
  // from the squares that a pawn of ours would attack from the king square. The enemy king is never next to ours.
  Bitboard their_pawns = board.pawns(them);
  their_pawns.clear(cap_sq);
  attackers |= lookups::KNIGHT_ATTACKS[king_sq.flat_index()] & board.knights(them);
  attackers |= lookups::PAWN_ATTACKS[to_index(us)][king_sq.flat_index()] & their_pawns;

  if (attackers.empty()) {
    moves.emplace_back(Move::make_en_passant(from, epsq));
  }
}

void generate_pawn_legal_moves(MoveList& moves, const Board& board, Color us, Square king_sq,
                               const Bitboard& check_mask, const PinResult& pins, bool captures_only) {
  const Bitboard enemy = board.enemy(us);
  const Bitboard occupied = board.occupied();

  for (const Square from : board.pawns(us)) {
    const bool is_pinned = pins.pinned.test(from);
    const Bitboard pin_mask = is_pinned ? pins.pin_ray[from.flat_index()] : Bitboard::Ones();

    if (!captures_only) {
      generate_pawn_single_push(moves, from, us, occupied, check_mask, pin_mask);
      generate_pawn_double_push(moves, from, us, occupied, check_mask, pin_mask);
    }
    generate_pawn_captures(moves, from, us, enemy, check_mask, pin_mask);
    generate_pawn_en_passant(moves, from, us, board, king_sq);
  }
}

}  // namespace bitbishop::movegen
