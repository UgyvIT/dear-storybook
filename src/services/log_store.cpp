#include "dsb/services/log_store.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <numeric>
#include <string>
#include <utility>

namespace dsb::services {
namespace {

std::size_t IndexOf(LogLevel level) noexcept {
  return static_cast<std::size_t>(level);
}

}  // namespace

LogStore::LogStore(std::size_t capacity, std::shared_ptr<LogSink> next)
    : capacity_(std::max<std::size_t>(capacity, 1)), next_(std::move(next)) {}

void LogStore::Write(const LogRecord& record) {
  {
    const std::scoped_lock lock(mutex_);
    if (items_.size() == capacity_) {
      ++dropped_.at(IndexOf(items_.front().level));
      items_.pop_front();
    }
    items_.push_back({.sequence = next_sequence_++,
                      .level = record.level,
                      .category = std::string(record.category),
                      .message = std::string(record.message)});
  }
  if (next_) {
    next_->Write(record);
  }
}

LogsResult LogStore::Recent(const LogsQuery& query) const {
  const std::scoped_lock lock(mutex_);
  LogsResult result;
  result.dropped =
      std::accumulate(dropped_.begin() + static_cast<std::ptrdiff_t>(IndexOf(query.min_level)),
                      dropped_.end(), std::uint64_t{0});
  for (auto item = items_.rbegin(); item != items_.rend() && result.entries.size() < query.limit;
       ++item) {
    if (item->level >= query.min_level) {
      result.entries.push_back(*item);
    }
  }
  std::ranges::reverse(result.entries);
  return result;
}

}  // namespace dsb::services
