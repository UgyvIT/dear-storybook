#include "panels/cpp_lexemes.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>

namespace dsb::app_ui::cpp_lexemes {
namespace {

// Word lists, space-separated with a space at either end, so that a whole word is found as
// " word ".
constexpr std::string_view kKeywords =
    " alignas alignof auto break case catch class concept const consteval constexpr constinit"
    " const_cast continue co_await co_return co_yield decltype default delete do dynamic_cast"
    " else enum explicit export extern false for friend goto if inline mutable namespace new"
    " noexcept nullptr operator private protected public reinterpret_cast requires return"
    " sizeof static static_assert static_cast struct switch template this thread_local throw"
    " true try typedef typename union using virtual volatile while ";

// Lower-case type names; capitalised identifiers are types anyway.
constexpr std::string_view kTypes =
    " bool char char8_t char16_t char32_t double float int long short signed unsigned void"
    " wchar_t size_t ptrdiff_t int8_t int16_t int32_t int64_t uint8_t uint16_t uint32_t uint64_t"
    " string string_view vector array span optional ";

constexpr auto kStringPrefixes = std::to_array<std::string_view>({"u8", "u", "U", "L"});
constexpr auto kRawPrefixes = std::to_array<std::string_view>({"R", "u8R", "uR", "UR", "LR"});

constexpr std::size_t kMaxRawDelimiter = 16;  // the standard's limit

bool IsUpper(char c) noexcept {
  return c >= 'A' && c <= 'Z';
}

// Characters a raw string's delimiter may not hold.
bool IsBadDelimiterChar(char c) noexcept {
  return c == ' ' || c == ')' || c == '\\' || c == '\n' || c == '\t';
}

bool Contains(std::span<const std::string_view> words, std::string_view word) {
  return std::ranges::find(words, word) != words.end();
}

// Whether `word` is one of the space-separated `words` (see kKeywords).
bool IsOneOf(std::string_view words, std::string_view word) {
  if (word.empty()) {
    return false;
  }
  for (std::size_t at = words.find(word); at != std::string_view::npos;
       at = words.find(word, at + 1)) {
    if (words[at - 1] == ' ' && words[at + word.size()] == ' ') {
      return true;
    }
  }
  return false;
}

char At(std::string_view source, std::size_t index) noexcept {
  return index < source.size() ? source[index] : '\0';
}

}  // namespace

bool IsDigit(char c) noexcept {
  return c >= '0' && c <= '9';
}

bool IsSpace(char c) noexcept {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

bool IsIdentifierStart(char c) noexcept {
  return (c >= 'a' && c <= 'z') || IsUpper(c) || c == '_' || static_cast<unsigned char>(c) >= 0x80U;
}

bool IsIdentifierChar(char c) noexcept {
  return IsIdentifierStart(c) || IsDigit(c);
}

TokenClass ClassOfIdentifier(std::string_view word) {
  if (IsOneOf(kKeywords, word)) {
    return TokenClass::kKeyword;
  }
  if (IsOneOf(kTypes, word) || IsUpper(word.front())) {
    return TokenClass::kType;
  }
  return TokenClass::kPlain;
}

bool IsStringPrefix(std::string_view word) {
  return Contains(kStringPrefixes, word);
}

bool IsRawPrefix(std::string_view word) {
  return Contains(kRawPrefixes, word);
}

std::size_t LineEnd(std::string_view source, std::size_t from) noexcept {
  const std::size_t end = source.find('\n', from);
  return end == std::string_view::npos ? source.size() : end;
}

std::size_t QuotedEnd(std::string_view source, std::size_t open) noexcept {
  const char quote = source[open];
  for (std::size_t i = open + 1; i < source.size(); ++i) {
    if (source[i] == '\\') {
      ++i;
    } else if (source[i] == quote) {
      return i + 1;
    } else if (source[i] == '\n') {
      return i;
    }
  }
  return source.size();
}

std::size_t RawEnd(std::string_view source, std::size_t open) {
  const std::size_t paren = source.find('(', open + 1);
  const std::string_view delimiter = paren == std::string_view::npos
                                         ? std::string_view()
                                         : source.substr(open + 1, paren - open - 1);
  if (paren == std::string_view::npos || delimiter.size() > kMaxRawDelimiter
      || std::ranges::any_of(delimiter, IsBadDelimiterChar)) {
    return QuotedEnd(source, open);
  }
  std::string closing(")");
  closing.append(delimiter);
  closing += '"';
  const std::size_t close = source.find(closing, paren + 1);
  return close == std::string_view::npos ? source.size() : close + closing.size();
}

std::size_t NumberEnd(std::string_view source, std::size_t start) noexcept {
  const bool hex =
      At(source, start) == '0' && (At(source, start + 1) == 'x' || At(source, start + 1) == 'X');
  std::size_t i = start + 1;
  while (i < source.size()) {
    const char c = source[i];
    const char previous = source[i - 1];
    const bool exponent =
        hex ? (previous == 'p' || previous == 'P') : (previous == 'e' || previous == 'E');
    if (IsIdentifierChar(c) || c == '.' || (c == '\'' && IsIdentifierChar(At(source, i + 1)))
        || ((c == '+' || c == '-') && exponent)) {
      ++i;
    } else {
      break;
    }
  }
  return i;
}

}  // namespace dsb::app_ui::cpp_lexemes
