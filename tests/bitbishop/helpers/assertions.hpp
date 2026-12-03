/**
 * @file assertions.hpp
 * @brief Death tests of the assert() of the library: EXPECT_ASSERTION_FAILURE().
 *
 * ## Why Death Tests
 *
 * Some assert() of the library catch a misuse, such as a board modified behind the back of the moves::Position that
 * references it. A death test checks that such an assert() really fires: GoogleTest runs the statement in a child
 * process, expects that process to die, and checks what it wrote on stderr.
 *
 * ## Why Their Coverage Gets Lost
 *
 * LLVM source-based coverage counts the executed code in memory, in counters of the process. The coverage runtime
 * only writes these counters to the profile (the `.profraw` file named by `LLVM_PROFILE_FILE`) when the process
 * exits normally, from an exit handler.
 *
 * A failed assert() calls abort(), which kills the process with the SIGABRT signal, without running the exit
 * handlers. So the child process of a death test dies with its counters: the failure path of the assert(), the very
 * code the test was written for, shows up as uncovered in the reports, although the test runs it.
 *
 * ## How It Is Recovered
 *
 * Just before running the statement, the child process installs a SIGABRT handler that writes the counters with
 * __llvm_profile_dump(), a function of the LLVM coverage runtime. When the assert() fails:
 *
 * 1. abort() raises SIGABRT, and the handler writes the counters to the profile. The `%m` in `LLVM_PROFILE_FILE`
 *    (see CMakePresets.json) makes the processes of a test executable merge their counters into the same file, so
 *    the child adds its counters to those of the parent instead of overwriting them.
 * 2. The handler returns, and abort() kills the process anyway: the death test sees the expected crash.
 *
 * The handler only exists in the child process: the parent, which runs the rest of the tests, is not affected.
 *
 * Notes:
 * - The counters of the child also hold what the parent ran before the death test started, so some code is counted
 *   twice. Coverage reports only tell whether the code ran, so this does not matter.
 * - A signal handler should only call async-signal-safe functions, which __llvm_profile_dump() is not. Here, SIGABRT
 *   is raised by abort(), called by our own code in a single-threaded child: it never interrupts the coverage
 *   runtime or the memory allocator in the middle of an operation.
 *
 * ## When It Is Active
 *
 * Only in coverage builds: Clang defines `__LLVM_INSTR_PROFILE_GENERATE` when it instruments the code
 * (`-fprofile-instr-generate`), and only these builds link the coverage runtime. In the other builds,
 * dump_coverage_on_abort() does nothing, and the death tests run without it.
 *
 * In builds where assert() is compiled out (NDEBUG, as in Release builds), no statement can fail an assert():
 * EXPECT_ASSERTION_FAILURE() skips the test.
 *
 * ## Usage
 *
 * @code
 * TEST(PositionDeathTest, RevertMoveAssertsWhenBoardWasModifiedAfterTheMove) {
 *   Board board = Board::StartingPosition();
 *   moves::Position pos(board);
 *   pos.apply_move(Move::make(E2, E4));
 *   board.remove_piece(A2);
 *
 *   EXPECT_ASSERTION_FAILURE(pos.revert_move(), "Assertion.*get_zobrist_hash");
 * }
 * @endcode
 *
 * - The regex must match the message of the assert() on every platform. glibc, macOS and MSVC format it
 *   differently, but all of them write "Assertion" and the asserted expression on one line, hence
 *   `"Assertion.*<part of the expression>"`. Avoid parentheses: on Windows, GoogleTest uses its own simple regex
 *   syntax, without groups.
 * - Name the test suite `*DeathTest`: GoogleTest runs these suites first, before other tests start threads, which
 *   would make the fork() of the child process unsafe.
 */

#pragma once

#include <gtest/gtest.h>

#include <csignal>

#ifdef __LLVM_INSTR_PROFILE_GENERATE
// Function of the LLVM coverage runtime that writes the coverage profile of the process. It is declared by
// <profile/instr_prof_interface.h>, which some LLVM distributions do not install, hence this declaration, under the
// reserved name that the LLVM runtime gives it.
extern "C" int __llvm_profile_dump();  // NOLINT(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp)
#endif

namespace bitbishop::testing {

/**
 * @brief In coverage builds, makes the process write its coverage profile when abort() is called.
 *
 * Called in the child process of a death test, before the statement that fails an assert(): see the top of this
 * file for why. Does nothing in the other builds.
 */
inline void dump_coverage_on_abort() {
#ifdef __LLVM_INSTR_PROFILE_GENERATE
  // Failures are ignored: without the handler or the profile, only the coverage of this death test is lost
  static_cast<void>(std::signal(SIGABRT, [](int /*signal*/) { static_cast<void>(__llvm_profile_dump()); }));
#endif
}

}  // namespace bitbishop::testing

/**
 * @brief Expects @p statement to fail an assert() whose message matches @p regex.
 *
 * @param statement Code that must fail an assert(), such as `pos.revert_move()`.
 * @param regex Regular expression the message of the assert() must match (see Usage at the top of this file).
 *
 * ## When assert() Is Enabled
 *
 * The macro is a death test: EXPECT_DEATH() runs @p statement in a child process and expects that process to die
 * with a matching message. The child first calls dump_coverage_on_abort(), so that its coverage is kept.
 *
 * ## When assert() Is Compiled Out (NDEBUG, Release Builds)
 *
 * No assert() can fail, so the macro skips the test. @p statement is placed in an `if constexpr (false)` block:
 * the compiler checks it, but it never runs.
 *
 * - **Why it never runs:** without its assert(), the statement is the very misuse the assert() guards against,
 *   such as reading past the end of a MoveList. Running it would be undefined behavior.
 * - **Why it is still compiled:** a test often declares a variable only to pass it to the statement. If the macro
 *   dropped the statement, that variable would be unused, and the compiler would warn (-Wunused-variable).
 *
 * The block is wrapped in `do { ... } while (false)`. This loop runs exactly once and has no other purpose than
 * turning the macro into a single statement that ends with the caller's semicolon, like a function call. A plain
 * `{ ... }` block would break this code, as the `;` after the block would end the `if` and leave the `else` alone:
 *
 * @code
 * if (condition)
 *   EXPECT_ASSERTION_FAILURE(statement, regex);
 * else
 *   ...
 * @endcode
 */
// A macro, not a function: the statement must reach EXPECT_DEATH unevaluated, to run in the death test child process
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#ifdef NDEBUG
// The do-while turns the macro into a single statement, as explained above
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
