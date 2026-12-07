#include "dsb/core/mode_matrix.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/strings.h"

#include "mode_tokens.h"

namespace dsb {
namespace {

using detail::ModeAxis;
using detail::ModeToken;

constexpr std::size_t kAxisCount = static_cast<std::size_t>(ModeAxis::kMotion) + 1;

/// The alternatives of one expression, per axis in canonical order.
using Alternatives = std::array<std::vector<ModeToken>, kAxisCount>;

// The expressions that name a mode: a blank one, as in "light;", a stray ";;" or ",", would add
// the base mode, which nobody asked for.
std::vector<std::string_view> Expressions(std::span<const std::string> entries) {
  std::vector<std::string_view> expressions;
  for (const std::string& entry : entries) {
    for (const std::string_view part : Split(entry, ';')) {
      if (!IsBlankModeList(part)) {
        expressions.push_back(Trim(part));
      }
    }
  }
  return expressions;
}

Expected<void> AddTokens(Alternatives& alternatives, std::string_view list, std::string_view key,
                         const ModeSpace& space) {
  for (const std::string_view part : Split(list, ',')) {
    const std::string_view text = Trim(part);
    if (text.empty()) {
      continue;
    }
    // Axis lists are read with their axis forced, so "100" in --viewports is an error.
    const std::string token = key.empty() ? std::string(text) : std::format("{}={}", key, text);
    Expected<ModeToken> read = detail::ReadModeToken(token, space);
    if (!read) {
      return Unexpected(std::move(read).error());
    }
    std::vector<ModeToken>& axis = alternatives.at(static_cast<std::size_t>(read->axis));
    if (std::ranges::find(axis, *read) == axis.end()) {
      axis.push_back(std::move(*read));
    }
  }
  return {};
}

Expected<void> AddLists(Alternatives& alternatives, const ModeAxisLists& lists,
                        const ModeSpace& space) {
  for (const auto& [list, key] :
       {std::pair{&lists.themes, "theme"}, std::pair{&lists.accents, "accent"},
        std::pair{&lists.densities, "density"}, std::pair{&lists.locales, "locale"},
        std::pair{&lists.scales, "scale"}, std::pair{&lists.viewports, "viewport"}}) {
    if (auto added = AddTokens(alternatives, *list, key, space); !added) {
      return added;
    }
  }
  return {};
}

std::size_t CombinationCount(const Alternatives& alternatives) {
  std::size_t count = 1;
  for (const std::vector<ModeToken>& axis : alternatives) {
    count *= std::max<std::size_t>(axis.size(), 1);
    if (count > kMaxModeMatrixSize) {
      return count;  // large enough to reject; avoids overflow on absurd inputs
    }
  }
  return count;
}

// Appends the cartesian product of `alternatives` applied to `base`, last axis fastest.
void AppendProduct(const Alternatives& alternatives, const Mode& base, std::vector<Mode>& out) {
  std::vector<Mode> modes{base};
  for (const std::vector<ModeToken>& axis : alternatives) {
    if (axis.empty()) {
      continue;
    }
    std::vector<Mode> next;
    next.reserve(modes.size() * axis.size());
    for (const Mode& mode : modes) {
      for (const ModeToken& token : axis) {
        Mode combined = mode;
        detail::ApplyModeToken(token, combined);
        next.push_back(std::move(combined));
      }
    }
    modes = std::move(next);
  }
  for (Mode& mode : modes) {
    if (std::ranges::find(out, mode) == out.end()) {
      out.push_back(std::move(mode));
    }
  }
}

}  // namespace

bool IsBlankModeList(std::string_view list) {
  return std::ranges::all_of(Split(list, ','),
                             [](std::string_view token) { return Trim(token).empty(); });
}

Expected<std::vector<Mode>> ExpandModeMatrix(std::span<const std::string> expressions,
                                             const ModeSpace& space, const ModeAxisLists& lists,
                                             const Mode& base) {
  std::vector<std::string_view> parts = Expressions(expressions);
  if (parts.empty()) {
    parts.emplace_back();  // the axis lists alone still form one expression
  }
  std::vector<Mode> modes;
  for (const std::string_view expression : parts) {
    Alternatives alternatives;
    if (auto added = AddTokens(alternatives, expression, "", space); !added) {
      return Unexpected(std::move(added).error());
    }
    if (auto added = AddLists(alternatives, lists, space); !added) {
      return Unexpected(std::move(added).error());
    }
    if (const std::size_t count = CombinationCount(alternatives); count > kMaxModeMatrixSize) {
      const std::string what = expression.empty()
                                   ? std::string("The axis lists expand")
                                   : std::format("The mode matrix '{}' expands", expression);
      return MakeError(ErrorCode::kInvalidArgument,
                       std::format("{} to more than {} modes", what, kMaxModeMatrixSize),
                       std::string(expression));
    }
    AppendProduct(alternatives, base, modes);
    if (modes.size() > kMaxModeMatrixSize) {
      return MakeError(
          ErrorCode::kInvalidArgument,
          std::format("The mode matrix expands to more than {} modes", kMaxModeMatrixSize),
          std::string(expression));
    }
  }
  for (const Mode& mode : modes) {
    if (auto valid = ValidateMode(mode, space); !valid) {
      return Unexpected(std::move(valid).error());
    }
  }
  return modes;
}

Expected<std::vector<Mode>> ExpandModeMatrix(std::span<const std::string> expressions,
                                             const ModeSpace& space, const ModeAxisLists& lists) {
  return ExpandModeMatrix(expressions, space, lists, DefaultMode(space));
}

}  // namespace dsb
