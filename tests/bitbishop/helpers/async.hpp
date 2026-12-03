#pragma once

#include <gtest/gtest.h>

#include <chrono>
#include <functional>
#include <sstream>
#include <string>
#include <thread>

namespace bitbishop::testing {

/** Default time given to the engine to write an expected output, or during which it must not write one. */
inline constexpr std::chrono::milliseconds DEFAULT_OUTPUT_TIMEOUT(500);

/**
 * @brief Wait until a condition becomes true or timeout expires.
 *
 * Polls the predicate periodically until it returns true or the timeout
 * is reached. Useful for synchronizing with asynchronous engine behavior.
 *
 * @param pred Condition to evaluate.
 * @param timeout Maximum duration to wait.
 * @return true if condition became true within timeout, false otherwise.
 */
inline bool wait_for(const std::function<bool()>& pred, std::chrono::milliseconds timeout = DEFAULT_OUTPUT_TIMEOUT) {
  constexpr std::chrono::milliseconds interval(10);  // Delay between successive checks
  const auto start = std::chrono::steady_clock::now();

  while (std::chrono::steady_clock::now() - start < timeout) {
    if (pred()) {
      return true;
    }
    std::this_thread::sleep_for(interval);
  }
  return pred();
}

/**
 * @brief Asserts that @p token shows up in @p output within @p timeout.
 */
inline void assert_output_contains(const std::stringstream& output, const std::string& token,
                                   std::chrono::milliseconds timeout = DEFAULT_OUTPUT_TIMEOUT) {
  ASSERT_TRUE(wait_for([&] { return output.str().contains(token); }, timeout))
      << "Expected output to contain: " << token << "\nActual output:\n"
      << output.str();
}

/**
 * @brief Asserts that @p token never shows up in @p output during the whole @p duration.
 *
 * @note This always waits for @p duration: the absence of an output can only be observed over time.
 */
inline void assert_output_not_contains(const std::stringstream& output, const std::string& token,
                                       std::chrono::milliseconds duration = DEFAULT_OUTPUT_TIMEOUT) {
  ASSERT_FALSE(wait_for([&] { return output.str().contains(token); }, duration))
      << "Expected output not to contain: " << token << "\nActual output:\n"
      << output.str();
}

}  // namespace bitbishop::testing
