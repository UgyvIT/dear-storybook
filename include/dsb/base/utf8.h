#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace dsb::utf8 {

/// U+FFFD, substituted for every malformed sequence.
inline constexpr char32_t kReplacementCharacter = U'�';

/// One decoded code point and the number of bytes it occupied.
struct DecodedCodePoint {
  char32_t code_point = kReplacementCharacter;
  std::size_t length = 1;  ///< Always at least 1, so decoding loops make progress.
  bool valid = false;
};

/// Decodes the code point at the start of `text` (which must not be empty). Overlong forms,
/// surrogates, values above U+10FFFF and truncated sequences are invalid: they yield U+FFFD and
/// consume a single byte.
[[nodiscard]] DecodedCodePoint DecodeOne(std::string_view text) noexcept;

/// Decodes all of `text`, replacing malformed sequences with U+FFFD.
[[nodiscard]] std::u32string Decode(std::string_view text);

/// Appends the UTF-8 encoding of `code_point` (U+FFFD for surrogates and out-of-range values).
void AppendEncoded(std::string& out, char32_t code_point);

/// Encodes a sequence of code points as UTF-8.
[[nodiscard]] std::string Encode(std::u32string_view code_points);

/// True if `text` is well-formed UTF-8.
[[nodiscard]] bool IsValid(std::string_view text) noexcept;

/// The lower-case letter of `code_point` for the letters of Latin-1, Latin Extended-A (such as
/// Hungarian Ő and Ű), basic Greek and Cyrillic; any other code point as it is. Each maps to one
/// code point, never to several (as ß would to ss), for comparing names without regard to case;
/// a few capitals share their small letter with another, as İ and I share i.
[[nodiscard]] char32_t LowerLetter(char32_t code_point) noexcept;

/// Number of code points in `text` (malformed bytes count as one each).
[[nodiscard]] std::size_t CountCodePoints(std::string_view text) noexcept;

/// `text` cut to `max` code points (at least 1), the last of them an ellipsis; whole when it
/// has no more than `max`.
[[nodiscard]] std::string Shorten(std::string_view text, std::size_t max);

}  // namespace dsb::utf8
