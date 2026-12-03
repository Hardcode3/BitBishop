#pragma once

#include <array>
#include <bitbishop/board_state.hpp>
#include <bitbishop/color.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/random.hpp>
#include <bitbishop/square.hpp>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <type_traits>

namespace bitbishop {

// Forward declared, because bitbishop/board.hpp includes this header. Hash::compute() is the only function that needs
// the full Board definition, so it is the only one defined in bitbishop/zobrist.cpp; all the others are inline.
class Board;

/**
 * @brief Zobrist hashing: a 64-bit hash of a chess position, updated move by move.
 *
 * Each feature a position can have (a white knight on e4, Black to move, a given set of castling rights...) is given a
 * fixed random 64-bit number, stored in Tables. The hash of a position is the XOR of the numbers of its features.
 *
 * XOR-ing the same number twice cancels it out, so XOR-ing the number of a feature *toggles* that feature: it is added
 * to the hash if absent, and removed if present. After a move, the hash is updated by toggling only the features that
 * changed, instead of being recomputed from the whole board.
 *
 * Equal positions always have equal hashes, and different positions have different hashes with very high probability.
 * The engine uses hashes to detect repeated positions, and Board::operator== compares them before the boards.
 */
namespace zobrist {

/// Seed of the random numbers of the tables. Fixed, so that a position has the same hash on every run and platform.
CX_INLINE uint64_t SEED = 0x994c3ac5e71fafcbULL;

/**
 * @brief The random number of every feature a position can have.
 *
 * | Member       | One number for...                          | Count   | In the hash of a position...     |
 * |--------------|--------------------------------------------|---------|----------------------------------|
 * | `pieces`     | each piece (type and color) on each square | 12 × 64 | once per piece on the board      |
 * | `castling`   | each combination of castling rights        | 16      | always, exactly once             |
 * | `en_passant` | each file (a–h) of the en-passant square   | 8       | if there is an en-passant square |
 * | `side`       | Black to move                              | 1       | if Black is to move              |
 *
 * The castling number is present even when no right is left (combination 0). piece_index() gives the row of a piece
 * in `pieces`, castling_rights_index() the entry of a combination in `castling`.
 */
struct Tables {
  std::array<std::array<uint64_t, BOARD_SIZE>, Piece::DISTINCT_PIECES_COUNT> pieces{};
  std::array<uint64_t, CASTLING_RIGHTS_STATES_COUNT> castling{};
  std::array<uint64_t, EN_PASSANT_STATES_COUNT> en_passant{};
  uint64_t side{};
};

/**
 * @brief Fills the tables with numbers drawn from splitmix64(), starting from SEED.
 *
 * The numbers are always drawn in the same order, so the tables are the same on every run.
 *
 * @return The filled tables.
 */
CX_FN Tables generate() noexcept {
  Tables zobrist_tbl{};
  uint64_t seed = SEED;

  for (std::size_t p_ind = 0; p_ind < Piece::DISTINCT_PIECES_COUNT; ++p_ind) {
    for (std::size_t sq = 0; sq < BOARD_SIZE; ++sq) {
      zobrist_tbl.pieces[p_ind][sq] = splitmix64(seed);
    }
  }

  for (std::size_t i = 0; i < CASTLING_RIGHTS_STATES_COUNT; ++i) {
    zobrist_tbl.castling[i] = splitmix64(seed);
  }

  for (std::size_t f = 0; f < EN_PASSANT_STATES_COUNT; ++f) {
    zobrist_tbl.en_passant[f] = splitmix64(seed);
  }

  zobrist_tbl.side = splitmix64(seed);

  return zobrist_tbl;
}

/// The tables used by Hash. Built at compile time, or at program start-up in coverage builds (see config.hpp).
CX_INLINE Tables tables = generate();

/**
 * @brief Returns the row of a piece in Tables::pieces.
 *
 * White pieces take rows 0 to 5 and black pieces rows 6 to 11, in Piece::Type order (pawn, knight, bishop, rook,
 * queen, king).
 *
 * @param piece Piece to look up.
 * @return Row of the piece, from 0 to 11.
 */
[[nodiscard]] CX_FN int piece_index(Piece piece) noexcept {
  const int base = (piece.color() == Color::WHITE) ? 0 : static_cast<int>(Piece::TYPE_COUNT);
  const int piece_type_index = static_cast<int>(piece.type());
  return base + piece_type_index;
}

/**
 * @brief Returns the entry of the castling rights of a state in Tables::castling.
 *
 * Each right sets one bit: White kingside 1, White queenside 2, Black kingside 4, Black queenside 8.
 *
 * @param state Board state holding the castling rights.
 * @return Entry from 0 (no right left) to 15 (all four rights).
 */
[[nodiscard]] CX_FN std::size_t castling_rights_index(const BoardState& state) noexcept {
  std::size_t index = 0;
  if (state.m_white_castle_kingside) {
    index |= 1U;
  }
  if (state.m_white_castle_queenside) {
    index |= 2U;
  }
  if (state.m_black_castle_kingside) {
    index |= 4U;
  }
  if (state.m_black_castle_queenside) {
    // The bit of this right, as documented above
    index |= 8U;  // NOLINT(readability-magic-numbers,cppcoreguidelines-avoid-magic-numbers)
  }
  return index;
}

/**
 * @class Hash
 * @brief Zobrist hash of a chess position (see the zobrist namespace for how it is built).
 *
 * - `Hash{}` is 0, the hash with no feature. compute() hashes a whole board.
 * - Each `toggle_*()` method toggles one feature and returns the hash, so calls can be chained. For example, the move
 *   e2-e4 removes the white pawn from e2, then adds it on e4:
 *   @code
 *   hash.toggle_piece(squares::E2, pieces::WHITE_PAWN).toggle_piece(squares::E4, pieces::WHITE_PAWN);
 *   @endcode
 * - apply_state_change() toggles the features that differ between two BoardState.
 *
 * A hash does not know the position: it trusts the caller. Toggling a piece that is not on the board adds it to the
 * hash, which then no longer matches the board.
 *
 * There is no constructor from an integer, so no other uint64_t can be mistaken for a hash. A Hash costs no more
 * than the uint64_t it holds (see the static_assert below the class).
 */
class Hash {
 public:
  /// Builds the hash with no feature: 0.
  CX_FN Hash() = default;

  /**
   * @brief Computes the hash of a board from scratch, going through its 64 squares.
   *
   * Use it to initialize a hash. To follow the moves of a game, update the hash with the `toggle_*()` methods.
   *
   * @param board Board to hash.
   * @return Hash of the board.
   */
  [[nodiscard]] static Hash compute(const Board& board) noexcept;

  /**
   * @brief Toggles a piece on a square.
   *
   * A move toggles the piece on its source square, then on its target square. A capture also toggles the captured
   * piece.
   *
   * @pre `piece` is valid (see Piece::is_valid()).
   * @param square Square of the piece.
   * @param piece Piece to toggle.
   * @return This hash.
   */
  CX_FN Hash& toggle_piece(Square square, Piece piece) noexcept {
    m_value ^= tables.pieces[piece_index(piece)][square.flat_index()];
    return *this;
  }

  /**
   * @brief Toggles the side to move: call it every time the side to move changes.
   *
   * The feature is present when Black is to move.
   *
   * @return This hash.
   */
  CX_FN Hash& toggle_side_to_move() noexcept {
    m_value ^= tables.side;
    return *this;
  }

  /**
   * @brief Toggles the castling rights of a state.
   *
   * A hash always contains exactly one combination of castling rights: to change them, toggle the old state, then the
   * new one.
   *
   * @param state Board state holding the castling rights.
   * @return This hash.
   */
  CX_FN Hash& toggle_castling_rights(const BoardState& state) noexcept {
    m_value ^= tables.castling[castling_rights_index(state)];
    return *this;
  }

  /**
   * @brief Toggles an en-passant square.
   *
   * Only its file (a–h) is hashed: its rank, 3rd or 6th, follows from the side that pushed the pawn.
   *
   * @pre `epsq` is valid (see Square::is_valid()).
   * @param epsq En-passant square.
   * @return This hash.
   */
  CX_FN Hash& toggle_en_passant_square(Square epsq) noexcept {
    m_value ^= tables.en_passant[epsq.file()];
    return *this;
  }

  /**
   * @brief Updates the hash from state `prev` to state `next`.
   *
   * Toggles the side to move, the castling rights and the en-passant file, each only if it differs between the two
   * states. The move counters are not hashed. Swapping `prev` and `next` undoes the update.
   *
   * @param prev State the hash currently contains.
   * @param next New state.
   * @return This hash.
   */
  CX_FN Hash& apply_state_change(const BoardState& prev, const BoardState& next) noexcept {
    if (prev.m_is_white_turn != next.m_is_white_turn) {
      toggle_side_to_move();
    }

    if (castling_rights_index(prev) != castling_rights_index(next)) {
      toggle_castling_rights(prev);
      toggle_castling_rights(next);
    }

    if (prev.m_en_passant_sq != next.m_en_passant_sq) {
      if (prev.m_en_passant_sq) {
        toggle_en_passant_square(prev.m_en_passant_sq);
      }
      if (next.m_en_passant_sq) {
        toggle_en_passant_square(next.m_en_passant_sq);
      }
    }
    return *this;
  }

  /// Returns the raw 64-bit value, e.g. to index a transposition table.
  [[nodiscard]] CX_FN uint64_t value() const noexcept { return m_value; }

  /// Two hashes are equal when their values are equal.
  [[nodiscard]] CX_FN bool operator==(const Hash& other) const noexcept = default;

  /// Writes the value in decimal.
  friend std::ostream& operator<<(std::ostream& out, Hash hash);

 private:
  uint64_t m_value = 0ULL;
};

// A Hash must stay as cheap as a uint64_t: same size, and copied as plain bytes.
static_assert(sizeof(Hash) == sizeof(uint64_t));
static_assert(std::is_trivially_copyable_v<Hash>);

}  // namespace zobrist

}  // namespace bitbishop