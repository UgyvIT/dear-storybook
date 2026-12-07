#include <algorithm>
#include <cstddef>
#include <format>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/base/suggest.h"

namespace dsb {

JsonObjectReader::JsonObjectReader(const Json& object, std::string pointer)
    : object_(&object), pointer_(std::move(pointer)) {}

Expected<JsonObjectReader> JsonObjectReader::Strict(const Json& object,
                                                    std::span<const std::string_view> known,
                                                    std::string pointer) {
  JsonObjectReader reader(object, std::move(pointer));
  if (Expected<void> valid = reader.RequireObject(); !valid) {
    return Unexpected(std::move(valid).error());
  }
  if (Expected<void> valid = reader.RejectUnknownKeys(known); !valid) {
    return Unexpected(std::move(valid).error());
  }
  return reader;
}

Expected<void> JsonObjectReader::RequireObject() const {
  if (!object_->is_object()) {
    return MakeError(ErrorCode::kInvalidArgument,
                     std::format("Expected an object, got {}", JsonTypeName(*object_)),
                     pointer_.empty() ? std::string("/") : pointer_);
  }
  return {};
}

bool JsonObjectReader::Has(std::string_view key) const {
  return Find(key) != nullptr;
}

const Json* JsonObjectReader::Find(std::string_view key) const {
  if (!object_->is_object()) {
    return nullptr;
  }
  const auto it = object_->find(key);
  return it == object_->end() ? nullptr : &*it;
}

std::string JsonObjectReader::PointerTo(std::string_view key) const {
  return JsonPointerAppend(pointer_, key);
}

Unexpected<Error> JsonObjectReader::TypeError(std::string_view key, std::string_view expected,
                                              const Json& actual) const {
  return MakeError(ErrorCode::kInvalidArgument,
                   std::format("Expected {} for '{}', got {}", expected, key, JsonTypeName(actual)),
                   PointerTo(key));
}

Expected<std::string> JsonObjectReader::RequiredString(std::string_view key) const {
  if (Find(key) == nullptr) {
    return MakeError(ErrorCode::kInvalidArgument, std::format("Missing required '{}'", key),
                     PointerTo(key));
  }
  return String(key, {});
}

Expected<std::string> JsonObjectReader::String(std::string_view key, std::string fallback) const {
  const Json* value = Find(key);
  if (value == nullptr) {
    return fallback;
  }
  if (!value->is_string()) {
    return TypeError(key, "a string", *value);
  }
  return value->get<std::string>();
}

Expected<bool> JsonObjectReader::Bool(std::string_view key, bool fallback) const {
  const Json* value = Find(key);
  if (value == nullptr) {
    return fallback;
  }
  if (!value->is_boolean()) {
    return TypeError(key, "a boolean", *value);
  }
  return value->get<bool>();
}

Expected<long long> JsonObjectReader::Int(std::string_view key, long long fallback) const {
  const Json* value = Find(key);
  if (value == nullptr) {
    return fallback;
  }
  if (!value->is_number_integer()) {
    return TypeError(key, "an integer", *value);
  }
  // JSON reads integers past long long as unsigned, which get<long long> would wrap to a
  // negative value: they read as the largest, which a range check refuses as too large.
  constexpr auto kLargest = std::numeric_limits<long long>::max();
  if (value->is_number_unsigned()
      && value->get<unsigned long long>() > static_cast<unsigned long long>(kLargest)) {
    return kLargest;
  }
  return value->get<long long>();
}

Expected<double> JsonObjectReader::Number(std::string_view key, double fallback) const {
  const Json* value = Find(key);
  if (value == nullptr) {
    return fallback;
  }
  if (!value->is_number()) {
    return TypeError(key, "a number", *value);
  }
  return value->get<double>();
}

Expected<std::vector<std::string>> JsonObjectReader::StringArray(std::string_view key) const {
  const Json* value = Find(key);
  if (value == nullptr) {
    return std::vector<std::string>{};
  }
  if (!value->is_array()) {
    return TypeError(key, "an array of strings", *value);
  }
  std::vector<std::string> items;
  items.reserve(value->size());
  for (std::size_t i = 0; i < value->size(); ++i) {
    const Json& item = (*value)[i];
    if (!item.is_string()) {
      return MakeError(ErrorCode::kInvalidArgument,
                       std::format("Expected a string, got {}", JsonTypeName(item)),
                       JsonPointerAppend(PointerTo(key), std::to_string(i)));
    }
    items.push_back(item.get<std::string>());
  }
  return items;
}

Expected<void> JsonObjectReader::RejectUnknownKeys(std::span<const std::string_view> known) const {
  if (!object_->is_object()) {
    return {};
  }
  for (const auto& [key, value] : object_->items()) {
    if (std::ranges::find(known, std::string_view(key)) != known.end()) {
      continue;
    }
    std::string message = std::format("Unknown property '{}'", key);
    message += DidYouMean(key, known);
    return MakeError(ErrorCode::kInvalidArgument, std::move(message), PointerTo(key));
  }
  return {};
}

}  // namespace dsb
