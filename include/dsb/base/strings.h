#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dsb {

/// Splits `text` at every `separator`, keeping empty parts ("a,,b" -> {"a", "", "b"}).
/// The returned views point into `text`.
[[nodiscard]] std::vector<std::string_view> Split(std::string_view text, char separator);

/// Removes leading and trailing ASCII whitespace.
[[nodiscard]] std::string_view Trim(std::string_view text) noexcept;

/// Concatenates `parts` with `separator` between consecutive elements.
template <class Range>
[[nodiscard]] std::string Join(const Range& parts, std::string_view separator) {
  std::string joined;
  bool first = true;
  for (const auto& part : parts) {
    if (!first) {
      joined += separator;
    }
    joined += part;
    first = false;
  }
  return joined;
}

/// `c` upper-cased if it is an ASCII letter, else as it is. Unlike std::toupper it does not depend
/// on the C locale, which the GUI sets from the environment (in Turkish 'i' stays 'i').
[[nodiscard]] constexpr char UpperAscii(char c) noexcept {
  return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
}
/// Whether `c` is an ASCII digit, whatever the C locale.
[[nodiscard]] constexpr bool IsAsciiDigit(char c) noexcept {
  return c >= '0' && c <= '9';
}
/// Whether `c` is an ASCII letter or digit, whatever the C locale.
[[nodiscard]] constexpr bool IsAsciiAlnum(char c) noexcept {
  return IsAsciiDigit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
/// `c` lower-cased if it is an ASCII letter, else as it is.
[[nodiscard]] constexpr char LowerAscii(char c) noexcept {
  return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

/// The value of the hexadecimal digit `c`, in either case; empty for any other character.
[[nodiscard]] constexpr std::optional<int> HexDigitValue(char c) noexcept {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return std::nullopt;
}

/// Lower-cases ASCII letters; every other byte (including UTF-8 sequences) is kept as is.
[[nodiscard]] std::string ToLowerAscii(std::string_view text);

/// Upper-cases ASCII letters; every other byte (including UTF-8 sequences) is kept as is.
[[nodiscard]] std::string ToUpperAscii(std::string_view text);

/// Case-insensitive comparison for ASCII letters; other bytes must match exactly.
[[nodiscard]] bool EqualsIgnoreCaseAscii(std::string_view a, std::string_view b) noexcept;

/// Replaces every occurrence of `from` (which must not be empty) with `to`.
[[nodiscard]] std::string ReplaceAll(std::string_view text, std::string_view from,
                                     std::string_view to);

/// Parses the whole of `text` as a base-10 integer; nullopt on any extra character or overflow.
[[nodiscard]] std::optional<long long> ParseInt(std::string_view text) noexcept;

/// Parses the whole of `text` as a decimal floating-point number; nullopt otherwise, also for
/// "nan" and "inf" and for a number too large for a double.
[[nodiscard]] std::optional<double> ParseDouble(std::string_view text) noexcept;

}  // namespace dsb
