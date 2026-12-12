#include "cpp_literal.h"

#include <cmath>
#include <cstdint>
#include <format>
#include <initializer_list>
#include <limits>
#include <string>
#include <variant>

#include "dsb/base/utf8.h"
#include "dsb/describe/detail/float_format.h"
#include "dsb/describe/enum_traits.h"

namespace dsb::describe::detail {
namespace {

constexpr unsigned char kFirstPrintable = 0x20;
constexpr unsigned char kDelete = 0x7F;

std::string IntegerLiteral(std::int64_t value) {
  if (value == std::numeric_limits<std::int64_t>::min()) {
    return "(-9223372036854775807 - 1)";  // the positive literal would not fit
  }
  return std::to_string(value);
}

std::string UnsignedLiteral(std::uint64_t value) {
  const bool fits_signed =
      value <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
  return std::to_string(value) + (fits_signed ? "" : "ULL");
}

std::string EnumLiteral(const Field& field) {
  const auto value = std::get<std::int64_t>(field.Get());
  if (field.enum_info != nullptr) {
    if (const EnumEntry* entry = field.enum_info->FindByValue(value)) {
      return std::format("{}::{}", field.cpp_type, entry->name);
    }
  }
  return std::format("static_cast<{}>({})", field.cpp_type, IntegerLiteral(value));
}

std::string FloatComponents(std::initializer_list<float> components) {
  std::string text = "{";
  for (const float component : components) {
    if (text.size() > 1) {
      text += ", ";
    }
    text += CppFloatLiteral(static_cast<double>(component), "float");
  }
  return text + "}";
}

// Octal, as hexadecimal escapes do not stop: "\xE9a" is one character, "\351a" two.
std::string OctalEscape(char c) {
  return std::format("\\{:03o}", static_cast<unsigned char>(c));
}

void AppendAscii(std::string& literal, char c) {
  switch (c) {
    case '"':
      literal += "\\\"";
      return;
    case '\\':
      literal += "\\\\";
      return;
    case '\n':
      literal += "\\n";
      return;
    case '\t':
      literal += "\\t";
      return;
    case '\r':
      literal += "\\r";
      return;
    default:
      break;
  }
  const auto byte = static_cast<unsigned char>(c);
  literal += byte < kFirstPrintable || byte == kDelete ? OctalEscape(c) : std::string(1, c);
}

}  // namespace

std::string CppStringLiteral(std::string_view text) {
  std::string literal = "\"";
  while (!text.empty()) {
    const utf8::DecodedCodePoint decoded = utf8::DecodeOne(text);
    if (!decoded.valid) {
      // A byte of no UTF-8 sequence (Latin-1 text, binary data) keeps its value, and the
      // source file stays UTF-8.
      literal += OctalEscape(text.front());
    } else if (decoded.length == 1) {
      AppendAscii(literal, text.front());
    } else {
      literal += text.substr(0, decoded.length);
    }
    text.remove_prefix(decoded.length);
  }
  return literal + "\"";
}

std::string CppFloatLiteral(double value, std::string_view cpp_type) {
  const std::string_view type = cpp_type.empty() ? "double" : cpp_type;
  if (std::isnan(value)) {
    return std::format("std::numeric_limits<{}>::quiet_NaN()", type);
  }
  if (std::isinf(value)) {
    return std::format("{}std::numeric_limits<{}>::infinity()", value < 0 ? "-" : "", type);
  }
  const bool is_float = type == "float";
  std::string text = is_float ? FormatFloat(static_cast<float>(value)) : FormatDouble(value);
  if (text.find_first_of(".e") == std::string::npos) {
    text += ".0";
  }
  if (is_float) {
    text += 'f';
  } else if (type == "long double") {
    text += 'L';
  }
  return text;
}

std::string CppScalarLiteral(const Field& field) {
  const FieldValue value = field.Get();
  switch (field.kind) {
    case FieldKind::kBool:
      return std::get<bool>(value) ? "true" : "false";
    case FieldKind::kInt:
      return IntegerLiteral(std::get<std::int64_t>(value));
    case FieldKind::kUInt:
      return UnsignedLiteral(std::get<std::uint64_t>(value));
    case FieldKind::kFloat:
      return CppFloatLiteral(std::get<double>(value), field.cpp_type);
    case FieldKind::kEnum:
      return EnumLiteral(field);
    case FieldKind::kString: {
      // A literal makes a std::string or std::string_view up to its first NUL, where it would
      // end the text; given its length, it makes all of it. A const char* holds no NUL.
      const auto& text = std::get<std::string>(value);
      if (field.ops != nullptr && field.ops->text_expression != nullptr) {
        return field.ops->text_expression(CppStringLiteral(text));
      }
      const bool sized = field.cpp_type == "std::string" || field.cpp_type == "std::string_view";
      if (sized && text.find('\0') != std::string::npos) {
        return std::format("{}({}, {})", field.cpp_type, CppStringLiteral(text), text.size());
      }
      return CppStringLiteral(text);
    }
    case FieldKind::kColor: {
      const auto& c = std::get<Color4>(value);
      return FloatComponents({c.r, c.g, c.b, c.a});
    }
    case FieldKind::kVec2: {
      const auto& v = std::get<Vec2>(value);
      return FloatComponents({v.x, v.y});
    }
    case FieldKind::kGroup:
    case FieldKind::kOptional:
    case FieldKind::kList:
      break;
  }
  return "{}";
}

}  // namespace dsb::describe::detail
