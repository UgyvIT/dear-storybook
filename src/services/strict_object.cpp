#include "strict_object.h"

#include <utility>

namespace dsb::services {

Expected<JsonObjectReader> ObjectAt(const Json& object, std::string pointer,
                                    std::span<const std::string_view> known) {
  JsonObjectReader reader(object, std::move(pointer));
  if (Expected<void> valid = reader.RequireObject(); !valid) {
    return Unexpected(std::move(valid).error());
  }
  if (Expected<void> valid = reader.RejectUnknownKeys(known); !valid) {
    return Unexpected(std::move(valid).error());
  }
  return reader;
}

}  // namespace dsb::services
