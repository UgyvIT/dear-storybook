#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <utility>
#include <variant>

#include <nlohmann/json.hpp>

#include "dsb/describe/detail/float_format.h"
#include "dsb/describe/enum_traits.h"
#include "dsb/describe/json_codec.h"

#include "json_same.h"

namespace dsb::describe {
namespace {

struct ValueToJson {
  Json operator()(std::monostate /*unused*/) const { return nullptr; }
  Json operator()(bool value) const { return value; }
  Json operator()(std::int64_t value) const { return value; }
  Json operator()(std::uint64_t value) const { return value; }
  Json operator()(double value) const { return value; }
  Json operator()(const std::string& value) const { return value; }
  Json operator()(const Color4& c) const {
    return Json::array({detail::ShortestFloat(c.r), detail::ShortestFloat(c.g),
                        detail::ShortestFloat(c.b), detail::ShortestFloat(c.a)});
  }
  Json operator()(const Vec2& v) const {
    return Json::array({detail::ShortestFloat(v.x), detail::ShortestFloat(v.y)});
  }
};

Json EnumToJson(const Field& field) {
  const auto value = std::get<std::int64_t>(field.Get());
  if (field.enum_info != nullptr) {
    if (const EnumEntry* entry = field.enum_info->FindByValue(value)) {
      return std::string(entry->name);
    }
  }
  return value;  // a combination of flags, or a value without an enumerator
}

Json MembersToJson(std::span<const Field> fields) {
  Json object = Json::object();
  for (const Field& field : fields) {
    object[field.name] = FieldToJson(field);
  }
  return object;
}

Json DiffMembers(std::span<const Field> current, std::span<const Field> defaults) {
  Json diff = Json::object();
  const std::size_t count = std::min(current.size(), defaults.size());
  for (std::size_t i = 0; i < count; ++i) {
    const Field& field = current[i];
    if (field.kind == FieldKind::kGroup) {
      Json nested = DiffMembers(field.children, defaults[i].children);
      if (!nested.empty()) {
        diff[field.name] = std::move(nested);
      }
      continue;
    }
    if (!SameFieldValue(field, defaults[i])) {
      diff[field.name] = FieldToJson(field);
    }
  }
  return diff;
}

}  // namespace

namespace detail {
namespace {

bool IsNan(const Json& value) {
  return value.is_number_float() && std::isnan(value.get<double>());
}

}  // namespace

bool SameJson(const Json& a, const Json& b) {
  if (IsNan(a) || IsNan(b)) {
    return IsNan(a) && IsNan(b);
  }
  if (a.is_array() && b.is_array()) {
    return a.size() == b.size()
           && std::equal(a.begin(), a.end(), b.begin(),
                         [](const Json& x, const Json& y) { return SameJson(x, y); });
  }
  if (a.is_object() && b.is_object()) {
    return a.size() == b.size() && std::ranges::all_of(a.items(), [&b](const auto& member) {
             const auto other = b.find(member.key());
             return other != b.end() && SameJson(member.value(), *other);
           });
  }
  return a == b;
}

}  // namespace detail

Json FieldToJson(const Field& field) {
  switch (field.kind) {
    case FieldKind::kGroup:
      return MembersToJson(field.children);
    case FieldKind::kOptional:
      return field.children.empty() ? Json(nullptr) : FieldToJson(field.children.front());
    case FieldKind::kList: {
      Json array = Json::array();
      for (const Field& element : field.children) {
        array.push_back(FieldToJson(element));
      }
      return array;
    }
    case FieldKind::kEnum:
      return EnumToJson(field);
    default:
      return std::visit(ValueToJson{}, field.Get());
  }
}

bool SameFieldValue(const Field& a, const Field& b) {
  return detail::SameJson(FieldToJson(a), FieldToJson(b));
}

Json ToJson(const FieldTree& tree) {
  return MembersToJson(tree.fields);
}

Json ToJsonDiff(const FieldTree& current, const FieldTree& defaults) {
  return DiffMembers(current.fields, defaults.fields);
}

}  // namespace dsb::describe
