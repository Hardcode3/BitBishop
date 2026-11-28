#pragma once

/**
 * @file moves.hpp
 * @brief Utility functions for inspecting and validating generated move lists in tests.
 *
 * These helpers simplify writing GoogleTest assertions for move generation
 * by providing reusable predicates, counters, and filters.
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <bitbishop/color.hpp>
#include <bitbishop/move.hpp>
#include <optional>
#include <vector>

namespace bitbishop::testing {

/**
 * @brief Counts moves that satisfy a predicate.
 * @param moves Vector of moves to analyze.
 * @param pred Predicate applied to each move.
 * @return Number of moves matching the predicate.
 */
template <typename Pred>
std::size_t count_if(const std::vector<Move>& moves, Pred pred) {
  return static_cast<std::size_t>(std::count_if(moves.begin(), moves.end(), pred));
}

/**
 * @brief Filters moves that satisfy a predicate.
 * @param moves Vector of moves to filter.
 * @param pred Predicate applied to each move.
 * @return Vector of moves matching the predicate.
 */
template <typename Pred>
std::vector<Move> filter_moves(const std::vector<Move>& moves, Pred pred) {
  std::vector<Move> result;
  std::copy_if(moves.begin(), moves.end(), std::back_inserter(result), pred);
  return result;
}

/**
 * @brief Checks if a specific move exists in the move list.
 * @param moves Vector of moves to search.
 * @param target Move to search for.
 * @return true if an exact match is found, false otherwise.
 */
inline bool contains_move(const std::vector<Move>& moves, const Move& target) {
  return std::any_of(moves.begin(), moves.end(), [&](const Move& move) {
    return move.from == target.from && move.to == target.to && move.promotion == target.promotion &&
           move.is_capture == target.is_capture && move.is_en_passant == target.is_en_passant &&
           move.is_castling == target.is_castling;
  });
}

/**
 * @brief Checks if the list contains a move matching given flag constraints.
 * @param moves Vector of moves to search.
 * @param is_capture Expected capture flag (ignored if nullopt).
 * @param is_castling Expected castling flag (ignored if nullopt).
 * @param is_en_passant Expected en passant flag (ignored if nullopt).
 * @param has_promotion Expected promotion presence (ignored if nullopt).
 * @return true if any move matches all specified criteria.
 */
inline bool contains_move_with_flags(const std::vector<Move>& moves, std::optional<bool> is_capture = std::nullopt,
                              std::optional<bool> is_castling = std::nullopt,
                              std::optional<bool> is_en_passant = std::nullopt,
                              std::optional<bool> has_promotion = std::nullopt) {
  return std::any_of(moves.begin(), moves.end(), [&](const Move& move) {
    if (is_capture && move.is_capture != *is_capture) {
      return false;
    }
    if (is_castling && move.is_castling != *is_castling) {
      return false;
    }
    if (is_en_passant && move.is_en_passant != *is_en_passant) {
      return false;
    }
    if (has_promotion && move.promotion.has_value() != *has_promotion) {
      return false;
    }
    return true;
  });
}

/**
 * @brief Validates flag combinations for all moves.
 *
 * Ensures that:
 * - Castling moves are not captures, en passant, or promotions.
 * - En passant moves are captures but not castling.
 *
 * @param moves Vector of moves to validate.
 * @return true if all moves have valid flag combinations.
 */
inline bool has_valid_move_flags(const std::vector<Move>& moves) {
  return std::all_of(moves.begin(), moves.end(), [](const Move& move) {
    if (move.is_castling) {
      return !move.is_capture && !move.is_en_passant && !move.promotion.has_value();
    }
    if (move.is_en_passant) {
      return move.is_capture && !move.is_castling;
    }
    return true;
  });
}

/**
 * @brief Counts moves originating from a given square.
 */
inline std::size_t count_moves_from(const std::vector<Move>& moves, Square from) {
  return count_if(moves, [&](const Move& move) { return move.from == from; });
}

/**
 * @brief Counts moves targeting a given square.
 */
inline std::size_t count_moves_to(const std::vector<Move>& moves, Square to) {
  return count_if(moves, [&](const Move& move) { return move.to == to; });
}

/**
 * @brief Counts all capture moves (including en passant).
 */
inline std::size_t count_captures(const std::vector<Move>& moves) {
  return count_if(moves, [](const Move& move) { return move.is_capture; });
}

/**
 * @brief Counts normal captures (excluding en passant).
 */
inline std::size_t count_regular_captures(const std::vector<Move>& moves) {
  return count_if(moves, [](const Move& move) { return move.is_capture && !move.is_en_passant; });
}

/**
 * @brief Counts en passant captures.
 */
inline std::size_t count_en_passant(const std::vector<Move>& moves) {
  return count_if(moves, [](const Move& move) { return move.is_en_passant; });
}

/**
 * @brief Counts all castling moves.
 */
inline std::size_t count_castling(const std::vector<Move>& moves) {
  return count_if(moves, [](const Move& move) { return move.is_castling; });
}

/**
 * @brief Counts promotions of any type.
 */
inline std::size_t count_promotions(const std::vector<Move>& moves) {
  return count_if(moves, [](const Move& move) { return move.promotion.has_value(); });
}

/**
 * @brief Counts promotions to a specific piece type.
 * @param piece Piece type and color to match.
 */
inline std::size_t count_promotions_to(const std::vector<Move>& moves, const Piece& piece) {
  return count_if(moves, [&](const Move& move) { return move.promotion.has_value() && move.promotion.value() == piece; });
}

/**
 * @brief Counts promotions that also capture.
 */
inline std::size_t count_promotion_captures(const std::vector<Move>& moves) {
  return count_if(moves, [](const Move& move) { return move.promotion.has_value() && move.is_capture; });
}

/**
 * @brief Counts promotions that are not captures.
 */
inline std::size_t count_quiet_promotions(const std::vector<Move>& moves) {
  return count_if(moves, [](const Move& move) { return move.promotion.has_value() && !move.is_capture; });
}

/**
 * @brief Counts quiet moves (non-capture, non-promotion, non-castling).
 */
inline std::size_t count_quiet_moves(const std::vector<Move>& moves) {
  return count_if(moves, [](const Move& move) {
    return !move.is_capture && !move.is_castling && !move.is_en_passant && !move.promotion.has_value();
  });
}

/**
 * @brief Counts kingside castling moves for the king for the given side.
 */
inline std::size_t count_king_kingside_castling(const std::vector<Move>& moves, Color side) {
  Square from = (side == Color::WHITE) ? squares::E1 : squares::E8;
  Square target = (side == Color::WHITE) ? squares::G1 : squares::G8;
  return count_if(moves, [&](const Move& move) { return move.is_castling && move.to == target && move.from == from; });
}

/**
 * @brief Counts queenside castling moves for the king for the given side.
 */
inline std::size_t count_king_queenside_castling(const std::vector<Move>& moves, Color side) {
  Square from = (side == Color::WHITE) ? squares::E1 : squares::E8;
  Square target = (side == Color::WHITE) ? squares::C1 : squares::C8;
  return count_if(moves, [&](const Move& move) { return move.is_castling && move.to == target && move.from == from; });
}

/**
 * @brief Counts kingside castling moves for the rook for the given side.
 */
inline std::size_t count_rook_kingside_castling(const std::vector<Move>& moves, Color side) {
  Square from = (side == Color::WHITE) ? squares::H1 : squares::H8;
  Square target = (side == Color::WHITE) ? squares::F1 : squares::F8;
  return count_if(moves, [&](const Move& move) { return move.is_castling && move.to == target && move.from == from; });
}

/**
 * @brief Counts queenside castling moves for the rook for the given side.
 */
inline std::size_t count_rook_queenside_castling(const std::vector<Move>& moves, Color side) {
  Square from = (side == Color::WHITE) ? squares::A1 : squares::A8;
  Square target = (side == Color::WHITE) ? squares::D1 : squares::D8;
  return count_if(moves, [&](const Move& move) { return move.is_castling && move.to == target && move.from == from; });
}

/**
 * @brief Finds all moves between two given squares.
 * @param from Source square.
 * @param to Destination square.
 * @return Vector of moves matching the from-to combination.
 */
inline std::vector<Move> find_moves_between(const std::vector<Move>& moves, Square from, Square to) {
  return filter_moves(moves, [&](const Move& move) { return move.from == from && move.to == to; });
}

}  // namespace bitbishop::testing