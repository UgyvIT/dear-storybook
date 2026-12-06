#include "fuzzy_match.h"

#include "dsb/base/utf8.h"

namespace dsb::app_ui {
namespace {

constexpr int kMatchScore = 1;
constexpr int kAdjacentBonus = 5;
constexpr int kWordStartBonus = 8;

constexpr char32_t Lower(char32_t c) noexcept {
  return (c >= U'A' && c <= U'Z') ? c - U'A' + U'a' : c;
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
  std::size_t next = 0;  // where the search for the next character starts, in bytes
  while (!query.empty()) {
    const utf8::DecodedCodePoint character = utf8::DecodeOne(query);
    query.remove_prefix(character.length);
    const char32_t wanted = Lower(character.code_point);
    std::size_t at = next;
    utf8::DecodedCodePoint found;
    for (; at < text.size(); at += found.length) {
      found = utf8::DecodeOne(text.substr(at));
      if (Lower(found.code_point) == wanted) {
        break;
      }
    }
    if (at >= text.size()) {
      return std::nullopt;
    }
    match.score += kMatchScore;
    if (!match.positions.empty() && match.positions.back() + 1 == at) {
      match.score += kAdjacentBonus;
    }
    if (StartsWord(text, at)) {
      match.score += kWordStartBonus;
    }
    for (std::size_t byte = at; byte < at + found.length; ++byte) {
      match.positions.push_back(byte);
    }
    next = at + found.length;
  }
  return match;
}

}  // namespace dsb::app_ui
