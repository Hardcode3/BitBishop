#include <gtest/gtest.h>

#include <algorithm>
#include <bitbishop/constants.hpp>
#include <bitbishop/helpers/assertions.hpp>
#include <bitbishop/move.hpp>
#include <bitbishop/piece.hpp>
#include <bitbishop/square.hpp>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <string>
#include <tuple>
#include <type_traits>
#include <vector>

namespace bitbishop::testing {

using namespace squares;
using namespace pieces;

namespace {

/**
 * @brief Fills @p list up to its capacity with distinct moves.
 */
void fill_to_capacity(MoveList& list) {
  for (std::size_t i = 0; i < MoveList::MAX_MOVE_COUNT; ++i) {
    const int index = static_cast<int>(i);
    list.push_back(Move::make(Square(index % BOARD_SIZE), Square((index / BOARD_SIZE) * BOARD_WIDTH)));
  }
}

}  // namespace

// The capacity must hold every legal move of any chess position
constexpr std::size_t MAX_LEGAL_MOVE_COUNT = 218;
static_assert(MoveList::MAX_MOVE_COUNT >= MAX_LEGAL_MOVE_COUNT);
static_assert(std::random_access_iterator<MoveList::iterator>);
static_assert(std::random_access_iterator<MoveList::const_iterator>);
static_assert(std::ranges::random_access_range<MoveList>);
static_assert(std::is_same_v<MoveList::value_type, Move>);

TEST(MoveListTest, DefaultConstructedIsEmpty) {
  const MoveList list;

  EXPECT_TRUE(list.empty());
  EXPECT_EQ(list.size(), 0U);
  EXPECT_EQ(list.begin(), list.end());
}

TEST(MoveListTest, MaxSizeIsTheCapacity) {
  EXPECT_EQ(MoveList::max_size(), MoveList::MAX_MOVE_COUNT);
  EXPECT_EQ(MoveList::max_size(), 256U);
}

TEST(MoveListTest, PushBackAppendsInOrder) {
  MoveList list;

  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(D7, D5));
  list.push_back(Move::make(E4, D5, true));

  ASSERT_EQ(list.size(), 3U);
  EXPECT_FALSE(list.empty());
  EXPECT_EQ(list[0].to_uci(), "e2e4");
  EXPECT_EQ(list[1].to_uci(), "d7d5");
  EXPECT_EQ(list[2].to_uci(), "e4d5");
  EXPECT_TRUE(list[2].is_capture());
}

TEST(MoveListTest, EmplaceBackCopiesAMove) {
  MoveList list;

  const Move& added = list.emplace_back(Move::make_promotion(E7, E8, Piece::QUEEN, false));

  ASSERT_EQ(list.size(), 1U);
  EXPECT_EQ(&added, &list[0]);
  EXPECT_EQ(added.to_uci(), "e7e8q");
  EXPECT_EQ(added.promotion(), WHITE_QUEEN);
}

TEST(MoveListTest, EmplaceBackBuildsAMoveFromItsSquaresAndFlag) {
  MoveList list;

  const Move& added = list.emplace_back(E1, G1, Move::Flag::KING_CASTLE);

  ASSERT_EQ(list.size(), 1U);
  EXPECT_EQ(&added, &list[0]);
  EXPECT_EQ(added.from(), E1);
  EXPECT_EQ(added.to(), G1);
  EXPECT_TRUE(added.is_castling());
  EXPECT_FALSE(added.is_capture());
}

TEST(MoveListTest, EmplaceBackWithoutArgumentsAppendsTheNullMove) {
  MoveList list;
  list.push_back(Move::make(E2, E4, true));

  const Move& added = list.emplace_back();

  ASSERT_EQ(list.size(), 2U);
  EXPECT_TRUE(added.is_null());
  EXPECT_EQ(added, Move::null());
}

TEST(MoveListTest, EmplaceBackReturnsAModifiableReference) {
  MoveList list;

  Move& added = list.emplace_back(Move::make(E2, E4));
  added = Move::make(E2, E4, true);

  EXPECT_TRUE(list[0].is_capture());
}

TEST(MoveListTest, IndexOperatorModifiesTheMove) {
  MoveList list;
  list.push_back(Move::make(E2, E4));

  list[0] = Move::make(D2, D4);

  EXPECT_EQ(list[0].to_uci(), "d2d4");
}

TEST(MoveListTest, ConstIndexOperatorReadsTheMove) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(G1, F3));

  const MoveList& const_list = list;

  EXPECT_EQ(const_list[1].to_uci(), "g1f3");
}

TEST(MoveListTest, FrontIsTheFirstMove) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(D2, D4));

  EXPECT_EQ(list.front().to_uci(), "e2e4");
}

TEST(MoveListTest, BackIsTheLastMove) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(D2, D4));

  EXPECT_EQ(list.back().to_uci(), "d2d4");
}

TEST(MoveListTest, ClearEmptiesTheList) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(D2, D4));

  list.clear();

  EXPECT_TRUE(list.empty());
  EXPECT_EQ(list.size(), 0U);
  EXPECT_EQ(list.begin(), list.end());
}

TEST(MoveListTest, ClearedListOnlyHoldsTheNewMoves) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(D2, D4));
  list.push_back(Move::make(C2, C4));
  list.clear();

  list.push_back(Move::make(G1, F3));

  ASSERT_EQ(list.size(), 1U);
  EXPECT_EQ(list.front().to_uci(), "g1f3");
  EXPECT_EQ(std::ranges::distance(list), 1);
}

TEST(MoveListTest, HoldsUpToItsCapacity) {
  MoveList list;

  fill_to_capacity(list);

  EXPECT_EQ(list.size(), MoveList::MAX_MOVE_COUNT);
  EXPECT_EQ(std::ranges::distance(list), static_cast<std::ptrdiff_t>(MoveList::MAX_MOVE_COUNT));
  EXPECT_EQ(list[MoveList::MAX_MOVE_COUNT - 1].from(), Square(63));
}

TEST(MoveListTest, RangeForVisitsTheMovesInOrder) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(D2, D4));
  list.push_back(Move::make(C2, C4));

  std::vector<std::string> visited;
  for (const Move& move : list) {
    visited.push_back(move.to_uci());
  }

  EXPECT_EQ(visited, (std::vector<std::string>{"e2e4", "d2d4", "c2c4"}));
}

TEST(MoveListTest, NonConstIterationModifiesTheMoves) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(D2, D4));

  for (Move& move : list) {
    move = Move::make(move.from(), move.to(), true);
  }

  EXPECT_TRUE(std::ranges::all_of(list, [](const Move& move) { return move.is_capture(); }));
}

TEST(MoveListTest, WorksWithRangesAlgorithms) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(D4, E5, true));
  list.push_back(Move::make(G1, F3));
  list.push_back(Move::make(B5, C6, true));

  const auto is_g1f3 = [](const Move& move) { return move.to_uci() == "g1f3"; };
  EXPECT_EQ(std::distance(list.begin(), std::ranges::find_if(list, is_g1f3)), 2);

  EXPECT_EQ(std::ranges::count_if(list, [](const Move& move) { return move.is_capture(); }), 2);
}

TEST(MoveListTest, CanBeSorted) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  list.push_back(Move::make(D4, E5, true));
  list.push_back(Move::make(G1, F3));
  list.push_back(Move::make(B5, C6, true));

  // Captures first, as move ordering does
  std::ranges::stable_sort(list,
                           [](const Move& lhs, const Move& rhs) { return lhs.is_capture() && !rhs.is_capture(); });

  ASSERT_EQ(list.size(), 4U);
  EXPECT_EQ(list[0].to_uci(), "d4e5");
  EXPECT_EQ(list[1].to_uci(), "b5c6");
  EXPECT_EQ(list[2].to_uci(), "e2e4");
  EXPECT_EQ(list[3].to_uci(), "g1f3");
}

TEST(MoveListTest, CopyIsIndependent) {
  MoveList original;
  original.push_back(Move::make(E2, E4));
  original.push_back(Move::make(D2, D4));

  MoveList copy = original;
  copy.push_back(Move::make(C2, C4));
  copy[0] = Move::make(G1, F3);

  ASSERT_EQ(original.size(), 2U);
  EXPECT_EQ(original[0].to_uci(), "e2e4");
  ASSERT_EQ(copy.size(), 3U);
  EXPECT_EQ(copy[0].to_uci(), "g1f3");
  EXPECT_EQ(copy[1].to_uci(), "d2d4");
}

TEST(MoveListDeathTest, PushBackAssertsWhenFull) {
  MoveList list;
  fill_to_capacity(list);

  EXPECT_ASSERTION_FAILURE(list.push_back(Move::make(E2, E4)), "Assertion.*m_size < MAX_MOVE_COUNT");
}

TEST(MoveListDeathTest, EmplaceBackAssertsWhenFull) {
  MoveList list;
  fill_to_capacity(list);

  EXPECT_ASSERTION_FAILURE(list.emplace_back(Move::make(E2, E4)), "Assertion.*m_size < MAX_MOVE_COUNT");
}

// emplace_back() is a template, so each set of argument types compiles to its own function, with its own copy of the
// assert. Coverage counts the failure branch of each copy separately. The test above covers emplace_back(Move); the two
// below cover emplace_back(Square, Square, Flag) and emplace_back(), which other tests of this file call.
TEST(MoveListDeathTest, EmplaceBackFromSquaresAssertsWhenFull) {
  MoveList list;
  fill_to_capacity(list);

  EXPECT_ASSERTION_FAILURE(list.emplace_back(E2, E4, Move::Flag::QUIET), "Assertion.*m_size < MAX_MOVE_COUNT");
}

TEST(MoveListDeathTest, EmplaceBackOfADefaultMoveAssertsWhenFull) {
  MoveList list;
  fill_to_capacity(list);

  EXPECT_ASSERTION_FAILURE(list.emplace_back(), "Assertion.*m_size < MAX_MOVE_COUNT");
}

TEST(MoveListDeathTest, IndexOperatorAssertsPastTheSize) {
  MoveList list;
  list.push_back(Move::make(E2, E4));

  // Within the capacity, but past the size: the storage there holds no move of the list
  EXPECT_ASSERTION_FAILURE(std::ignore = list[1], "Assertion.*idx < m_size");
}

TEST(MoveListDeathTest, ConstIndexOperatorAssertsPastTheSize) {
  MoveList list;
  list.push_back(Move::make(E2, E4));
  const MoveList& const_list = list;

  EXPECT_ASSERTION_FAILURE(std::ignore = const_list[1], "Assertion.*idx < m_size");
}

TEST(MoveListDeathTest, FrontAssertsWhenEmpty) {
  const MoveList list;

  EXPECT_ASSERTION_FAILURE(std::ignore = list.front(), "Assertion.*m_size > 0");
}

TEST(MoveListDeathTest, BackAssertsWhenEmpty) {
  const MoveList list;

  EXPECT_ASSERTION_FAILURE(std::ignore = list.back(), "Assertion.*m_size > 0");
}

}  // namespace bitbishop::testing
