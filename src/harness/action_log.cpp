#include "dsb/harness/action_log.h"

#include <utility>

namespace dsb::harness {
namespace {

// When full, this many of the oldest records go at once, so dropping costs amortized O(1).
constexpr std::size_t kDropChunk = ActionLog::kMaxEntries / 4;

}  // namespace

void ActionLog::Add(ActionRecord record) {
  if (records_.size() == kMaxEntries) {
    records_.erase(records_.begin(), records_.begin() + kDropChunk);
    dropped_ += kDropChunk;
  }
  records_.push_back(std::move(record));
}

void ActionLog::Clear() noexcept {
  records_.clear();
  dropped_ = 0;
}

}  // namespace dsb::harness
