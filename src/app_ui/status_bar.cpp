#include "status_bar.h"

#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "theme/color.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr float kSegmentGap = 16.0F;  // unscaled pixels between the right-hand readings
constexpr float kSwatchGap = 6.0F;

// One reading at the right end: its text, and what a click runs (empty: nothing).
struct Segment {
  std::string text{};
  TextTone tone = TextTone::kMuted;
  std::string_view command{};
  std::string tooltip{};
  std::optional<Rgba8> swatch{};  ///< A colour shown as a square before the text.
};

std::string StoryPath(const StoryEntry& story) {
  std::string spaced;
  for (const char c : story.Path()) {
    spaced += c == '/' ? std::string(" / ") : std::string(1, c);
  }
  return spaced;
}

// "1 warning", "3 warnings".
std::string Counted(int count, std::string_view one, std::string_view many) {
  return std::format("{} {}", count, count == 1 ? one : many);
}

std::string ModeSummary(const Mode& mode) {
  return std::format("{} · {} · {}%", mode.theme, mode.density, mode.scale_percent);
}

// The pointer's story pixel and its colour, as "x 12  y 30" and "#1E2A3B".
void AddProbe(const AppContext& app, std::vector<Segment>& segments) {
  if (!app.state->probe) {
    return;
  }
  const CanvasProbe& probe = *app.state->probe;
  segments.push_back({.text = std::format("x {}  y {}", probe.x, probe.y)});
  segments.push_back(
      {.text = std::format("#{:02X}{:02X}{:02X}", probe.color.r, probe.color.g, probe.color.b),
       .swatch = probe.color});
}

void AddFrameCost(const AppContext& app, bool timings, std::vector<Segment>& segments) {
  if (app.story->Session() == nullptr) {
    return;
  }
  const harness::FrameMetrics& metrics = app.story->Metrics();
  if (timings) {
    segments.push_back(
        {.text = std::format("{:.1f} ms", static_cast<double>(metrics.render_time_us) / 1000.0)});
  }
  segments.push_back({.text = Counted(metrics.vertices, "vertex", "vertices")});
  segments.push_back({.text = Counted(metrics.draw_commands, "draw call", "draw calls")});
  if (metrics.warnings > 0) {
    segments.push_back({.text = Counted(metrics.warnings, "warning", "warnings"),
                        .tone = TextTone::kWarning,
                        .command = "logs.show-warnings",
                        .tooltip = "Show the warnings in Logs"});
  }
}

std::vector<Segment> RightSegments(const AppContext& app, bool timings) {
  std::vector<Segment> segments;
  AddProbe(app, segments);
  AddFrameCost(app, timings, segments);
  if (timings) {
    segments.push_back(
        {.text = std::format("{:.0f} fps", static_cast<double>(ImGui::GetIO().Framerate))});
  }
  return segments;
}

float SegmentWidth(const Tokens& tokens, const Segment& segment) {
  const float swatch = segment.swatch ? ImGui::GetFontSize() + tokens.Px(kSwatchGap) : 0.0F;
  return swatch + ImGui::CalcTextSize(segment.text.c_str()).x;
}

void DrawSwatch(const Tokens& tokens, const Rgba8& color) {
  const float side = ImGui::GetFontSize();
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const ImVec2 max(min.x + side, min.y + side);
  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.AddRectFilled(min, max, IM_COL32(color.r, color.g, color.b, 255), tokens.Px(2.0F));
  list.AddRect(min, max, ToU32(tokens.colors->border_strong), tokens.Px(2.0F));
  ImGui::Dummy(ImVec2(side, side));
  ImGui::SameLine(0.0F, tokens.Px(kSwatchGap));
}

void DrawSegment(const AppContext& app, const Segment& segment) {
  const Tokens& tokens = *app.tokens;
  if (segment.swatch) {
    DrawSwatch(tokens, *segment.swatch);
  }
  if (segment.command.empty()) {
    Text(tokens, segment.text, segment.tone);
  } else if (ClickableText(tokens, segment.text, segment.tone, segment.tooltip)) {
    app.commands->Run(segment.command);
  }
}

}  // namespace

void DrawStatusBar(const AppContext& app, bool timings) {
  const Tokens& tokens = *app.tokens;
  const float right = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
  if (const StoryEntry* story = app.service->Stories().FindStory(app.state->selected_story_id)) {
    if (ClickableText(tokens, StoryPath(*story), TextTone::kSecondary, "Copy the story id")) {
      ImGui::SetClipboardText(story->id.c_str());
    }
    ImGui::SameLine(0.0F, tokens.Px(kSegmentGap));
    Text(tokens, ModeSummary(app.state->mode), TextTone::kMuted);
  } else {
    Text(tokens, "No story", TextTone::kMuted);
  }
  const std::vector<Segment> segments = RightSegments(app, timings);
  float width = 0.0F;
  for (const Segment& segment : segments) {
    width += SegmentWidth(tokens, segment) + tokens.Px(kSegmentGap);
  }
  ImGui::SameLine();
  ImGui::SetCursorPosX(right - width + tokens.Px(kSegmentGap));
  for (const Segment& segment : segments) {
    DrawSegment(app, segment);
    ImGui::SameLine(0.0F, tokens.Px(kSegmentGap));
  }
  ImGui::NewLine();
}

}  // namespace dsb::app_ui
