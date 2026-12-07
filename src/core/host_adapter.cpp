#include "dsb/core/host_adapter.h"

#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace dsb {

HostAdapterSlot& HostAdapterSlot::Global() {
  static HostAdapterSlot slot;
  return slot;
}

void HostAdapterSlot::Register(std::string name, Factory factory) {
  const std::scoped_lock lock(mutex_);
  if (factory_) {
    conflicts_.push_back(std::move(name));
    return;
  }
  name_ = std::move(name);
  factory_ = std::move(factory);
}

std::unique_ptr<HostAdapter> HostAdapterSlot::Create() const {
  const std::scoped_lock lock(mutex_);
  return factory_ ? factory_() : nullptr;
}

std::string HostAdapterSlot::Name() const {
  const std::scoped_lock lock(mutex_);
  return name_;
}

std::vector<std::string> HostAdapterSlot::Conflicts() const {
  const std::scoped_lock lock(mutex_);
  return conflicts_;
}

}  // namespace dsb
