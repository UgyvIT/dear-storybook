#include "xml_escape.h"

#include <string>
#include <string_view>

#include "dsb/base/utf8.h"

namespace dsb::snapshot {
namespace {

bool IsAllowedInXml(char32_t code_point) noexcept {
  if (code_point < 0x20) {
    return code_point == U'\t' || code_point == U'\n' || code_point == U'\r';
  }
  return code_point != 0xFFFE && code_point != 0xFFFF;
}

// The reference for a character that must be escaped, or empty to copy it as is.
std::string_view Reference(char32_t code_point, bool attribute) noexcept {
  switch (code_point) {
    case U'&':
      return "&amp;";
    case U'<':
      return "&lt;";
    case U'>':
      return "&gt;";
    case U'"':
      return "&quot;";
    case U'\'':
      return "&#39;";  // &apos; is not an HTML 4 entity
    case U'\t':
      return attribute ? "&#9;" : "";
    case U'\n':
      return attribute ? "&#10;" : "";
    case U'\r':
      return "&#13;";  // parsers would fold a raw CR (LF) into LF
    default:
      return "";
  }
}

std::string Escape(std::string_view text, bool attribute) {
  std::string escaped;
  escaped.reserve(text.size());
  while (!text.empty()) {
    const utf8::DecodedCodePoint decoded = utf8::DecodeOne(text);
    if (!decoded.valid || !IsAllowedInXml(decoded.code_point)) {
      utf8::AppendEncoded(escaped, utf8::kReplacementCharacter);
    } else if (const std::string_view reference = Reference(decoded.code_point, attribute);
               !reference.empty()) {
      escaped += reference;
    } else {
      escaped += text.substr(0, decoded.length);
    }
    text.remove_prefix(decoded.length);
  }
  return escaped;
}

}  // namespace

std::string EscapeXmlText(std::string_view text) {
  return Escape(text, false);
}

std::string EscapeXmlAttribute(std::string_view text) {
  return Escape(text, true);
}

}  // namespace dsb::snapshot
