#include "panels/feed.h"

#include <algorithm>
#include <cmath>

#include "theme/color.h"

namespace dsb::app_ui {
namespace {

constexpr const char* kEllipsis = "…";

}  // namespace

std::string RepeatLabel(std::size_t count) {
  return count > 1 ? "×" + std::to_string(count) : std::string();
}

std::string FitToWidth(std::string_view text, float width) {
  const std::size_t line_end = text.find('\n');
  const std::string_view line = text.substr(0, line_end);
  const bool more_lines = line_end != std::string_view::npos;
  if (!more_lines && ImGui::CalcTextSize(line.data(), line.data() + line.size()).x <= width) {
    return std::string(line);
  }
  const float room = std::max(0.0F, width - ImGui::CalcTextSize(kEllipsis).x);
  const char* end = nullptr;  // where the text that fits ends
  ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(), room, 0.0F, line.data(),
                                  line.data() + line.size(), &end);
  std::string fitted(line.substr(0, static_cast<std::size_t>(end - line.data())));
  while (!fitted.empty() && (fitted.back() == ' ' || fitted.back() == '\r')) {
    fitted.pop_back();
  }
  return fitted.append(kEllipsis);
}

void FeedToolbarRule(const Tokens& tokens) {
  const ImVec2 min = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x;
  ImGui::GetWindowDrawList()->AddRectFilled(min, ImVec2(min.x + width, min.y + tokens.Px(1.0F)),
                                            ToU32(tokens.colors->border_subtle));
  ImGui::Dummy(ImVec2(width, tokens.Px(1.0F)));
}

bool BeginFeedList(const char* id) {
  const bool visible = ImGui::BeginChild(id);
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, 0.0F));
  return visible;
}

void EndFeedList() {
  ImGui::PopStyleVar();
  ImGui::EndChild();
}

void FeedSeparator(const Tokens& tokens, float min_x, float max_x, float y) {
  const float top = std::round(y);
  ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(min_x, top),
                                            ImVec2(max_x, top + tokens.Px(1.0F)),
                                            ToU32(tokens.colors->border_subtle));
}

}  // namespace dsb::app_ui
