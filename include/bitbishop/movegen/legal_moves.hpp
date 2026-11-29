#pragma once

#include <bitbishop/board.hpp>
#include <bitbishop/move.hpp>
#include <cstdint>
#include <vector>

namespace bitbishop::movegen {

/**
 * @brief Which legal moves generate_legal_moves_with_scope() produces.
 */
enum class Scope : std::uint8_t {
  AllMoves,      ///< Every legal move
  CapturesOnly,  ///< Only legal captures (including en passant), as needed by quiescence search
};

/**
 * @brief Generates the legal moves of the side to move, restricted to @p scope.
 *
 * Pipeline (see movegen/readme.md): checkers, check mask, pins and enemy attack map are computed first, then
 * king and castling moves are generated, and, unless the king is in double check, knight, bishop, rook,
 * queen and pawn moves.
 *
 * @param moves Vector the generated moves are appended to (existing content is kept)
 * @param board Current position
 * @param scope Whether to generate every legal move or only captures
 * @throw std::bad_optional_access if the side to move has no king
 */
void generate_legal_moves_with_scope(std::vector<Move>& moves, const Board& board, Scope scope);

/**
 * @brief Generates all legal moves for the side to move.
 */
void generate_legal_moves(std::vector<Move>& moves, const Board& board);

/**
 * @brief Generates only legal capture moves for the side to move.
 *
 * Includes king captures, piece captures, pawn captures and legal en passant.
 * Excludes non-capture moves (quiet king moves, pawn pushes, castling, ...).
 */
void generate_legal_capture_moves(std::vector<Move>& moves, const Board& board);

}  // namespace bitbishop::movegen
