#pragma once

#include <cstddef>
#include <cstdint>

namespace bitbishop::moves {
class Position;
}  // namespace bitbishop::moves

namespace bitbishop::tools {

/**
 * @brief Perft (Performance Test) debug function to walk through the move generation tree
 *  of legal moves of a certain depth.
 *
 * The same position is shared by the whole recursion: each move is applied, its subtree counted, then reverted.
 * The position is back to its initial state on return.
 *
 * @param position Position on which perft must be executed
 * @param depth Recursion depth
 * @return Number of leaf nodes at @p depth
 *
 * @see https://www.chessprogramming.org/Perft
 */
uint64_t perft(moves::Position& position, std::size_t depth);

/**
 * @brief Perft Divide (Performance Test) debug function to walk through the move generation tree
 *  of legal moves of a certain depth and print move count for each move.
 *
 * The position is back to its initial state on return, as with perft().
 *
 * @param position Position on which perft divide must be executed
 * @param depth Recursion depth
 *
 * @see https://www.chessprogramming.org/Perft
 */
void perft_divide(moves::Position& position, std::size_t depth);

}  // namespace bitbishop::tools
