#include "fuzzy_match.h"

namespace dsb::app_ui {
namespace {

constexpr int kMatchScore = 1;
constexpr int kAdjacentBonus = 5;
constexpr int kWordStartBonus = 8;

constexpr char Lower(char c) noexcept {
  return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

constexpr bool IsSeparator(char c) noexcept {
  return c == ' ' || c == '/' || c == '-' || c == '_' || c == '.';
}

// Whether `text[index]` begins a word: the first character, one after a separator, or an
// upper-case letter after a lower-case one (camelCase).
bool StartsWord(std::string_view text, std::size_t index) {
  if (index == 0) {
    return true;
  }
  const char previous = text[index - 1];
  const char current = text[index];
  const bool camel = previous >= 'a' && previous <= 'z' && current >= 'A' && current <= 'Z';
  return IsSeparator(previous) || camel;
}

}  // namespace

std::optional<FuzzyMatch> MatchFuzzy(std::string_view query, std::string_view text) {
  FuzzyMatch match;
  std::size_t next = 0;
  for (const char wanted : query) {
    const char lowered = Lower(wanted);
    while (next < text.size() && Lower(text[next]) != lowered) {
      ++next;
    }
    if (next == text.size()) {
      return std::nullopt;
    }
    match.score += kMatchScore;
    if (!match.positions.empty() && match.positions.back() + 1 == next) {
      match.score += kAdjacentBonus;
    }
    if (StartsWord(text, next)) {
      match.score += kWordStartBonus;
    }
    match.positions.push_back(next);
    ++next;
  }
  return match;
}

}  // namespace dsb::app_ui
