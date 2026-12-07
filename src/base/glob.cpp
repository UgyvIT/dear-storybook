#include "dsb/base/glob.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

#include "dsb/base/strings.h"
#include "dsb/base/utf8.h"

namespace dsb {
namespace {

constexpr char32_t FoldAscii(char32_t c) noexcept {
  return (c >= U'A' && c <= U'Z') ? c - U'A' + U'a' : c;
}

// Iterative wildcard matching with single-star backtracking: linear in the common case and
// O(pattern * text) in the worst case, without recursion.
bool Match(std::u32string_view pattern, std::u32string_view text) {
  std::size_t p = 0;
  std::size_t t = 0;
  std::size_t star = std::u32string_view::npos;
  std::size_t star_text = 0;

  // A star is a wildcard first, also where the text holds a star itself.
  while (t < text.size()) {
    if (p < pattern.size() && pattern[p] == U'*') {
      star = p++;
      star_text = t;
    } else if (p < pattern.size()
               && (pattern[p] == U'?' || FoldAscii(pattern[p]) == FoldAscii(text[t]))) {
      ++p;
      ++t;
    } else if (star != std::u32string_view::npos) {
      p = star + 1;
      t = ++star_text;
    } else {
      return false;
    }
  }
  while (p < pattern.size() && pattern[p] == U'*') {
    ++p;
  }
  return p == pattern.size();
}

}  // namespace

bool GlobMatch(std::string_view pattern, std::string_view text) {
  return Match(utf8::Decode(pattern), utf8::Decode(text));
}

bool GlobMatchAny(std::string_view patterns, std::string_view text) {
  if (Trim(patterns).empty()) {
    return true;
  }
  return std::ranges::any_of(Split(patterns, ','), [text](std::string_view pattern) {
    const std::string_view trimmed = Trim(pattern);
    return !trimmed.empty() && GlobMatch(trimmed, text);
  });
}

}  // namespace dsb
