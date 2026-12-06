#include "dsb/core/forced_state.h"

#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"

namespace dsb {
namespace {

constexpr std::string_view kNone = "none";

using Flag = bool ForcedState::*;
constexpr std::array<std::pair<std::string_view, Flag>, 6> kFlags{{
    {"hover", &ForcedState::hover},
    {"pressed", &ForcedState::pressed},
    {"focus", &ForcedState::focus},
    {"disabled", &ForcedState::disabled},
    {"loading", &ForcedState::loading},
    {"error", &ForcedState::error},
}};

std::vector<std::string_view> FlagNames() {
  std::vector<std::string_view> names;
  names.reserve(kFlags.size());
  for (const auto& [name, flag] : kFlags) {
    names.push_back(name);
  }
  return names;
}

}  // namespace

Expected<ForcedState> ParseForcedState(std::string_view text) {
  ForcedState state;
  for (const std::string_view part : Split(text, ',')) {
    const std::string_view word = Trim(part);
    if (word.empty() || EqualsIgnoreCaseAscii(word, kNone)) {
      continue;
    }
    const auto match = std::ranges::find_if(
        kFlags, [word](const auto& entry) { return EqualsIgnoreCaseAscii(entry.first, word); });
    if (match == kFlags.end()) {
      const std::vector<std::string_view> names = FlagNames();
      std::string message = std::format("Unknown state '{}'", word);
      if (const std::optional<std::string_view> closest = SuggestClosest(word, names)) {
        message += std::format("; did you mean '{}'?", *closest);
      }
      message += std::format(" (valid: {}, none)", Join(names, ", "));
      return MakeError(ErrorCode::kInvalidArgument, std::move(message), std::string(word));
    }
    state.*match->second = true;
  }
  return state;
}

std::string FormatForcedState(const ForcedState& state) {
  std::vector<std::string_view> names;
  for (const auto& [name, flag] : kFlags) {
    if (state.*flag) {
      names.push_back(name);
    }
  }
  return names.empty() ? std::string(kNone) : Join(names, ",");
}

}  // namespace dsb
