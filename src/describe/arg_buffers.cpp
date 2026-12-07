#include "dsb/describe/arg_buffers.h"

#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace dsb::describe {

std::string_view ArgBuffers::StoreString(const void* member_address, std::string text) {
  std::unique_ptr<std::string>& slot = strings_[member_address];
  if (!slot) {
    slot = std::make_unique<std::string>();
  }
  *slot = std::move(text);
  return *slot;
}

const char* ArgBuffers::StoreCString(const void* member_address, std::string text) {
  return StoreString(member_address, std::move(text)).data();
}

void ArgBuffers::Clear() noexcept {
  strings_.clear();
  vectors_.clear();
}

}  // namespace dsb::describe
