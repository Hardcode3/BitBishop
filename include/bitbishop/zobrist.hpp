#pragma once

#include <array>
#include <bitbishop/board_state.hpp>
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

// bitbishop/board.hpp includes this header, so Board can only be forward declared here. Hash::compute() is the only
// function needing the full Board definition: it is defined in bitbishop/zobrist.cpp, every other function is inline.
class Board;

/**
 * @brief Zobrist hashing: summarizes a chess position in a single 64-bit number.
 *
 * The same position always gets the same hash, and two different positions almost always get different hashes.
 * Comparing two hashes is therefore a cheap way to compare two positions: the engine uses hashes to detect repeated
 * positions, and Board::operator== compares them before comparing the boards.
 *
 * - Tables holds one random number for each element a position can contain (a white knight on e4, Black to move...).
 * - Hash combines the random numbers of the elements present in a position.
 */
namespace zobrist {

/**
 * @brief Seed from which generate() draws the random numbers of the tables.
 *
 * Fixed, so that every run, build and platform gets the same tables, hence the same hash for the same position.
 * Changing it changes every hash.
 */
CX_INLINE uint64_t SEED = 0x994c3ac5e71fafcbULL;

/**
 * @brief The random 64-bit numbers that hashes are made of: one per element a position can contain.
 *
 * | Member       | One random number for...                   | Count   | Part of a position's hash...     |
 * |--------------|--------------------------------------------|---------|----------------------------------|
 * | `pieces`     | each piece (type and color) on each square | 12 × 64 | for each piece on the board      |
 * | `castling`   | each combination of castling rights        | 16      | always, exactly one              |
 * | `en_passant` | each file (a–h) of the en-passant square   | 8       | if there is an en-passant square |
 * | `side`       | Black to move                              | 1       | if Black is to move              |
 *
 * piece_index() and castling_rights_index() give the index of a piece and of castling rights in these arrays. Even
 * when no castling right is left, a hash contains a castling number: the one of combination 0.
 */
struct Tables {
  std::array<std::array<uint64_t, BOARD_SIZE>, Piece::DISTINCT_PIECES_COUNT> pieces{};
  std::array<uint64_t, CASTLING_RIGHTS_STATES_COUNT> castling{};
  std::array<uint64_t, EN_PASSANT_STATES_COUNT> en_passant{};
  uint64_t side{};
};

/**
 * @brief Fills the tables with random numbers.
 *
 * The numbers come from the splitmix64 pseudo-random generator, started from SEED: each call to splitmix64() returns
 * a new number and advances the seed. The tables are always filled in the same order, so they are always the same.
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

/**
 * @brief The tables used by every Hash.
 *
 * Generated once: at compile time in normal builds, at program start-up in coverage builds (see config.hpp).
 */
CX_INLINE Tables tables = generate();

/**
 * @brief Returns the row of a piece in Tables::pieces.
 *
 * White pieces take rows 0 to 5 and black pieces rows 6 to 11, both in Piece::Type order:
 *
 *   | Type   | Pawn | Knight | Bishop | Rook | Queen | King |
 *   |--------|------|--------|--------|------|-------|------|
 *   | White  | 0    | 1      | 2      | 3    | 4     | 5    |
 *   | Black  | 6    | 7      | 8      | 9    | 10    | 11   |
 *
 * @param piece Piece to look up.
 * @return Row of the piece, from 0 to 11.
 */
[[nodiscard]] CX_FN int piece_index(Piece piece) noexcept {
  const int base = (piece.color() == Color::WHITE) ? 0 : 6;  // NOLINT: (readability-magic-numbers)
  const int piece_type_index = static_cast<int>(piece.type());
  return base + piece_type_index;
}

/**
 * @brief Returns the index of the castling rights of a state in Tables::castling.
 *
 * Each of the four rights sets one bit of the index:
 *
 *   bit:    3    2    1    0
 *         [ bq | bk | wq | wk ]     (b/w: Black/White, k/q: kingside/queenside)
 *
 * @param state Board state holding the castling rights.
 * @return Index from 0 (no right left) to 15 (all four rights).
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
    index |= 8U;  // NOLINT(readability-magic-numbers)
  }
  return index;
}

/**
 * @class Hash
 * @brief Zobrist hash of a chess position: a 64-bit number summarizing it.
 *
 * A hash is the XOR of the random numbers (see Tables) of the elements present in the position:
 * - every piece, on its square;
 * - the current castling rights;
 * - the file of the en-passant square, if there is one;
 * - the side to move, if it is Black.
 *
 * ## Getting a Hash
 *
 * - compute() builds the hash of a board from scratch, by going through all of its squares.
 * - `Hash{}` is 0: the hash of nothing, to which elements can then be added one by one.
 *
 * There is no constructor from an integer: every hash is made of numbers from the tables.
 *
 * ## Updating a Hash
 *
 * Recomputing the hash after every move would be slow, so it is updated with only the elements that change. XOR-ing
 * the same number twice cancels it out, so each `toggle_*()` method adds an element to the hash, and calling it again
 * removes it. For example, moving the white pawn from e2 to e4 removes it from e2, then adds it on e4:
 *
 * @code
 * hash.toggle_piece(squares::E2, pieces::WHITE_PAWN).toggle_piece(squares::E4, pieces::WHITE_PAWN);
 * @endcode
 *
 * Each `toggle_*()` method returns the hash itself, so calls can be chained as above. apply_state_change() updates
 * the side to move, castling rights and en-passant file from one BoardState to another in one call.
 *
 * The hash does not know the position: it trusts the caller. Toggling a piece that is not on the board adds it to the
 * hash, and the hash no longer matches the position.
 *
 * ## Cost
 *
 * Hash holds a single uint64_t and all its methods but compute() are inline: storing, copying and comparing a Hash
 * costs the same as with the raw integer (checked by the static_assert below the class).
 */
class Hash {
 public:
  /// Builds the hash of nothing: 0.
  CX_FN Hash() = default;

  /**
   * @brief Computes the hash of a board from scratch.
   *
   * Starts from 0 and adds every element of the position: each piece, the side to move if it is Black, the castling
   * rights and the en-passant file if there is one.
   *
   * Goes through all 64 squares: use it to initialize a hash, or in tests to check a hash updated with the `toggle_*()`
   * methods.
   *
   * @param board Board to compute the hash of.
   * @return Hash of the board.
   */
  [[nodiscard]] static Hash compute(const Board& board) noexcept;

  /**
   * @brief Adds a piece on a square to the hash, or removes it if it is already in.
   *
   * Call it when the piece is placed on the square, and again when it leaves it. A move calls it on the source
   * square, then on the target square; a capture also calls it for the captured piece.
   *
   * @param square Square of the piece.
   * @param piece Piece to add or remove.
   * @return This hash.
   */
  CX_FN Hash& toggle_piece(Square square, Piece piece) noexcept {
    m_value ^= tables.pieces[piece_index(piece)][square.flat_index()];
    return *this;
  }

  /**
   * @brief Switches the side to move.
   *
   * The hash contains the side number when Black is to move, and not when White is: call it every time the side to
   * move changes.
   *
   * @return This hash.
   */
  CX_FN Hash& toggle_side_to_move() noexcept {
    m_value ^= tables.side;
    return *this;
  }

  /**
   * @brief Adds the castling rights of a state to the hash, or removes them if they are already in.
   *
   * A hash always contains exactly one combination of castling rights. To change them, call it with the old state to
   * remove the old rights, then with the new state to add the new ones.
   *
   * @param state Board state holding the castling rights.
   * @return This hash.
   */
  CX_FN Hash& toggle_castling_rights(const BoardState& state) noexcept {
    m_value ^= tables.castling[castling_rights_index(state)];
    return *this;
  }

  /**
   * @brief Adds an en-passant square to the hash, or removes it if it is already in.
   *
   * Only its file (a–h) is used: its rank is always the 3rd or the 6th, depending on the side that pushed the pawn.
   *
   * @param epsq En-passant square.
   * @return This hash.
   */
  CX_FN Hash& toggle_en_passant_square(Square epsq) noexcept {
    m_value ^= tables.en_passant[epsq.file()];
    return *this;
  }

  /**
   * @brief Updates the hash from one board state to another.
   *
   * Removes from the hash the side to move, castling rights and en-passant file of `prev`, and adds those of `next`,
   * skipping the fields that did not change. The halfmove clock and the fullmove number are not part of the hash.
   * Calling it again with `prev` and `next` swapped undoes it.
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
        toggle_en_passant_square(*prev.m_en_passant_sq);
      }
      if (next.m_en_passant_sq) {
        toggle_en_passant_square(*next.m_en_passant_sq);
      }
    }
    return *this;
  }

  /// Returns the hash as a raw 64-bit number, e.g. to index a transposition table.
  [[nodiscard]] CX_FN uint64_t value() const noexcept { return m_value; }

  /// Two hashes are equal when their values are equal (operator!= is generated from it).
  [[nodiscard]] CX_FN bool operator==(const Hash& other) const noexcept = default;

  /// Writes the value of the hash, in decimal.
  friend std::ostream& operator<<(std::ostream& out, Hash hash);

 private:
  uint64_t m_value = 0ULL;
};

// Hash must stay as cheap as the uint64_t it holds: same size, and copied as plain bytes (passed in registers).
static_assert(sizeof(Hash) == sizeof(uint64_t));
static_assert(std::is_trivially_copyable_v<Hash>);

}  // namespace zobrist

}  // namespace bitbishop