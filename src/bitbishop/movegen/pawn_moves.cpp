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

namespace {

/**
 * @brief Returns the square of the pawn captured en passant.
 *
 * In en passant, the capturing pawn lands on `epsq` but the captured pawn stands one rank lower (for White) or one
 * rank higher (for Black). Example: White plays e5xd6 e.p., `epsq` is d6 and the captured pawn is on d5.
 *
 * @param epsq En passant target square (where the capturing pawn lands)
 * @param us Color of the capturing side
 * @return Square of the enemy pawn removed by the capture
 */
Square en_passant_victim_square(Square epsq, Color us) {
  return (us == Color::WHITE) ? Square(epsq.flat_index() - BOARD_WIDTH) : Square(epsq.flat_index() + BOARD_WIDTH);
}

/**
 * @brief Tells whether the king would be in check if the board had a different set of occupied squares.
 *
 * Use it to check that a move is legal without playing it: pass the occupancy as it would be after the move. Slider
 * attacks are traced through `occupied` instead of the real board, so a piece that moved away no longer blocks them.
 *
 * An enemy piece whose square is empty in `occupied` is treated as captured and ignored. This is how the pawn taken
 * en passant is removed.
 *
 * @warning Attacks from the enemy king are not checked. That is enough for en passant, where the two kings can never
 * be next to each other, but not for every move.
 *
 * @param board Current position, used for the piece locations
 * @param king_sq Square of the king to test
 * @param them Color of the attacking side
 * @param occupied Occupied squares to use instead of `board.occupied()`
 * @return true if at least one enemy piece would attack `king_sq`
 */
bool is_king_attacked_with_occupancy(const Board& board, Square king_sq, Color them, Bitboard occupied) {
  const auto king_idx = king_sq.flat_index();
  const Bitboard queens = board.queens(them);
  const Bitboard pawn_attackers =
      (them == Color::WHITE) ? lookups::WHITE_PAWN_ATTACKERS[king_idx] : lookups::BLACK_PAWN_ATTACKERS[king_idx];

  Bitboard attackers = attacks::rook_attacks(king_sq, occupied) & (board.rooks(them) | queens);
  attackers |= attacks::bishop_attacks(king_sq, occupied) & (board.bishops(them) | queens);
  attackers |= lookups::KNIGHT_ATTACKERS[king_idx] & board.knights(them);
  attackers |= pawn_attackers & board.pawns(them);

  return (attackers & occupied).any();
}

}  // namespace

void generate_pawn_en_passant(MoveList& moves, Square from, Color us, const Board& board, Square king_sq) {
  const Square epsq = board.en_passant_square();

  if (!epsq || !can_capture_en_passant(from, epsq, us)) {
    return;
  }

  Bitboard occupied_after = board.occupied();
  occupied_after.clear(from);
  occupied_after.clear(en_passant_victim_square(epsq, us));
  occupied_after.set(epsq);

  if (!is_king_attacked_with_occupancy(board, king_sq, opposite(us), occupied_after)) {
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
