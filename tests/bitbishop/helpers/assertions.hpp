/**
 * @file assertions.hpp
 * @brief Test assertions that behave differently depending on the build:
 * - EXPECT_ASSERTION_FAILURE() tests that an assert() of the library fires. The sections below describe it.
 * - VALIDATE_CX() checks a constant expression at compile time, or at run time in coverage builds. It is described
 *   where it is defined, at the end of this file.
 *
 * ## What It Tests
 *
 * Some assert() of the library catch a misuse instead of a bug of the library itself: reading past the end of a
 * MoveList, or reverting a move on a board modified behind the back of the moves::Position that references it. A test
 * of such an assert() must check that the misuse makes the program stop, with the message of that assert().
 *
 * A failed assert() kills the whole process, so the test cannot run the misuse itself. It uses a GoogleTest death
 * test: GoogleTest runs the statement in a child process (fork() on Linux and macOS), and the test passes if that
 * child dies and its stderr matches a regular expression. The parent process survives and runs the other tests.
 *
 * ## Usage
 *
 * @code
 * TEST(PositionDeathTest, RevertMoveAssertsWhenBoardWasModifiedAfterTheMove) {
 *   Board board = Board::StartingPosition();
 *   moves::Position pos(board);
 *   pos.apply_move(Move::make_double_pawn_push(E2, E4));
 *   board.remove_piece(A2);
 *
 *   EXPECT_ASSERTION_FAILURE(pos.revert_move(), "Assertion.*get_zobrist_hash");
 * }
 * @endcode
 *
 * Three rules:
 * - **Name the test suite `*DeathTest`.** GoogleTest runs these suites before all the others. The child process is
 *   created by fork(), which copies only the calling thread: if another test had started threads, the child could
 *   inherit a mutex locked by a thread that no longer exists, and hang.
 * - **Write the regex as `"Assertion.*<part of the asserted expression>"`.** Each C library formats the message of
 *   assert() in its own way, but glibc, macOS and MSVC all write "Assertion" and the expression on one line. Write
 *   `.` in place of each parenthesis, as in `"king.Color::WHITE..count"`: on Windows, GoogleTest uses its own simple
 *   regex syntax, where parentheses are not groups.
 * - **Make it the last statement of the test.** In builds without assert(), the macro ends the test (see below).
 *
 * ## In Builds Without assert() (NDEBUG, Release Builds)
 *
 * NDEBUG compiles every assert() out, so no statement can fail one: the macro skips the test with GTEST_SKIP(). Like
 * any skip, it returns from the test function, so nothing written after it runs.
 *
 * ## Coverage of the Child Process
 *
 * **The problem.** LLVM source-based coverage counts the code that runs in counters held in the memory of the process.
 * The coverage runtime writes these counters to the profile file (`.profraw`) only when the process exits normally,
 * from an exit handler. A failed assert() calls abort(), which kills the process with the SIGABRT signal and runs no
 * exit handler. The counters of the child are lost, so the failure branch of the assert(), the code this test was
 * written for, shows up as uncovered although it ran.
 *
 * **The fix.** Before it runs the statement, the child installs a SIGABRT handler, dump_coverage_on_abort(), that
 * writes the counters with __llvm_profile_dump(). When the assert() fails:
 * 1. abort() raises SIGABRT, and the handler writes the counters. `LLVM_PROFILE_FILE` (CMakePresets.json) names the
 *    profile with `%m`, which makes every process of one test executable merge its counters into the same file: the
 *    child adds its counters to those of the parent instead of overwriting them.
 * 2. The handler returns, and abort() kills the process anyway: the death test sees the crash it expects.
 *
 * Only the child installs the handler: the parent, which runs the other tests, keeps the default behavior.
 *
 * **Limits, both harmless:**
 * - The child is a copy of the parent, so its counters also hold the code the parent ran before the fork, and the
 *   merge counts that code twice. The reports only show whether a line ran, not how many times.
 * - A signal handler should only call async-signal-safe functions, and __llvm_profile_dump() is not one: it writes
 *   files and allocates memory. This is unsafe only when the signal interrupts that kind of work in the middle, say
 *   inside malloc(). Here, SIGABRT comes from abort(), called by our own assert() in a single-threaded child: the
 *   signal never lands in the middle of such work.
 *
 * **When it is active.** Only in coverage builds, the only ones that link the coverage runtime: Clang defines
 * `__LLVM_INSTR_PROFILE_GENERATE` when it instruments the code (`-fprofile-instr-generate`). In the other builds,
 * dump_coverage_on_abort() does nothing.
 */

#pragma once

#include <gtest/gtest.h>

#include <csignal>

#ifdef __LLVM_INSTR_PROFILE_GENERATE
// Declares the function of the LLVM coverage runtime that writes the coverage counters of the process to its profile.
// Its own header, <profile/instr_prof_interface.h>, is missing from some LLVM packages, so this file declares it.
// Names that start with "__" are reserved for the compiler and its runtime: clang-tidy reports this one, but it is
// the name the runtime itself defines, so the declaration refers to the runtime and clashes with nothing.
extern "C" int __llvm_profile_dump();  // NOLINT(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp)
#endif

namespace bitbishop::testing {

/**
 * @brief In coverage builds, makes abort() write the coverage counters of the process before it dies.
 *
 * Called by EXPECT_ASSERTION_FAILURE() in the child process of the death test, just before the statement that fails
 * an assert(). See "Coverage of the Child Process" at the top of this file. Does nothing in the other builds.
 */
inline void dump_coverage_on_abort() {
#ifdef __LLVM_INSTR_PROFILE_GENERATE
  // Both results are ignored on purpose: if std::signal() cannot install the handler (SIG_ERR), or if the dump fails
  // (non-zero), the death test still passes; only the coverage of this child is lost.
  static_cast<void>(std::signal(SIGABRT, [](int /*signal*/) { static_cast<void>(__llvm_profile_dump()); }));
#endif
}

}  // namespace bitbishop::testing

/**
 * @brief Expects @p statement to fail an assert() whose message matches @p regex.
 *
 * @param statement Code that must fail an assert(), such as `pos.revert_move()`.
 * @param regex Regular expression the message of the assert() must match: see Usage at the top of this file.
 *
 * ## When assert() Is Enabled
 *
 * The macro expands to EXPECT_DEATH(), which runs a block in a child process. That block first calls
 * dump_coverage_on_abort(), then @p statement. The test fails if the child survives the statement (the assert() did
 * not fire) or if its message does not match @p regex. EXPECT_DEATH() rather than ASSERT_DEATH(): a failure is
 * reported, and the test goes on.
 *
 * ## When assert() Is Compiled Out (NDEBUG)
 *
 * The macro skips the test with GTEST_SKIP(). @p statement still appears, inside an `if constexpr (false)` block:
 * - **It never runs.** Without its assert(), the statement is the very misuse the assert() guards against, such as
 *   reading past the end of a MoveList: running it would be undefined behavior.
 * - **It is still compiled.** Outside a template, the compiler checks a discarded `if constexpr` branch like any
 *   code. The statement thus still compiles in Release builds, and the variables the test declares only to pass
 *   them to it stay used: without it, the compiler would warn that they are unused (-Wunused-variable).
 *
 * `do { ... } while (false)` runs its body once. It turns the two statements of the macro into one, ended by the
 * caller's semicolon like a function call. With braces alone, `{ ... };` is two statements, which breaks this code:
 * the `;` closes the `if`, and the `else` no longer has an `if` to attach to.
 *
 * @code
 * if (condition)
 *   EXPECT_ASSERTION_FAILURE(statement, regex);
 * else
 *   ...
 * @endcode
 */
// A macro, not a function: a function would receive the result of the statement, computed in the parent process.
// The macro pastes the statement itself into EXPECT_DEATH(), which runs it in the child. GTEST_SKIP() also needs a
// macro: it must return from the test function, not from a helper.
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#ifdef NDEBUG
// The do-while makes the macro a single statement: see "When assert() Is Compiled Out" above
// NOLINTBEGIN(cppcoreguidelines-avoid-do-while)
#define EXPECT_ASSERTION_FAILURE(statement, regex)   \
  do {                                               \
    if constexpr (false) {                           \
      statement;                                     \
    }                                                \
    GTEST_SKIP() << "assert() is disabled (NDEBUG)"; \
  } while (false)
// NOLINTEND(cppcoreguidelines-avoid-do-while)
#else
#define EXPECT_ASSERTION_FAILURE(statement, regex)      \
  EXPECT_DEATH(                                         \
      {                                                 \
        ::bitbishop::testing::dump_coverage_on_abort(); \
        statement;                                      \
      },                                                \
      regex)
#endif
// NOLINTEND(cppcoreguidelines-macro-usage)

/**
 * @brief Checks @p expr at compile time, or at run time in coverage builds.
 *
 * @param expr Boolean expression to check, such as `Hash{}.value() == 0ULL`.
 *
 * Tests use it on the CX_FN functions and CX_INLINE constants of the library (see bitbishop/config.hpp):
 * - **In coverage builds** (COVERAGE_BUILD), these are not constexpr, so that coverage can count them. The macro
 *   expands to EXPECT_TRUE(), which runs @p expr.
 * - **In the other builds**, they are constexpr. The macro expands to static_assert(), which also proves that @p expr
 *   is a constant expression: a false @p expr fails the build, not the test.
 *
 * It belongs to the tests rather than to bitbishop/config.hpp, so that no library header expands to a GoogleTest macro.
 */
#ifdef COVERAGE_BUILD
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): expands to a GoogleTest assertion, which is a macro
#define VALIDATE_CX(expr) EXPECT_TRUE(expr)
#else
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): static_assert cannot be wrapped in a function
#define VALIDATE_CX(expr) static_assert(expr)
#endif
