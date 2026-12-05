#include "status_bar.h"

#include <format>
#include <string>
#include <vector>

#include <imgui.h>

#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

std::string StoryPath(const AppContext& app) {
  const StoryEntry* story = app.service->Stories().FindStory(app.state->selected_story_id);
  if (story == nullptr) {
    return "No story";
  }
  std::string path = story->Path();
  std::string spaced;
  for (const char c : path) {
    spaced += c == '/' ? std::string(" / ") : std::string(1, c);
  }
  return spaced;
}

std::string FrameCost(const AppContext& app, bool timings) {
  std::vector<std::string> parts;
  if (app.story->Session() != nullptr) {
    const harness::FrameMetrics& metrics = app.story->Metrics();
    if (timings) {
      parts.push_back(
          std::format("{:.1f} ms", static_cast<double>(metrics.render_time_us) / 1000.0));
    }
    parts.push_back(std::format("{} vertices", metrics.vertices));
    if (metrics.warnings > 0) {
      parts.push_back(std::format("{} warnings", metrics.warnings));
    }
  }
  if (timings) {
    parts.push_back(std::format("{:.0f} fps", static_cast<double>(ImGui::GetIO().Framerate)));
  }
  std::string cost;
  for (const std::string& part : parts) {
    cost += cost.empty() ? part : "  \u00B7  " + part;
  }
  return cost;
}

}  // namespace

void DrawStatusBar(const AppContext& app, bool timings) {
  const Tokens& tokens = *app.tokens;
  const float right = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
  Text(tokens, StoryPath(app), TextTone::kSecondary);
  const std::string cost = FrameCost(app, timings);
  ImGui::SameLine();
  ImGui::SetCursorPosX(right - ImGui::CalcTextSize(cost.c_str()).x);
  Text(tokens, cost, TextTone::kMuted);
}

}  // namespace dsb::app_ui
