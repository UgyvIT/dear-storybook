#include "dsb/harness/action_log.h"

#include <atomic>
#include <cstdint>
#include <utility>

#include "bounded_append.h"

namespace dsb::harness {
namespace {

std::uint64_t NextRun() noexcept {
  static std::atomic<std::uint64_t> last{0};
  return last.fetch_add(1, std::memory_order_relaxed) + 1;
}

}  // namespace

ActionLog::ActionLog() noexcept : run_(NextRun()) {}

void ActionLog::Add(ActionRecord record) {
  AppendBounded(records_, std::move(record), kMaxEntries, dropped_);
}

void ActionLog::Clear() noexcept {
  records_.clear();
  dropped_ = 0;
  run_ = NextRun();
}

}  // namespace dsb::harness
