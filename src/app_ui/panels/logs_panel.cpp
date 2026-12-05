#include "panels/logs_panel.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/harness/story_session.h"

#include "panels/feed.h"
#include "theme/color.h"
#include "widgets/badge.h"
#include "widgets/empty_state.h"
#include "widgets/scopes.h"
#include "widgets/segmented.h"

namespace dsb::app_ui {
namespace {

// Unscaled pixels.
constexpr float kRowPadding = 6.0F;  // above and below a row's text
constexpr float kInset = 6.0F;       // left and right of it
constexpr float kGap = 8.0F;

using harness::LogEntry;
using harness::LogSource;

struct LevelLook {
  char32_t icon = 0;
  ImVec4 color{};
};

// The icon and status colour of a level; debug and trace messages stay muted.
LevelLook LookOf(const Palette& p, LogLevel level) noexcept {
  switch (level) {
    case LogLevel::kError:
      return {.icon = icons::kCircleX, .color = p.danger};
    case LogLevel::kWarn:
      return {.icon = icons::kTriangleAlert, .color = p.warning};
    case LogLevel::kInfo:
      return {.icon = icons::kInfo, .color = p.info};
    case LogLevel::kDebug:
      return {.icon = icons::kBug, .color = p.text_muted};
    case LogLevel::kTrace:
      break;
  }
  return {.icon = icons::kCircleDot, .color = p.text_muted};
}

bool SameMessage(const LogEntry& a, const LogEntry& b) {
  return a.level == b.level && SourceChip(a.source) == SourceChip(b.source)
         && a.message == b.message;
}

// The widest source chip, so every message starts at the same x.
float ChipColumn(const Tokens& t) {
  float width = 0.0F;
  for (const LogSource source : {LogSource::kImGuiError, LogSource::kStory, LogSource::kHarness}) {
    width = std::max(width, BadgeSize(t, SourceChip(source)).x);
  }
  return width;
}

// The level's icon, centred on the first line of text, which is `line` high.
void DrawLevelIcon(ImDrawList& list, const Tokens& t, LogLevel level, ImVec2 line_min, float line) {
  const LevelLook look = LookOf(*t.colors, level);
  const FontScope font(t.fonts.regular, type_size::kIcon);
  const std::string glyph = assets::IconUtf8(look.icon);
  const ImVec2 size = ImGui::CalcTextSize(glyph.c_str());
  list.AddText(ImVec2(line_min.x, std::round(line_min.y + ((line - size.y) * 0.5F))),
               ToU32(look.color), glyph.c_str());
}

// One run of messages: icon, chip and count on its first line, the message wrapped beside
// them, a hairline under it.
void DrawRow(const Tokens& t, const LogEntry& entry, std::size_t count, float chip_width) {
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x;
  const ImVec2 line(min.x + t.Px(kInset), min.y + t.Px(kRowPadding));
  const float line_height = ImGui::GetTextLineHeight();
  DrawLevelIcon(list, t, entry.level, line, line_height);
  float x = line.x + t.Px(type_size::kIcon + kGap);
  const std::string_view chip = SourceChip(entry.source);
  const float chip_height = BadgeSize(t, chip).y;
  DrawBadge(list, ImVec2(x, std::round(line.y + ((line_height - chip_height) * 0.5F))), t, chip);
  x += chip_width + t.Px(kGap);
  float end = min.x + width - t.Px(kInset);
  const std::string repeats = RepeatLabel(count);
  if (!repeats.empty()) {
    const ImVec2 badge = BadgeSize(t, repeats);
    end -= badge.x;
    DrawBadge(list, ImVec2(end, std::round(line.y + ((line_height - badge.y) * 0.5F))), t, repeats);
    end -= t.Px(kGap);
  }
  ImGui::SetCursorScreenPos(ImVec2(x, line.y));
  ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + std::max(end - x, 1.0F));
  {
    const ColorScope color(ImGuiCol_Text, t.colors->text_primary);
    ImGui::TextUnformatted(entry.message.data(), entry.message.data() + entry.message.size());
  }
  ImGui::PopTextWrapPos();
  ImGui::Dummy(ImVec2(0.0F, t.Px(kRowPadding)));
  FeedSeparator(t, min.x, min.x + width, ImGui::GetCursorScreenPos().y - t.Px(1.0F));
}

EmptyStateContent EmptyContent(LogFilter filter) {
  switch (filter) {
    case LogFilter::kWarnings:
      return {.icon = icons::kScrollText,
              .title = "No warnings",
              .body = "The story has logged no warnings or errors."};
    case LogFilter::kErrors:
      return {.icon = icons::kScrollText,
              .title = "No errors",
              .body = "The story has logged no errors."};
    case LogFilter::kAll:
      break;
  }
  return {.icon = icons::kScrollText,
          .title = "No logs yet",
          .body = "Messages from the story, ImGui and the harness show up here."};
}

}  // namespace

bool Passes(LogFilter filter, LogLevel level) noexcept {
  switch (filter) {
    case LogFilter::kWarnings:
      return level >= LogLevel::kWarn;
    case LogFilter::kErrors:
      return level >= LogLevel::kError;
    case LogFilter::kAll:
      break;
  }
  return true;
}

std::vector<FeedRow> LogRows(std::span<const LogEntry> entries, LogFilter filter) {
  return FeedRows(
      entries, [filter](const LogEntry& entry) { return Passes(filter, entry.level); },
      SameMessage);
}

void DrawLogList(const Tokens& tokens, std::span<const LogEntry> entries,
                 std::span<const FeedRow> rows) {
  const float chip_width = ChipColumn(tokens);
  if (BeginFeedList("##logs")) {
    for (const FeedRow& row : rows) {
      DrawRow(tokens, entries[row.newest], row.count, chip_width);
    }
  }
  EndFeedList();
}

std::string_view SourceChip(LogSource source) noexcept {
  switch (source) {
    case LogSource::kImGuiError:
    case LogSource::kImGuiAssert:
      return "imgui";
    case LogSource::kStory:
      return "story";
    case LogSource::kHarness:
      break;
  }
  return "harness";
}

void LogsPanel::Draw(AppContext& app) {
  const Tokens& tokens = *app.tokens;
  const harness::StorySession* session = app.story->Session();
  if (session == nullptr) {
    static_cast<void>(EmptyState(tokens, {.icon = icons::kScrollText,
                                          .title = "No story selected",
                                          .body = "Pick a story in the sidebar to see its logs."}));
    return;
  }
  static_cast<void>(Segmented(tokens, "##level", filter_labels_, filter_));
  FeedToolbarRule(tokens);
  const std::span<const LogEntry> entries = session->Logs().Entries();
  const std::vector<FeedRow> rows = LogRows(entries, Filter());
  if (rows.empty()) {
    static_cast<void>(EmptyState(tokens, EmptyContent(Filter())));
    return;
  }
  DrawLogList(tokens, entries, rows);
}

}  // namespace dsb::app_ui
