#include <algorithm>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/json_codec.h"

#include "json_decode.h"

namespace dsb::describe {
namespace {

Unexpected<Error> UnknownMember(const std::vector<Field>& fields, std::string_view key,
                                const std::string& pointer) {
  std::vector<std::string_view> names;
  names.reserve(fields.size());
  for (const Field& field : fields) {
    names.emplace_back(field.name);
  }
  std::string message = std::format("Unknown field '{}'", key);
  if (const std::optional<std::string_view> closest = SuggestClosest(key, names)) {
    message += std::format("; did you mean '{}'?", *closest);
  } else {
    message += std::format(" (fields: {})", Join(names, ", "));
  }
  return MakeError(ErrorCode::kInvalidArgument, std::move(message),
                   JsonPointerAppend(pointer, key));
}

/// Walks the partial JSON alongside the field tree and writes every member it names.
class Applier {
 public:
  Applier(ArgBuffers& buffers, ReadOnly read_only) : buffers_(&buffers), read_only_(read_only) {}

  Expected<void> ApplyMembers(std::vector<Field>& fields, const Json& object,
                              const std::string& pointer) {
    for (const auto& [key, value] : object.items()) {
      const auto match = std::ranges::find(fields, key, &Field::name);
      if (match == fields.end()) {
        return UnknownMember(fields, key, pointer);
      }
      if (auto applied = ApplyField(*match, value); !applied) {
        return applied;
      }
    }
    return {};
  }

  Expected<void> ApplyField(Field& field, const Json& value) {
    if (field.meta.read_only && read_only_ == ReadOnly::kRefuse) {
      return MakeError(ErrorCode::kInvalidArgument, std::format("'{}' is read-only", field.name),
                       field.path);
    }
    switch (field.kind) {
      case FieldKind::kGroup:
        if (!value.is_object()) {
          return detail::JsonTypeMismatch(field, "an object", value);
        }
        return ApplyMembers(field.children, value, field.path);
      case FieldKind::kOptional:
        return ApplyOptional(field, value);
      case FieldKind::kList:
        return ApplyList(field, value);
      default:
        return ApplyScalar(field, value);
    }
  }

 private:
  Expected<void> ApplyScalar(const Field& field, const Json& value) {
    Expected<FieldValue> decoded = detail::DecodeScalar(field, value);
    if (!decoded) {
      return Unexpected(std::move(decoded).error());
    }
    return field.Set(*decoded, *buffers_);
  }

  Expected<void> ApplyOptional(Field& field, const Json& value) {
    const bool engage = !value.is_null();
    if (engage != field.ops->is_engaged(field) || field.children.empty() == engage) {
      field.ops->set_engaged(field, engage);
      field.ops->refresh_children(field, buffers_);
    }
    return engage ? ApplyField(field.children.front(), value) : Expected<void>{};
  }

  Expected<void> ApplyList(Field& field, const Json& value) {
    if (!value.is_array()) {
      return detail::JsonTypeMismatch(field, "an array", value);
    }
    // Rebuild from value-initialized elements: the result does not depend on the old list,
    // and no element holding a view into ArgBuffers is moved by a reallocation.
    field.ops->resize(field, 0, *buffers_);
    field.ops->resize(field, value.size(), *buffers_);
    field.ops->refresh_children(field, buffers_);
    for (std::size_t i = 0; i < value.size(); ++i) {
      if (auto applied = ApplyField(field.children[i], value[i]); !applied) {
        return applied;
      }
    }
    return {};
  }

  ArgBuffers* buffers_;
  ReadOnly read_only_;
};

}  // namespace

bool HasOverrides(const Json& partial) noexcept {
  return !partial.is_null() && !(partial.is_object() && partial.empty());
}

Expected<void> ApplyJson(FieldTree& tree, const Json& partial, ArgBuffers& buffers,
                         ReadOnly read_only) {
  if (!partial.is_object()) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("Args must be a JSON object, got {}", JsonTypeName(partial)), "");
  }
  return Applier(buffers, read_only).ApplyMembers(tree.fields, partial, "");
}

}  // namespace dsb::describe
