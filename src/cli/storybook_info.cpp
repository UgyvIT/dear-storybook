#include "dsb/cli/storybook_info.h"

#include <mutex>
#include <utility>

namespace dsb::cli {
namespace {

// Registrars run during static initialization, possibly from several translation units.
struct InfoSlot {
  std::mutex mutex;
  StorybookInfo info;
};

InfoSlot& Slot() {
  static InfoSlot slot;
  return slot;
}

}  // namespace

StorybookInfo CurrentStorybookInfo() {
  InfoSlot& slot = Slot();
  const std::scoped_lock lock(slot.mutex);
  return slot.info;
}

StorybookInfoRegistrar::StorybookInfoRegistrar(StorybookInfo info) {
  InfoSlot& slot = Slot();
  const std::scoped_lock lock(slot.mutex);
  slot.info = std::move(info);
}

}  // namespace dsb::cli
