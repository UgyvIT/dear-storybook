#include "Field.h"

#include <imgui.h>

#include "Draw.h"
#include "demo/ui/Theme.h"

namespace demo::ui::detail {

void FieldLabel(std::string_view text) {
  if (text.empty()) {
    return;
  }
  const Theme& theme = CurrentTheme();
  const ScopedFont font(theme.fonts.semibold, theme.metrics.type.small);
  // Dear ImGui reads the spacing when the item is laid out, so it applies below this line only.
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                      ImVec2(ImGui::GetStyle().ItemSpacing.x, theme.metrics.field.labelGap));
  ImGui::TextUnformatted(text.data(), text.data() + text.size());
  ImGui::PopStyleVar();
}

}  // namespace demo::ui::detail
