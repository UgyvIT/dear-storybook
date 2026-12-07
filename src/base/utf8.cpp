#include "dsb/base/utf8.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace dsb::utf8 {
namespace {

constexpr char32_t kMaxCodePoint = 0x10FFFF;

constexpr bool IsSurrogate(char32_t code_point) noexcept {
  return code_point >= 0xD800 && code_point <= 0xDFFF;
}

struct LeadByte {
  std::size_t length;
  char32_t initial_bits;
  char32_t minimum;  // smallest code point that needs this length (overlong detection)
};

constexpr bool ClassifyLead(unsigned char lead, LeadByte& out) noexcept {
  if ((lead & 0xE0U) == 0xC0U) {
    out = {2, lead & 0x1FU, 0x80};
  } else if ((lead & 0xF0U) == 0xE0U) {
    out = {3, lead & 0x0FU, 0x800};
  } else if ((lead & 0xF8U) == 0xF0U) {
    out = {4, lead & 0x07U, 0x10000};
  } else {
    return false;  // a continuation byte or an invalid lead byte
  }
  return true;
}

// Latin Extended-A pairs each capital with its small letter: the capital comes first, on an even
// code point, except in the two runs where it is odd. A few letters there have no pair.
char32_t LowerLatinExtendedA(char32_t c) noexcept {
  if (c == U'\u0130') {
    return U'i';  // İ
  }
  if (c == U'\u0178') {
    return U'\u00FF';  // Ÿ
  }
  if (c == U'\u0131' || c == U'\u0138' || c == U'\u0149' || c == U'\u017F') {
    return c;  // ı, ĸ, ŉ, ſ: small letters without a capital here
  }
  const bool odd_capitals =
      (c >= U'\u0139' && c <= U'\u0148') || (c >= U'\u0179' && c <= U'\u017E');
  const bool capital = (c % 2 == 1) == odd_capitals;
  return capital ? c + 1 : c;
}

}  // namespace

DecodedCodePoint DecodeOne(std::string_view text) noexcept {
  const auto byte_at = [text](std::size_t i) { return static_cast<unsigned char>(text[i]); };
  const unsigned char lead = byte_at(0);
  if (lead < 0x80U) {
    return {lead, 1, true};
  }

  LeadByte info{};
  if (!ClassifyLead(lead, info) || text.size() < info.length) {
    return {};
  }

  char32_t code_point = info.initial_bits;
  for (std::size_t i = 1; i < info.length; ++i) {
    const unsigned char continuation = byte_at(i);
    if ((continuation & 0xC0U) != 0x80U) {
      return {};
    }
    code_point = (code_point << 6U) | (continuation & 0x3FU);
  }

  if (code_point < info.minimum || code_point > kMaxCodePoint || IsSurrogate(code_point)) {
    return {};
  }
  return {code_point, info.length, true};
}

std::u32string Decode(std::string_view text) {
  std::u32string code_points;
  code_points.reserve(text.size());
  while (!text.empty()) {
    const DecodedCodePoint decoded = DecodeOne(text);
    code_points.push_back(decoded.code_point);
    text.remove_prefix(decoded.length);
  }
  return code_points;
}

void AppendEncoded(std::string& out, char32_t code_point) {
  if (code_point > kMaxCodePoint || IsSurrogate(code_point)) {
    code_point = kReplacementCharacter;
  }
  const auto push = [&out](char32_t bits) { out.push_back(static_cast<char>(bits)); };
  if (code_point < 0x80) {
    push(code_point);
  } else if (code_point < 0x800) {
    push(0xC0U | (code_point >> 6U));
    push(0x80U | (code_point & 0x3FU));
  } else if (code_point < 0x10000) {
    push(0xE0U | (code_point >> 12U));
    push(0x80U | ((code_point >> 6U) & 0x3FU));
    push(0x80U | (code_point & 0x3FU));
  } else {
    push(0xF0U | (code_point >> 18U));
    push(0x80U | ((code_point >> 12U) & 0x3FU));
    push(0x80U | ((code_point >> 6U) & 0x3FU));
    push(0x80U | (code_point & 0x3FU));
  }
}

std::string Encode(std::u32string_view code_points) {
  std::string out;
  out.reserve(code_points.size());
  for (const char32_t code_point : code_points) {
    AppendEncoded(out, code_point);
  }
  return out;
}

bool IsValid(std::string_view text) noexcept {
  while (!text.empty()) {
    const DecodedCodePoint decoded = DecodeOne(text);
    if (!decoded.valid) {
      return false;
    }
    text.remove_prefix(decoded.length);
  }
  return true;
}

char32_t LowerLetter(char32_t c) noexcept {
  if (c >= U'A' && c <= U'Z') {
    return c + (U'a' - U'A');
  }
  if (c >= U'\u00C0' && c <= U'\u00DE' && c != U'\u00D7') {  // À to Þ, but not ×
    return c + 0x20;
  }
  if (c >= U'\u0100' && c <= U'\u017F') {
    return LowerLatinExtendedA(c);
  }
  if (c >= U'\u0391' && c <= U'\u03AB' && c != U'\u03A2') {  // Α to Ϋ, with a gap
    return c + 0x20;
  }
  if (c >= U'\u0410' && c <= U'\u042F') {  // А to Я
    return c + 0x20;
  }
  if (c >= U'\u0400' && c <= U'\u040F') {  // Ѐ to Џ
    return c + 0x50;
  }
  return c;
}

std::size_t CountCodePoints(std::string_view text) noexcept {
  std::size_t count = 0;
  while (!text.empty()) {
    text.remove_prefix(DecodeOne(text).length);
    ++count;
  }
  return count;
}

std::string Shorten(std::string_view text, std::size_t max) {
  if (CountCodePoints(text) <= max) {
    return std::string(text);
  }
  std::size_t offset = 0;
  for (std::size_t i = 0; i + 1 < max; ++i) {
    offset += DecodeOne(text.substr(offset)).length;
  }
  return std::string(text.substr(0, offset)) + "…";
}

}  // namespace dsb::utf8
