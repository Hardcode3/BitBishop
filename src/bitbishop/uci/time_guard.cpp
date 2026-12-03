#include <atomic>
#include <bitbishop/uci/time_guard.hpp>
#include <chrono>
#include <mutex>

namespace bitbishop::uci {

TimeGuard::TimeGuard(std::atomic<bool>& stop_flag, std::chrono::steady_clock::duration timeout)
    : m_stop_flag(stop_flag), m_timeout(timeout) {
  m_worker = std::thread(&TimeGuard::start, this);
}

TimeGuard::~TimeGuard() { cancel(); }

void TimeGuard::start() {
  std::unique_lock<std::mutex> lock(m_mutex);

  const auto stop_predicate = [this] { return m_cancelled; };
  // NB: cv.wait_for() unlocks the mutex before going to sleep, letting cancel() use the lock.
  const bool was_interrupted = m_cv.wait_for(lock, m_timeout, stop_predicate);

  if (!was_interrupted) {
    this->m_stop_flag.store(true);
  }
}

void TimeGuard::cancel() {
  {
    const std::scoped_lock lock(m_mutex);
    m_cancelled = true;
  }
  m_cv.notify_one();

  // Always joinable: the constructor starts the thread, and the destructor is the only caller
  m_worker.join();
}

}  // namespace bitbishop::uci