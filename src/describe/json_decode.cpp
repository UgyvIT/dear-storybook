#include "json_decode.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"
#include "dsb/describe/color_text.h"
#include "dsb/describe/detail/float_format.h"
#include "dsb/describe/detail/scalar_ops.h"
#include "dsb/describe/enum_traits.h"

namespace dsb::describe::detail {
namespace {

constexpr double kTwoPow63 = 9223372036854775808.0;  // 2^63, exactly representable
constexpr double kTwoPow64 = 18446744073709551616.0;

bool IsIntegral(double value) {
  return std::isfinite(value) && std::trunc(value) == value;
}

Expected<FieldValue> DecodeInt(const Field& field, const Json& value) {
  if (value.is_number_unsigned()) {
    const auto unsigned_value = value.get<std::uint64_t>();
    if (unsigned_value > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())) {
      return OutOfRange(field, DumpJson(value));
    }
    return static_cast<std::int64_t>(unsigned_value);
  }
  if (value.is_number_integer()) {
    return value.get<std::int64_t>();
  }
  if (value.is_number_float()) {
    const auto number = value.get<double>();
    if (!IsIntegral(number)) {
      return JsonTypeMismatch(field, "an integer", value);
    }
    // -2^63 itself is refused: INT64_MIN parses as an integer, and a double that rounded to
    // -2^63 was written below it.
    if (number <= -kTwoPow63 || number >= kTwoPow63) {
      return OutOfRange(field, DumpJson(value));
    }
    return static_cast<std::int64_t>(number);
  }
  return JsonTypeMismatch(field, "an integer", value);
}

Expected<FieldValue> DecodeUInt(const Field& field, const Json& value) {
  if (value.is_number_unsigned()) {
    return value.get<std::uint64_t>();
  }
  // Parsed text holds a non-negative integer as unsigned, but JSON built in C++ holds an int
  // as signed whatever its sign.
  if (value.is_number_integer()) {
    const auto number = value.get<std::int64_t>();
    if (number < 0) {
      return OutOfRange(field, DumpJson(value));
    }
    return static_cast<std::uint64_t>(number);
  }
  if (value.is_number_float()) {
    const auto number = value.get<double>();
    if (!IsIntegral(number)) {
      return JsonTypeMismatch(field, "a non-negative integer", value);
    }
    if (number < 0.0 || number >= kTwoPow64) {
      return OutOfRange(field, DumpJson(value));
    }
    return static_cast<std::uint64_t>(number);
  }
  return JsonTypeMismatch(field, "a non-negative integer", value);
}

Expected<FieldValue> DecodeEnum(const Field& field, const Json& value) {
  constexpr std::string_view kExpected = "an enumerator name or its value";
  if (value.is_number()) {  // its value, integral as for an integer field: 3 or 3.0
    if (value.is_number_float() && !IsIntegral(value.get<double>())) {
      return JsonTypeMismatch(field, kExpected, value);
    }
    return DecodeInt(field, value);
  }
  if (!value.is_string() || field.enum_info == nullptr) {
    return JsonTypeMismatch(field, kExpected, value);
  }
  const auto name = value.get<std::string>();
  if (const EnumEntry* entry = field.enum_info->FindByName(name)) {
    return entry->value;
  }
  const std::vector<std::string_view> names = field.enum_info->Names();
  std::string message = std::format("'{}' has no enumerator '{}'", field.name, name);
  message += DidYouMean(name, names);
  message += std::format(" (one of: {})", Join(names, ", "));
  return MakeError(ErrorCode::kInvalidArgument, std::move(message), field.path);
}

// Reads `count` numbers from a JSON array into float components.
std::optional<std::vector<float>> ReadFloats(const Json& value, std::size_t min_count,
                                             std::size_t max_count) {
  if (!value.is_array() || value.size() < min_count || value.size() > max_count) {
    return std::nullopt;
  }
  std::vector<float> components;
  components.reserve(value.size());
  for (const Json& component : value) {
    if (!component.is_number()) {
      return std::nullopt;
    }
    const std::optional<float> number = detail::NarrowToFloat(component.get<double>());
    if (!number) {
      return std::nullopt;
    }
    components.push_back(*number);
  }
  return components;
}

Expected<FieldValue> DecodeColor(const Field& field, const Json& value) {
  constexpr std::string_view kExpected = "a colour ([r, g, b], [r, g, b, a] or \"#RRGGBB[AA]\")";
  if (value.is_string()) {
    if (const std::optional<Color4> color = ParseHexColor(value.get<std::string>())) {
      return *color;
    }
    return JsonTypeMismatch(field, kExpected, value);
  }
  const std::optional<std::vector<float>> c = ReadFloats(value, 3, 4);
  if (!c) {
    return JsonTypeMismatch(field, kExpected, value);
  }
  return Color4{(*c)[0], (*c)[1], (*c)[2], c->size() == 4 ? (*c)[3] : 1.0F};
}

Expected<FieldValue> DecodeVec2(const Field& field, const Json& value) {
  const std::optional<std::vector<float>> v = ReadFloats(value, 2, 2);
  if (!v) {
    return JsonTypeMismatch(field, "a vector [x, y]", value);
  }
  return Vec2{(*v)[0], (*v)[1]};
}

}  // namespace

Unexpected<Error> JsonTypeMismatch(const Field& field, std::string_view expected,
                                   const Json& actual) {
  std::string got(JsonTypeName(actual));
  if (actual.is_primitive() && !actual.is_null()) {
    got += " " + DumpJson(actual);
  }
  return MakeError(ErrorCode::kInvalidArgument,
                   std::format("'{}' expects {}, got {}", field.name, expected, got), field.path);
}

Expected<FieldValue> DecodeScalar(const Field& field, const Json& value) {
  switch (field.kind) {
    case FieldKind::kBool:
      if (value.is_boolean()) {
        return value.get<bool>();
      }
      return JsonTypeMismatch(field, "true or false", value);
    case FieldKind::kInt:
      return DecodeInt(field, value);
    case FieldKind::kUInt:
      return DecodeUInt(field, value);
    case FieldKind::kFloat:
      if (value.is_number()) {
        return value.get<double>();
      }
      return JsonTypeMismatch(field, "a number", value);
    case FieldKind::kEnum:
      return DecodeEnum(field, value);
    case FieldKind::kString:
      if (value.is_string()) {
        return value.get<std::string>();
      }
      return JsonTypeMismatch(field, "a string", value);
    case FieldKind::kColor:
      return DecodeColor(field, value);
    case FieldKind::kVec2:
      return DecodeVec2(field, value);
    case FieldKind::kGroup:
    case FieldKind::kOptional:
    case FieldKind::kList:
      break;
  }
  return MakeError(
      ErrorCode::kInternal,
      std::format("'{}' is a {} field, not a scalar", field.name, FieldKindName(field.kind)),
      field.path);
}

}  // namespace dsb::describe::detail
