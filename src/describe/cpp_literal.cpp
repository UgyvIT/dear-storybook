#include "cpp_literal.h"

#include <cmath>
#include <cstdint>
#include <format>
#include <initializer_list>
#include <limits>
#include <string>
#include <variant>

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

}  // namespace

std::string CppStringLiteral(std::string_view text) {
  std::string literal = "\"";
  for (const char c : text) {
    const auto byte = static_cast<unsigned char>(c);
    switch (c) {
      case '"':
        literal += "\\\"";
        break;
      case '\\':
        literal += "\\\\";
        break;
      case '\n':
        literal += "\\n";
        break;
      case '\t':
        literal += "\\t";
        break;
      case '\r':
        literal += "\\r";
        break;
      default:
        if (byte < kFirstPrintable || byte == kDelete) {
          literal += std::format("\\{:03o}", byte);  // octal escapes stop after three digits
        } else {
          literal += c;
        }
    }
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
    case FieldKind::kString:
      return CppStringLiteral(std::get<std::string>(value));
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
