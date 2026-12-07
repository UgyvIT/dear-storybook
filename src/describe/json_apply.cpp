#include <algorithm>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/strings.h"
#include "dsb/base/suggest.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/json_codec.h"

#include "json_decode.h"
#include "json_same.h"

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
  const std::string hint = DidYouMean(key, names);
  message += hint.empty() ? std::format(" (fields: {})", Join(names, ", ")) : hint;
  return MakeError(ErrorCode::kInvalidArgument, std::move(message),
                   JsonPointerAppend(pointer, key));
}

// The JSON a member had before the call, inside the JSON of its group, list or optional as it
// was; null where there was none, such as for an element past the old end of a list.
const Json* Before(const Json* group, std::string_view key) {
  if (group == nullptr || !group->is_object()) {
    return nullptr;
  }
  const auto member = group->find(key);
  return member == group->end() ? nullptr : &*member;
}

const Json* Before(const Json* list, std::size_t index) {
  return list != nullptr && list->is_array() && index < list->size() ? &(*list)[index] : nullptr;
}

/// Walks the partial JSON alongside the field tree and writes every member it names. Each field
/// comes with its JSON from before the call, which a read-only field may be given again.
class Applier {
 public:
  Applier(ArgBuffers& buffers, ReadOnly read_only) : buffers_(&buffers), read_only_(read_only) {}

  Expected<void> ApplyMembers(std::vector<Field>& fields, const Json& object,
                              const std::string& pointer, const Json* before) {
    for (const auto& [key, value] : object.items()) {
      const auto match = std::ranges::find(fields, key, &Field::name);
      if (match == fields.end()) {
        return UnknownMember(fields, key, pointer);
      }
      if (auto applied = ApplyField(*match, value, Before(before, key)); !applied) {
        return applied;
      }
    }
    return {};
  }

 private:
  // A group is not checked as a whole: its members are read-only with it.
  Expected<void> ApplyField(Field& field, const Json& value, const Json* before) {
    if (field.meta.read_only && read_only_ == ReadOnly::kRefuse && field.kind != FieldKind::kGroup
        && !KeepsItsValue(field, value, before)) {
      return MakeError(ErrorCode::kInvalidArgument, std::format("'{}' is read-only", field.name),
                       field.path);
    }
    switch (field.kind) {
      case FieldKind::kGroup:
        if (!value.is_object()) {
          return detail::JsonTypeMismatch(field, "an object", value);
        }
        return ApplyMembers(field.children, value, field.path, before);
      case FieldKind::kOptional:
        return ApplyOptional(field, value, before);
      case FieldKind::kList:
        return ApplyList(field, value, before);
      default:
        return ApplyScalar(field, value);
    }
  }

  // Whether `value` is what a read-only field held before the call, or, where it held nothing,
  // as an element new to a list, what it holds now. A scalar compares by the value it reads as,
  // so that every form its kind takes will do: an enum's number, a colour without its alpha.
  static bool KeepsItsValue(const Field& field, const Json& value, const Json* before) {
    const Json held = before != nullptr ? *before : FieldToJson(field);
    if (detail::SameJson(value, held)) {  // a NaN given back too
      return true;
    }
    if (!IsScalarKind(field.kind)) {
      return false;
    }
    const Expected<FieldValue> given = detail::DecodeScalar(field, value);
    const Expected<FieldValue> kept = detail::DecodeScalar(field, held);
    return given && kept && *given == *kept;
  }

  Expected<void> ApplyScalar(const Field& field, const Json& value) {
    Expected<FieldValue> decoded = detail::DecodeScalar(field, value);
    if (!decoded) {
      return Unexpected(std::move(decoded).error());
    }
    return field.Set(*decoded, *buffers_);
  }

  Expected<void> ApplyOptional(Field& field, const Json& value, const Json* before) {
    const bool engage = !value.is_null();
    const bool engaged = field.ops->is_engaged(field);
    if (engage != engaged || field.children.empty() == engage) {
      field.ops->set_engaged(field, engage);
      field.ops->refresh_children(field, buffers_);
    }
    if (!engage) {
      return {};
    }
    // Engaged anew where it held a value, as in a rebuilt list element: its read-only members
    // get theirs back, as the element's own do.
    if (!engaged && before != nullptr && !before->is_null()) {
      if (auto restored = RestoreReadOnly(field.children.front(), before); !restored) {
        return restored;
      }
    }
    return ApplyField(field.children.front(), value, before);
  }

  Expected<void> ApplyList(Field& field, const Json& value, const Json* before) {
    if (!value.is_array()) {
      return detail::JsonTypeMismatch(field, "an array", value);
    }
    // Rebuild from value-initialized elements: the result does not depend on the old list,
    // and no element holding a view into ArgBuffers is moved by a reallocation.
    field.ops->resize(field, 0, *buffers_);
    field.ops->resize(field, value.size(), *buffers_);
    field.ops->refresh_children(field, buffers_);
    for (std::size_t i = 0; i < value.size(); ++i) {
      Field& element = field.children[i];
      if (auto restored = RestoreReadOnly(element, Before(before, i)); !restored) {
        return restored;
      }
      if (auto applied = ApplyField(element, value[i], Before(before, i)); !applied) {
        return applied;
      }
    }
    return {};
  }

  // Gives the read-only members of a rebuilt element the values they had at its index: one its
  // JSON leaves out stays as it was, as one it gives again does.
  Expected<void> RestoreReadOnly(Field& field, const Json* before) {
    if (read_only_ != ReadOnly::kRefuse || before == nullptr) {
      return {};
    }
    if (field.kind == FieldKind::kGroup) {
      for (Field& member : field.children) {
        if (auto restored = RestoreReadOnly(member, Before(before, member.name)); !restored) {
          return restored;
        }
      }
      return {};
    }
    return field.meta.read_only ? ApplyField(field, *before, before) : Expected<void>{};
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
  // What read-only fields may be given again: their values before this call.
  const Json before = read_only == ReadOnly::kRefuse ? ToJson(tree) : Json();
  return Applier(buffers, read_only).ApplyMembers(tree.fields, partial, "", &before);
}

}  // namespace dsb::describe
