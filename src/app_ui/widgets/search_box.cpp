#include "widgets/search_box.h"

#include <cfloat>
#include <cmath>
#include <string>
#include <string_view>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "theme/color.h"
#include "widgets/icon_button.h"
#include "widgets/key_hint.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

constexpr float kIconGap = 6.0F;

struct Frame {
  ImVec2 min;
  ImVec2 max;
};

void DrawMagnifier(const Tokens& tokens, const Frame& frame) {
  const std::string glyph = assets::IconUtf8(icons::kSearch);
  const ImVec2 size = ImGui::CalcTextSize(glyph.c_str());
  const float x = frame.min.x + tokens.Px(metrics::kFramePadding.x);
  const float y = std::round((frame.min.y + frame.max.y - size.y) * 0.5F);
  ImGui::GetWindowDrawList()->AddText(ImVec2(x, y), ToU32(tokens.colors->text_muted),
                                      glyph.c_str());
}

void DrawShortcut(const Tokens& tokens, const Frame& frame, std::string_view keys) {
  const ImVec2 size = KeyHintSize(tokens, keys);
  const float inset = std::round((frame.max.y - frame.min.y - size.y) * 0.5F);
  DrawKeyHint(*ImGui::GetWindowDrawList(),
              ImVec2(frame.max.x - inset - size.x, frame.min.y + inset), tokens, keys);
}

// The clear button over the right end of the field; returns whether it was clicked.
bool ClearButton(const Tokens& tokens, const Frame& frame) {
  const float side = frame.max.y - frame.min.y;
  ImGui::SetCursorScreenPos(ImVec2(frame.max.x - side, frame.min.y));
  return IconButton(tokens, "clear", icons::kX, {.tooltip = "Clear search"});
}

}  // namespace

bool SearchBox(const Tokens& tokens, const char* id, std::string& text,
               const SearchBoxOptions& options) {
  const IdScope scope(id);
  const std::string magnifier = assets::IconUtf8(icons::kSearch);
  const float indent = tokens.Px(metrics::kFramePadding.x)
                       + ImGui::CalcTextSize(magnifier.c_str()).x + tokens.Px(kIconGap);
  if (options.focus) {
    ImGui::SetKeyboardFocusHere();
  }
  ImGui::SetNextItemWidth(-FLT_MIN);
  ImGui::SetNextItemAllowOverlap();
  bool changed = false;
  {
    const StyleScope padding(ImGuiStyleVar_FramePadding,
                             ImVec2(indent, ImGui::GetStyle().FramePadding.y));
    const std::string hint(options.hint);
    changed = ImGui::InputTextWithHint("##text", hint.c_str(), &text,
                                       ImGuiInputTextFlags_EscapeClearsAll);
  }
  const Frame frame{.min = ImGui::GetItemRectMin(), .max = ImGui::GetItemRectMax()};
  const bool editing = ImGui::IsItemActive();
  DrawMagnifier(tokens, frame);
  if (!text.empty()) {
    // The button is laid out on the field's own row, so the layout continues below as usual.
    if (ClearButton(tokens, frame)) {
      text.clear();
      changed = true;
    }
  } else if (!editing && !options.keys.empty()) {
    DrawShortcut(tokens, frame, options.keys);
  }
  return changed;
}

}  // namespace dsb::app_ui
