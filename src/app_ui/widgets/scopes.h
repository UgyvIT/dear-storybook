#pragma once

// RAII wrappers for ImGui's push/pop pairs, so that an early return or an exception never
// leaves the style stack unbalanced.

#include <initializer_list>
#include <string_view>
#include <utility>

#include <imgui.h>

namespace dsb::app_ui {

/// Draws with `font` at `size` unscaled pixels (ImGui applies the DPI scale).
class FontScope {
 public:
  FontScope(ImFont* font, float size) { ImGui::PushFont(font, size); }
  FontScope(const FontScope&) = delete;
  FontScope& operator=(const FontScope&) = delete;
  FontScope(FontScope&&) = delete;
  FontScope& operator=(FontScope&&) = delete;
  ~FontScope() { ImGui::PopFont(); }
};

/// Overrides one or more style colours.
class ColorScope {
 public:
  ColorScope(ImGuiCol slot, const ImVec4& color) : count_(1) { ImGui::PushStyleColor(slot, color); }
  ColorScope(std::initializer_list<std::pair<ImGuiCol, ImVec4>> colors)
      : count_(static_cast<int>(colors.size())) {
    for (const auto& [slot, color] : colors) {
      ImGui::PushStyleColor(slot, color);
    }
  }
  ColorScope(const ColorScope&) = delete;
  ColorScope& operator=(const ColorScope&) = delete;
  ColorScope(ColorScope&&) = delete;
  ColorScope& operator=(ColorScope&&) = delete;
  ~ColorScope() { ImGui::PopStyleColor(count_); }

 private:
  int count_;
};

/// Overrides one style variable.
class StyleScope {
 public:
  StyleScope(ImGuiStyleVar var, float value) { ImGui::PushStyleVar(var, value); }
  StyleScope(ImGuiStyleVar var, const ImVec2& value) { ImGui::PushStyleVar(var, value); }
  StyleScope(const StyleScope&) = delete;
  StyleScope& operator=(const StyleScope&) = delete;
  StyleScope(StyleScope&&) = delete;
  StyleScope& operator=(StyleScope&&) = delete;
  ~StyleScope() { ImGui::PopStyleVar(); }
};

/// Scopes the IDs of the items inside.
class IdScope {
 public:
  explicit IdScope(std::string_view id) { ImGui::PushID(id.data(), id.data() + id.size()); }
  explicit IdScope(int id) { ImGui::PushID(id); }
  IdScope(const IdScope&) = delete;
  IdScope& operator=(const IdScope&) = delete;
  IdScope(IdScope&&) = delete;
  IdScope& operator=(IdScope&&) = delete;
  ~IdScope() { ImGui::PopID(); }
};

/// Greys out and disables the items inside when `disabled`.
class DisabledScope {
 public:
  explicit DisabledScope(bool disabled = true) { ImGui::BeginDisabled(disabled); }
  DisabledScope(const DisabledScope&) = delete;
  DisabledScope& operator=(const DisabledScope&) = delete;
  DisabledScope(DisabledScope&&) = delete;
  DisabledScope& operator=(DisabledScope&&) = delete;
  ~DisabledScope() { ImGui::EndDisabled(); }
};

}  // namespace dsb::app_ui
