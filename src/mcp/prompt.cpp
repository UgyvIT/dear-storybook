#include "dsb/mcp/prompt.h"

#include <algorithm>
#include <format>
#include <string_view>
#include <utility>
#include <vector>

namespace dsb::mcp {
namespace {

Expected<void> CheckArguments(const Prompt& prompt) {
  for (auto it = prompt.arguments.begin(); it != prompt.arguments.end(); ++it) {
    if (it->name.empty()) {
      return MakeError(ErrorCode::kInvalidArgument,
                       std::format("Prompt '{}' has an argument without a name", prompt.name),
                       prompt.name);
    }
    if (std::ranges::find(prompt.arguments.begin(), it, it->name, &PromptArgument::name) != it) {
      return MakeError(
          ErrorCode::kInvalidArgument,
          std::format("Prompt '{}' declares the argument '{}' twice", prompt.name, it->name),
          prompt.name);
    }
  }
  return {};
}

}  // namespace

Expected<void> PromptRegistry::Add(Prompt prompt) {
  if (prompt.name.empty()) {
    return MakeError(ErrorCode::kInvalidArgument, "A prompt needs a name");
  }
  if (Find(prompt.name) != nullptr) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("A prompt named '{}' is already registered", prompt.name),
                     prompt.name);
  }
  if (!prompt.handler) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("Prompt '{}' has no handler", prompt.name), prompt.name);
  }
  if (Expected<void> arguments = CheckArguments(prompt); !arguments) {
    return arguments;
  }
  prompts_.push_back(std::move(prompt));
  return {};
}

const Prompt* PromptRegistry::Find(std::string_view name) const {
  const auto it = std::ranges::find(prompts_, name, &Prompt::name);
  return it == prompts_.end() ? nullptr : &*it;
}

std::vector<std::string_view> PromptRegistry::Names() const {
  std::vector<std::string_view> names;
  names.reserve(prompts_.size());
  for (const Prompt& prompt : prompts_) {
    names.emplace_back(prompt.name);
  }
  return names;
}

}  // namespace dsb::mcp
