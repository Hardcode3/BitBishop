#include <gtest/gtest.h>

#include <algorithm>
#include <bitbishop/bitboard.hpp>
#include <bitbishop/config.hpp>
#include <bitbishop/constants.hpp>
#include <bitbishop/square.hpp>
#include <concepts>
#include <iterator>
#include <ranges>
#include <vector>

namespace bitbishop::testing {

/**
 * @test Bitboard iterator iterates over all set bits in order
 * @brief Verifies that iterating over a bitboard with multiple set bits
 *        yields squares in increasing bit-index (LSB → MSB) order.
 */
TEST(BitboardIteratorTest, IteratesOverAllSetBitsInOrder) {
  Bitboard bb;
  bb.set(Square::A1);  // bit 0
  bb.set(Square::H2);  // bit 15
  bb.set(Square::C5);  // bit 34

  std::vector<Square::Value> squares;
  for (const Square sq : bb) {
    squares.push_back(sq.value());
  }

  ASSERT_EQ(squares.size(), 3);
  // Expected in increasing bit-index (LSB → MSB) order:
  EXPECT_EQ(squares[0], Square::A1);
  EXPECT_EQ(squares[1], Square::H2);
  EXPECT_EQ(squares[2], Square::C5);
}

/**
 * @test Bitboard iterator handles empty bitboard
 * @brief Ensures that iterating over an empty bitboard results in no iterations.
 */
TEST(BitboardIteratorTest, EmptyBitboardYieldsNoIteration) {
  Bitboard bb;
  std::vector<Square::Value> squares;
  for (const Square sq : bb) {
    squares.push_back(sq.value());
  }
  EXPECT_TRUE(squares.empty());
}

/**
 * @test Bitboard iterator handles single bit
 * @brief Verifies that a bitboard with a single set bit can be iterated over exactly once,
 *        and that the iterator correctly reaches the end after one increment.
 */
TEST(BitboardIteratorTest, SingleBitIteration) {
  Bitboard bb;
  bb.set(Square::D4);

  auto it = bb.begin();
  const auto end = bitbishop::Bitboard::end();

  ASSERT_NE(it, end);
  EXPECT_EQ(*it, squares::D4);

  ++it;
  EXPECT_EQ(it, end);  // should be at the end after one increment
}

/**
 * @test Bitboard iterator is constexpr-compatible
 * @brief Ensures that a constexpr bitboard can be iterated over at compile time,
 *        and that the iteration order is ascending by bit index.
 */
TEST(BitboardIteratorTest, IteratorDereferenceIsConstexprCompatible) {
  CX_CONST Bitboard bb_constexpr = [] {
    Bitboard bb;
    bb.set(Square::A1);
    bb.set(Square::B1);
    return bb;
  }();

  std::vector<int> indices;
  for (const Square sq : bb_constexpr) {
    indices.push_back(sq.value());
  }

  ASSERT_EQ(indices.size(), 2);
  EXPECT_LT(indices[0], indices[1]);  // Should iterate in ascending order
}

// The concepts the std::ranges algorithms and views require
static_assert(std::forward_iterator<Bitboard::Iterator>);
static_assert(std::same_as<std::iter_value_t<Bitboard::Iterator>, Square>);
static_assert(std::ranges::forward_range<Bitboard>);
static_assert(std::ranges::common_range<Bitboard>);
static_assert(std::ranges::sized_range<Bitboard>);
static_assert(std::sized_sentinel_for<Bitboard::Iterator, Bitboard::Iterator>);
static_assert(std::ranges::borrowed_range<Bitboard>);

/**
 * @test A default-constructed iterator is the end iterator.
 */
TEST(BitboardIteratorTest, DefaultConstructedIteratorIsTheEnd) { EXPECT_EQ(Bitboard::Iterator{}, Bitboard::end()); }

/**
 * @test Postfix increment advances the iterator and returns its position before.
 */
TEST(BitboardIteratorTest, PostfixIncrementReturnsThePositionBefore) {
  Bitboard bb;
  bb.set(Square::A1);
  bb.set(Square::C3);

  auto it = bb.begin();
  const auto before = it++;

  EXPECT_EQ(*before, squares::A1);
  EXPECT_EQ(*it, squares::C3);
}

/**
 * @test A copy of an iterator iterates independently of the original (multi-pass, as a forward iterator must).
 */
TEST(BitboardIteratorTest, CopiesIterateIndependently) {
  Bitboard bb;
  bb.set(Square::A1);
  bb.set(Square::C3);

  auto it = bb.begin();
  const auto copy = it;
  ++it;

  EXPECT_EQ(*copy, squares::A1);
  EXPECT_EQ(*it, squares::C3);
}

/**
 * @test Subtracting two iterators gives the number of increments between them, in either order.
 */
TEST(BitboardIteratorTest, SubtractionCountsTheIncrementsBetweenIterators) {
  Bitboard bb;
  bb.set(Square::A1);
  bb.set(Square::C3);
  bb.set(Square::H8);

  const auto first = bb.begin();
  auto second = first;
  ++second;

  EXPECT_EQ(Bitboard::end() - first, 3);
  EXPECT_EQ(first - Bitboard::end(), -3);
  EXPECT_EQ(second - first, 1);
  EXPECT_EQ(first - first, 0);
  EXPECT_EQ(std::ranges::distance(second, Bitboard::end()), 2);
}

/**
 * @test Bitboards work with the std::ranges algorithms.
 */
TEST(BitboardIteratorTest, WorksWithRangesAlgorithms) {
  Bitboard bb;
  bb.set(Square::B2);
  bb.set(Square::G2);
  bb.set(Square::E4);

  EXPECT_EQ(std::ranges::count_if(bb, [](Square sq) { return sq.rank() == RANK_2_IND; }), 2);
  EXPECT_TRUE(std::ranges::any_of(bb, [](Square sq) { return sq == squares::E4; }));
  EXPECT_EQ(std::ranges::distance(bb), 3);
  EXPECT_EQ(std::ranges::size(bb), 3);
}

/**
 * @test Bitboards work with the std::ranges views.
 */
TEST(BitboardIteratorTest, WorksWithRangesViews) {
  Bitboard bb;
  bb.set(Square::B2);
  bb.set(Square::E4);

  std::vector<int> files;
  std::ranges::copy(bb | std::views::transform([](Square sq) { return sq.file(); }), std::back_inserter(files));

  EXPECT_EQ(files, (std::vector<int>{1, 4}));
}

/**
 * @test An iterator into a temporary bitboard stays valid (borrowed range).
 */
TEST(BitboardIteratorTest, FindInATemporaryBitboardReturnsAValidIterator) {
  const auto it = std::ranges::find(Bitboard(squares::C3), squares::C3);

  ASSERT_NE(it, Bitboard::end());
  EXPECT_EQ(*it, squares::C3);
}

}  // namespace bitbishop::testing
