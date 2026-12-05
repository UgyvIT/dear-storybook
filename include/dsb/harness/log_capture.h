#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/log.h"

namespace dsb::harness {

/// Where a captured message came from.
enum class LogSource {
  kImGuiError,   ///< A recoverable ImGui usage error (IM_ASSERT_USER_ERROR), e.g. a missing PopID.
  kImGuiAssert,  ///< A failed IM_ASSERT; the frame was aborted.
  kStory,        ///< Ctx::Log from the story.
  kHarness,      ///< The harness itself.
};

/// "imgui-error", "imgui-assert", "story" or "harness".
[[nodiscard]] std::string_view LogSourceName(LogSource source) noexcept;

struct LogEntry {
  LogLevel level = LogLevel::kInfo;
  LogSource source = LogSource::kHarness;
  std::string message;
  int frame = 0;  ///< The session frame during which the message was logged.

  bool operator==(const LogEntry&) const = default;
};

/// The messages of one story session, oldest first. Bounded: beyond kMaxEntries the oldest
/// entries are dropped (and counted), so a story that logs every frame cannot grow a long GUI
/// session without limit. Per-level counts include dropped entries.
class LogCapture {
 public:
  static constexpr std::size_t kMaxEntries = 1000;

  void Add(LogLevel level, LogSource source, std::string message);
  /// The frame number stamped on subsequent entries.
  void SetFrame(int frame) noexcept { frame_ = frame; }

  [[nodiscard]] std::span<const LogEntry> Entries() const noexcept { return entries_; }
  /// How many messages at `level` or above were logged, dropped ones included.
  [[nodiscard]] std::size_t CountAtLeast(LogLevel level) const noexcept;
  [[nodiscard]] std::size_t Dropped() const noexcept { return dropped_; }
  void Clear() noexcept;

 private:
  std::vector<LogEntry> entries_;
  std::array<std::size_t, 5> counts_{};  // indexed by LogLevel
  std::size_t dropped_ = 0;
  int frame_ = 0;
};

}  // namespace dsb::harness
