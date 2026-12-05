#pragma once

#include <functional>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/mcp/content.h"

namespace dsb::mcp {

/// An argument a prompt accepts. Values are always strings.
struct PromptArgument {
  /// Name, unique within the prompt; the key in prompts/get's arguments.
  std::string name;
  /// Display name; left out when empty.
  std::string title{};
  /// What the argument means; left out when empty.
  std::string description{};
  /// prompts/get refuses a call without this argument.
  bool required = false;
};

/// One message of a rendered prompt.
struct PromptMessage {
  /// Who speaks the message.
  enum class Role { kUser, kAssistant };

  /// Who speaks the message.
  Role role = Role::kUser;
  /// What the message says or shows.
  ContentBlock content{};
};

/// What prompts/get returns.
struct PromptResult {
  /// Left out when empty.
  std::string description{};
  /// The conversation the prompt starts, in order.
  std::vector<PromptMessage> messages{};
};

/// The argument values of a prompts/get call by name; optional arguments may be absent.
using PromptArguments = std::map<std::string, std::string, std::less<>>;

/// Renders a prompt from its arguments, which the server has already checked: every
/// required argument is present and no unknown one is. kInvalidArgument and kNotFound errors
/// are reported as invalid params, any other error as an internal error.
using PromptHandler = std::function<Expected<PromptResult>(const PromptArguments& arguments)>;

/// A prompt template the server offers.
struct Prompt {
  /// Unique, non-empty name.
  std::string name;
  /// Display name; left out when empty.
  std::string title{};
  /// What the prompt is for; left out when empty.
  std::string description{};
  /// The arguments it accepts, in the order prompts/list reports them.
  std::vector<PromptArgument> arguments{};
  /// Renders the prompt; required.
  PromptHandler handler;
};

/// The prompts of a server, in registration order (prompts/list reports that order).
class PromptRegistry {
 public:
  /// Adds `prompt`. Fails with kInvalidArgument for an empty or duplicate name, a missing
  /// handler, or an argument whose name is empty or repeated.
  [[nodiscard]] Expected<void> Add(Prompt prompt);

  /// The prompt called `name`, or null.
  [[nodiscard]] const Prompt* Find(std::string_view name) const;

  /// Every prompt, in registration order.
  [[nodiscard]] std::span<const Prompt> Prompts() const noexcept { return prompts_; }

  /// The prompt names, in registration order.
  [[nodiscard]] std::vector<std::string_view> Names() const;

  /// Whether no prompt is registered (then the prompts capability is not offered).
  [[nodiscard]] bool Empty() const noexcept { return prompts_.empty(); }

 private:
  std::vector<Prompt> prompts_;
};

}  // namespace dsb::mcp
