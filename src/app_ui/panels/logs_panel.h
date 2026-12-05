#pragma once

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/assets/icons_lucide.h"
#include "dsb/base/log.h"
#include "dsb/harness/log_capture.h"

#include "panel.h"
#include "panels/feed.h"

namespace dsb::app_ui {

/// Which messages the Logs panel lists; the values index its level filter.
enum class LogFilter { kAll, kWarnings, kErrors };

/// Whether `filter` lets a message at `level` through: "Warnings" keeps warnings and the
/// errors above them, "Errors" errors alone.
[[nodiscard]] bool Passes(LogFilter filter, LogLevel level) noexcept;

/// The chip that names where a message came from: "imgui" (both ImGui usage errors and
/// failed asserts), "story" or "harness".
[[nodiscard]] std::string_view SourceChip(harness::LogSource source) noexcept;

/// The rows of the Logs panel for `entries` (oldest first, as the session keeps them): the runs
/// of identical messages that pass `filter`, newest first.
[[nodiscard]] std::vector<FeedRow> LogRows(std::span<const harness::LogEntry> entries,
                                           LogFilter filter);

/// The panel's list: the `rows` of `entries` (see LogRows), scrolling in the rest of the
/// window.
void DrawLogList(const Tokens& tokens, std::span<const harness::LogEntry> entries,
                 std::span<const FeedRow> rows);

/// The Logs panel: the messages the live story's session captured, newest first, each with a
/// level icon in its severity's colour, a source chip and the message, wrapped. A run of
/// identical messages (a story that warns every frame) is one row with a count. The level
/// filter narrows the list to warnings or errors.
class LogsPanel final : public Panel {
 public:
  [[nodiscard]] std::string_view Id() const override { return "logs"; }
  [[nodiscard]] std::string_view Title() const override { return "Logs"; }
  [[nodiscard]] char32_t Icon() const override { return icons::kScrollText; }
  void Draw(AppContext& app) override;

  [[nodiscard]] LogFilter Filter() const noexcept { return static_cast<LogFilter>(filter_); }
  /// Narrows the list as the level filter does: for opening the panel on the warnings, as a
  /// click on the status bar's warning count might.
  void SetFilter(LogFilter filter) noexcept { filter_ = static_cast<int>(filter); }

 private:
  std::array<std::string, 3> filter_labels_{"All", "Warnings", "Errors"};  // by LogFilter
  int filter_ = 0;  ///< A LogFilter, as the segmented control edits it.
};

}  // namespace dsb::app_ui
