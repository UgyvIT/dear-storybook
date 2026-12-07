#include "dsb/harness/log_capture.h"

#include <cstddef>
#include <iterator>
#include <numeric>
#include <string>
#include <string_view>
#include <utility>

#include "bounded_append.h"

namespace dsb::harness {
namespace {

std::size_t LevelIndex(LogLevel level) noexcept {
  return static_cast<std::size_t>(level);
}

}  // namespace

std::string_view LogSourceName(LogSource source) noexcept {
  switch (source) {
    case LogSource::kImGuiError:
      return "imgui-error";
    case LogSource::kImGuiAssert:
      return "imgui-assert";
    case LogSource::kStory:
      return "story";
    case LogSource::kHarness:
      return "harness";
  }
  return "harness";
}

void LogCapture::Add(LogLevel level, LogSource source, std::string message) {
  AppendBounded(entries_,
                {.level = level, .source = source, .message = std::move(message), .frame = frame_},
                kMaxEntries, dropped_);
  ++counts_.at(LevelIndex(level));
}

std::size_t LogCapture::CountAtLeast(LogLevel level) const noexcept {
  return std::accumulate(std::next(counts_.begin(), static_cast<std::ptrdiff_t>(LevelIndex(level))),
                         counts_.end(), std::size_t{0});
}

void LogCapture::Clear() noexcept {
  entries_.clear();
  counts_ = {};
  dropped_ = 0;
}

}  // namespace dsb::harness
