#include "control_text.h"

#include <algorithm>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <imgui.h>
#include <imgui_stdlib.h>

#include "control_row.h"

namespace dsb::controls {
namespace {

constexpr float kMultilineRows = 3.0F;

bool Multiline(std::string& text) {
  const ImGuiStyle& style = ImGui::GetStyle();
  const float height =
      (ImGui::GetTextLineHeight() * kMultilineRows) + (style.FramePadding.y * 2.0F);
  // Width 0 takes the item width the row set, which leaves room for a list element's remove
  // button; any other width would cover it with the box's child window.
  return ImGui::InputTextMultiline(kValueId, &text, ImVec2(0.0F, height));
}

// A text box and, flush to its right, an arrow that opens the suggestions.
bool Suggest(const std::vector<std::string>& options, std::string& text) {
  const float arrow = ImGui::GetFrameHeight();
  ImGui::SetNextItemWidth(std::max(ImGui::CalcItemWidth() - arrow, 1.0F));
  bool edited = ImGui::InputText(kValueId, &text);
  ImGui::SameLine(0.0F, 0.0F);
  if (ImGui::BeginCombo("##options", nullptr,
                        ImGuiComboFlags_NoPreview | ImGuiComboFlags_PopupAlignLeft)) {
    for (const std::string& option : options) {
      const bool selected = option == text;
      if (ImGui::Selectable(option.c_str(), selected)) {
        text = option;
        edited = true;
      }
      if (selected) {
        ImGui::SetItemDefaultFocus();
      }
    }
    ImGui::EndCombo();
  }
  return edited;
}

}  // namespace

bool DrawText(const describe::Field& field, describe::ArgBuffers& buffers,
              describe::ControlHint hint) {
  const describe::FieldValue value = field.Get();
  const auto* held = std::get_if<std::string>(&value);
  std::string text = held != nullptr ? *held : std::string();
  if (field.ops != nullptr && field.ops->text_expression != nullptr) {
    // ImGui owns the live draft. Writing canonical text on each keystroke would turn
    // incomplete input into a different value and make some decimal fractions unreachable.
    const std::string before = text;
    const bool enter = ImGui::InputText(kValueId, &text, ImGuiInputTextFlags_EnterReturnsTrue);
    if ((!enter && !ImGui::IsItemDeactivatedAfterEdit()) || text == before) {
      return false;
    }
    return ApplyValue(field, describe::FieldValue(std::in_place_type<std::string>, std::move(text)),
                      buffers);
  }
  bool edited = false;
  switch (hint) {
    case describe::ControlHint::kMultiline:
      edited = Multiline(text);
      break;
    case describe::ControlHint::kSuggest:
      edited = Suggest(field.meta.options, text);
      break;
    default:
      edited = ImGui::InputText(kValueId, &text);
      break;
  }
  if (!edited) {
    return false;
  }
  return ApplyValue(field, describe::FieldValue(std::in_place_type<std::string>, std::move(text)),
                    buffers);
}

}  // namespace dsb::controls
