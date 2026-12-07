#include "markdown/md_entities.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

#include "dsb/base/utf8.h"

namespace dsb::app_ui {
namespace {

// A named reference and the character it stands for.
struct Named {
  std::string_view name;
  char32_t code_point;
};

// The named references worth knowing in component docs; the full HTML table has over two
// thousand, nearly all of which nobody types in a doc comment.
constexpr std::array kNamed{
    Named{"amp", 0x26},     Named{"lt", 0x3C},       Named{"gt", 0x3E},      Named{"quot", 0x22},
    Named{"apos", 0x27},    Named{"nbsp", 0xA0},     Named{"copy", 0xA9},    Named{"reg", 0xAE},
    Named{"trade", 0x2122}, Named{"hellip", 0x2026}, Named{"mdash", 0x2014}, Named{"ndash", 0x2013},
    Named{"middot", 0xB7},  Named{"bull", 0x2022},   Named{"times", 0xD7},   Named{"divide", 0xF7},
    Named{"plusmn", 0xB1},  Named{"deg", 0xB0},      Named{"larr", 0x2190},  Named{"rarr", 0x2192},
    Named{"uarr", 0x2191},  Named{"darr", 0x2193},   Named{"le", 0x2264},    Named{"ge", 0x2265},
    Named{"ne", 0x2260},    Named{"laquo", 0xAB},    Named{"raquo", 0xBB},   Named{"lsquo", 0x2018},
    Named{"rsquo", 0x2019}, Named{"ldquo", 0x201C},  Named{"rdquo", 0x201D}, Named{"euro", 0x20AC},
    Named{"check", 0x2713},
};

// Beyond U+10FFFF: names no character.
constexpr std::uint32_t kNoCodePoint = 0x110000;

// "#169" or "#xA9", without the '&' and the ';'; nullopt when the digits do not parse.
std::optional<std::uint32_t> NumericValue(std::string_view body) {
  int base = 10;
  body.remove_prefix(1);  // '#'
  if (!body.empty() && (body.front() == 'x' || body.front() == 'X')) {
    base = 16;
    body.remove_prefix(1);
  }
  std::uint32_t value = 0;
  const auto [end, error] = std::from_chars(body.data(), body.data() + body.size(), value, base);
  if (body.empty() || error != std::errc() || end != body.data() + body.size()) {
    // Out of range still names no character; anything else is not a reference at all.
    return error == std::errc::result_out_of_range ? std::optional(kNoCodePoint) : std::nullopt;
  }
  return value;
}

}  // namespace

std::string DecodeEntity(std::string_view entity) {
  if (entity.size() < 3 || entity.front() != '&' || entity.back() != ';') {
    return std::string(entity);
  }
  const std::string_view body = entity.substr(1, entity.size() - 2);
  if (body.front() == '#') {
    const std::optional<std::uint32_t> value = NumericValue(body);
    if (!value) {
      return std::string(entity);
    }
    std::string text;
    // AppendEncoded turns surrogates and values beyond U+10FFFF into U+FFFD itself.
    utf8::AppendEncoded(text,
                        *value == 0 ? utf8::kReplacementCharacter : static_cast<char32_t>(*value));
    return text;
  }
  const auto named = std::ranges::find(kNamed, body, [](const Named& entry) { return entry.name; });
  if (named == kNamed.end()) {
    return std::string(entity);
  }
  std::string text;
  utf8::AppendEncoded(text, named->code_point);
  return text;
}

}  // namespace dsb::app_ui
