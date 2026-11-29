/**
 * @file assertions.hpp
 * @brief Death tests of the assert() of the library: EXPECT_ASSERTION_FAILURE().
 */

#pragma once

#include <gtest/gtest.h>

#include <csignal>

#ifdef __LLVM_INSTR_PROFILE_GENERATE
// Defined by Clang in coverage builds. The LLVM coverage runtime, linked into these builds, provides this function,
// which writes the coverage profile of the process. It is declared by <profile/instr_prof_interface.h>, which some
// LLVM distributions do not install.
extern "C" int __llvm_profile_dump();
#endif

namespace bitbishop::testing {

/**
 * @brief In coverage builds, makes the process write its coverage profile when abort() is called.
 *
 * A failed assert() calls abort(), which kills the process without running its exit handlers. The LLVM coverage
 * runtime writes the coverage profile in such an exit handler: without this, the code run by the child process of a
 * death test would show up as uncovered. abort() kills the process as usual once the signal handler returns.
 */
inline void dump_coverage_on_abort() {
#ifdef __LLVM_INSTR_PROFILE_GENERATE
  std::signal(SIGABRT, [](int /*signal*/) { __llvm_profile_dump(); });
#endif
}

}  // namespace bitbishop::testing

/**
 * @brief Expects @p statement to fail an assert() whose message matches @p regex.
 *
 * The statement runs in a death test, a child process. Skips the test when assert() is compiled out (NDEBUG, as in
 * Release builds).
 */
#ifdef NDEBUG
#define EXPECT_ASSERTION_FAILURE(statement, regex) GTEST_SKIP() << "assert() is disabled (NDEBUG)"
#else
#define EXPECT_ASSERTION_FAILURE(statement, regex)      \
  EXPECT_DEATH(                                         \
      {                                                 \
        ::bitbishop::testing::dump_coverage_on_abort(); \
        statement;                                      \
      },                                                \
      regex)
#endif
