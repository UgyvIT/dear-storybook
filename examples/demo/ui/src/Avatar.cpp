#include "demo/ui/Avatar.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// The bytes of the UTF-8 character `lead` starts; a stray continuation byte counts as one.
std::size_t CharacterLength(unsigned char lead) {
  if ((lead & 0xE0U) == 0xC0U) {
    return 2;
  }
  if ((lead & 0xF0U) == 0xE0U) {
    return 3;
  }
  return (lead & 0xF8U) == 0xF0U ? 4 : 1;
}

void AppendFirstCharacter(std::string& out, std::string_view word) {
  const auto lead = static_cast<unsigned char>(word.front());
  if (lead >= 'a' && lead <= 'z') {
    out.push_back(static_cast<char>(lead - 'a' + 'A'));
    return;
  }
  out.append(word.substr(0, CharacterLength(lead)));
}

// A status dot over the bottom-right corner, ringed in the surface colour so it stays apart
// from the disc beneath it.
void DrawStatus(ImDrawList& list, ImVec2 max, float side, Tone status) {
  const Theme& theme = CurrentTheme();
  const float radius = std::round(side * 0.3F) * 0.5F;
  const float ring = std::max(1.0F, std::round(side * 0.06F));
  const ImVec2 centre(max.x - radius, max.y - radius);
  list.AddCircleFilled(centre, radius + ring, detail::Faded(theme.colors.surface));
  list.AddCircleFilled(centre, radius, detail::Faded(theme.colors.ForTone(status).indicator));
}

}  // namespace

std::string Initials(std::string_view name) {
  std::string initials;
  std::string_view last;
  int words = 0;
  std::size_t start = name.find_first_not_of(' ');
  while (start != std::string_view::npos) {
    const std::size_t end = name.find(' ', start);
    const std::string_view word = name.substr(start, end - start);
    if (words == 0) {
      AppendFirstCharacter(initials, word);
    }
    last = word;
    ++words;
    start = end == std::string_view::npos ? end : name.find_first_not_of(' ', end);
  }
  if (words > 1) {
    AppendFirstCharacter(initials, last);
  }
  return initials;
}

AvatarResult Avatar(const char* id, const AvatarProps& props) {
  const Theme& theme = CurrentTheme();
  const ControlMetrics& control = theme.metrics.ForSize(props.size);
  const float side = control.height;
  AvatarResult result;
  result.clicked = ImGui::InvisibleButton(id, ImVec2(side, side), ImGuiButtonFlags_EnableNav);
  result.hovered = ImGui::IsItemHovered();
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 max = ImGui::GetItemRectMax();
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const ToneColors& tone = theme.colors.ForTone(props.tone);
  detail::DrawBox(list, min, max,
                  {.fill = tone.soft, .rounding = props.square ? control.rounding : side * 0.5F});
  {
    const detail::ScopedFont font(theme.fonts.semibold, control.fontSize);
    const std::string initials = Initials(props.name);
    const detail::FittedText text = detail::FitText(initials, side);
    const ImVec2 position(std::floor(min.x + ((side - text.width) * 0.5F)),
                          detail::CentredTextTop(min.y, side));
    detail::DrawText(list, position, tone.text, text);
  }
  if (props.status) {
    DrawStatus(list, max, side, *props.status);
  }
  if (!props.name.empty() && ImGui::BeginItemTooltip()) {
    ImGui::TextUnformatted(props.name.data(), props.name.data() + props.name.size());
    ImGui::EndTooltip();
  }
  return result;
}

}  // namespace demo::ui
