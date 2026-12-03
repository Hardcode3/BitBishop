#include <bitbishop/uci/uci_command_channel.hpp>
#include <chrono>
#include <functional>
#include <istream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace bitbishop::uci {

UciCommandChannel::UciCommandChannel(std::istream& input_stream) : input_stream(input_stream), state(nullptr) {}

UciCommandChannel::~UciCommandChannel() { stop(); }

// NOLINTNEXTLINE(performance-unnecessary-value-param): the reader thread owns a reference that keeps the state alive
void UciCommandChannel::reader_loop(std::istream& input_stream, std::shared_ptr<State> state) {
  std::string line;
  while (!state->stop_requested.load() && std::getline(input_stream, line)) {
    {
      const std::scoped_lock lock(state->lines_mutex);
      state->pending_lines.push_back(std::move(line));
    }
    state->lines_cv.notify_one();
  }

  state->eof_reached.store(true);
  state->lines_cv.notify_all();
}

void UciCommandChannel::start() {
  stop();

  auto new_state = std::make_shared<State>();
  std::thread new_reader(&UciCommandChannel::reader_loop, std::ref(input_stream), new_state);

  // Move values after being sure that thread construction is successful
  // avoiding successfully built state and failed thread.
  // Either state and thread are created successfully, or neither of them is.
  state = std::move(new_state);
  reader_thread = std::move(new_reader);
}

void UciCommandChannel::stop() {
  if (!state) {
    return;
  }

  state->stop_requested.store(true);
  state->lines_cv.notify_all();

  // start() creates the state and the reader thread together: the thread is joinable whenever there is a state
  if (state->eof_reached.load()) {
    reader_thread.join();
  } else {
    reader_thread.detach();
  }

  state.reset();
}

bool UciCommandChannel::wait_and_pop_line(std::string& line, std::chrono::milliseconds timeout) {
  if (!state) {
    return false;
  }

  std::unique_lock<std::mutex> lock(state->lines_mutex);
  state->lines_cv.wait_for(lock, timeout, [channel_state = state] {
    return !channel_state->pending_lines.empty() || channel_state->eof_reached.load();
  });

  if (state->pending_lines.empty()) {
    return false;
  }

  line = std::move(state->pending_lines.front());
  state->pending_lines.pop_front();
  return true;
}

bool UciCommandChannel::eof() const { return state && state->eof_reached.load(); }

}  // namespace bitbishop::uci