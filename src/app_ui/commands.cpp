#include "commands.h"

#include <algorithm>
#include <functional>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace dsb::app_ui {

void CommandRegistry::Add(Command command) {
  if (command.id.empty()) {
    throw std::logic_error("A command needs an id");
  }
  if (!command.run) {
    throw std::logic_error("Command '" + command.id + "' has nothing to run");
  }
  if (Find(command.id) != nullptr) {
    throw std::logic_error("Command '" + command.id + "' is registered twice");
  }
  commands_.push_back(std::move(command));
}

const Command* CommandRegistry::Find(std::string_view id) const {
  const auto found = std::ranges::find(commands_, id, &Command::id);
  return found == commands_.end() ? nullptr : &*found;
}

bool CommandRegistry::IsEnabled(const Command& command) {
  return !command.enabled || command.enabled();
}

bool CommandRegistry::Run(std::string_view id) {  // NOLINT(readability-make-member-function-const)
  const Command* command = Find(id);
  if (command == nullptr || !IsEnabled(*command)) {
    return false;
  }
  // A copy, because the action may register commands and so move the one it belongs to.
  const std::function<void()> run = command->run;
  run();
  return true;
}

}  // namespace dsb::app_ui
