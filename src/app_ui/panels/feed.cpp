#include "panels/feed.h"

#include <cmath>
#include <cstddef>
#include <string>

#include "theme/color.h"

namespace dsb::app_ui {
std::string RepeatLabel(std::size_t count) {
  return count > 1 ? "×" + std::to_string(count) : std::string();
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
