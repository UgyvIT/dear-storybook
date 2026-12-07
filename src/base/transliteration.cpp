#include "transliteration.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

namespace dsb::detail {
namespace {

// U+00C0 .. U+00FF. U+00D7 (multiplication sign) reads as "x"; U+00F7 (division) is a separator.
constexpr std::array<std::string_view, 64> kLatin1{
    "a", "a", "a", "a", "a", "a", "ae", "c", "e", "e", "e", "e", "i", "i", "i",  "i",   //
    "d", "n", "o", "o", "o", "o", "o",  "x", "o", "u", "u", "u", "u", "y", "th", "ss",  //
    "a", "a", "a", "a", "a", "a", "ae", "c", "e", "e", "e", "e", "i", "i", "i",  "i",   //
    "d", "n", "o", "o", "o", "o", "o",  "",  "o", "u", "u", "u", "u", "y", "th", "y"};

// U+0100 .. U+017F.
constexpr std::array<std::string_view, 128> kLatinExtendedA{
    "a", "a", "a",  "a",  "a", "a", "c", "c", "c", "c", "c", "c", "c", "c", "d", "d",  //
    "d", "d", "e",  "e",  "e", "e", "e", "e", "e", "e", "e", "e", "g", "g", "g", "g",  //
    "g", "g", "g",  "g",  "h", "h", "h", "h", "i", "i", "i", "i", "i", "i", "i", "i",  //
    "i", "i", "ij", "ij", "j", "j", "k", "k", "k", "l", "l", "l", "l", "l", "l", "l",  //
    "l", "l", "l",  "n",  "n", "n", "n", "n", "n", "n", "n", "n", "o", "o", "o", "o",  //
    "o", "o", "oe", "oe", "r", "r", "r", "r", "r", "r", "s", "s", "s", "s", "s", "s",  //
    "s", "s", "t",  "t",  "t", "t", "t", "t", "u", "u", "u", "u", "u", "u", "u", "u",  //
    "u", "u", "u",  "u",  "w", "w", "y", "y", "y", "z", "z", "z", "z", "z", "z", "s"};

// U+0410 .. U+042F, and identically U+0430 .. U+044F (the lower-case block).
constexpr std::array<std::string_view, 32> kCyrillic{
    "a", "b", "v", "g", "d", "e",  "zh", "z",  "i",  "y",    "k", "l", "m", "n", "o",  "p",
    "r", "s", "t", "u", "f", "kh", "ts", "ch", "sh", "shch", "",  "y", "",  "e", "yu", "ya"};

struct SparseEntry {
  char32_t code_point;
  std::string_view ascii;
};

// Sorted by code point for binary search.
constexpr std::array<SparseEntry, 22> kSparse{{
    {0x018F, "e"},  {0x0192, "f"}, {0x01A0, "o"},  {0x01A1, "o"},  {0x01AF, "u"},  {0x01B0, "u"},
    {0x0218, "s"},  {0x0219, "s"}, {0x021A, "t"},  {0x021B, "t"},  {0x0259, "e"},  {0x0401, "yo"},
    {0x0404, "ye"}, {0x0406, "i"}, {0x0407, "yi"}, {0x0451, "yo"}, {0x0454, "ye"}, {0x0456, "i"},
    {0x0457, "yi"}, {0x0490, "g"}, {0x0491, "g"},  {0x1E9E, "ss"},
}};

template <std::size_t N>
constexpr std::string_view Lookup(const std::array<std::string_view, N>& table, char32_t first,
                                  char32_t code_point) noexcept {
  return table[static_cast<std::size_t>(code_point - first)];
}

}  // namespace

std::string_view TransliterateLower(char32_t code_point) noexcept {
  if (code_point >= 0x00C0 && code_point <= 0x00FF) {
    return Lookup(kLatin1, 0x00C0, code_point);
  }
  if (code_point >= 0x0100 && code_point <= 0x017F) {
    return Lookup(kLatinExtendedA, 0x0100, code_point);
  }
  if (code_point >= 0x0410 && code_point <= 0x044F) {
    return Lookup(kCyrillic, code_point >= 0x0430 ? 0x0430 : 0x0410, code_point);
  }
  // An iterator, not a pointer: libc++ (macOS, the web build) wraps std::array's iterators.
  const auto it = std::ranges::lower_bound(kSparse, code_point, {}, &SparseEntry::code_point);
  if (it != kSparse.end() && it->code_point == code_point) {
    return it->ascii;
  }
  return {};
}

}  // namespace dsb::detail
