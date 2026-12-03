#include <bitbishop/uci/uci_command_registry.hpp>
#include <string>
#include <utility>
#include <vector>

namespace bitbishop::uci {

void UciCommandRegistry::register_handler(std::string command, Handler handler) {
  handlers.insert_or_assign(std::move(command), std::move(handler));
}

bool UciCommandRegistry::dispatch(const std::vector<std::string>& line) const {
  if (line.empty()) {
    return false;
  }

  const auto it = handlers.find(line.front());
  if (it == handlers.end()) {
    return false;
  }

  it->second(line);
  return true;
}

}  // namespace bitbishop::uci