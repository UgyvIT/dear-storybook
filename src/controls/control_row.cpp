#include "control_row.h"

#include <algorithm>
#include <string_view>

#include <imgui.h>
#include <imgui_internal.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"

namespace dsb::controls {
namespace {

constexpr float kDotRadius = 3.0F;
constexpr float kDotZone = 14.0F;  // left of the label, holds the modified dot
constexpr float kTooltipWidthInEms = 24.0F;

void DrawModifiedDot(ImVec2 row_start) {
  const ImVec2 centre(row_start.x + kDotRadius + 1.0F,
                      row_start.y + (ImGui::GetFrameHeight() * 0.5F));
  ImGui::GetWindowDrawList()->AddCircleFilled(centre, kDotRadius,
                                              ImGui::GetColorU32(ImGuiCol_CheckMark));
}

void DrawEllipsisLabel(std::string_view label, ImVec2 start, float width) {
  const float top = start.y + ImGui::GetStyle().FramePadding.y;
  const ImVec2 min(start.x, top);
  const ImVec2 max(start.x + width, top + ImGui::GetTextLineHeight());
  ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), min, max, max.x, label.data(),
                            label.data() + label.size(), nullptr);
}

void DrawDocTooltip(const describe::Field& field) {
  if (field.meta.doc.empty() || !ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) {
    return;
  }
  if (!ImGui::BeginTooltip()) {
    return;
  }
  ImGui::PushTextWrapPos(ImGui::GetFontSize() * kTooltipWidthInEms);
  ImGui::TextUnformatted(field.meta.doc.c_str());
  ImGui::PopTextWrapPos();
  ImGui::TextDisabled("%.*s", static_cast<int>(field.cpp_type.size()), field.cpp_type.data());
  ImGui::EndTooltip();
}

}  // namespace

bool IsModified(const describe::Field& field, const describe::Field* default_field) {
  if (default_field == nullptr || default_field->kind != field.kind) {
    return false;
  }
  if (describe::IsScalarKind(field.kind)) {
    return field.Get() != default_field->Get();
  }
  return describe::FieldToJson(field) != describe::FieldToJson(*default_field);
}

bool ApplyValue(const describe::Field& field, const describe::FieldValue& value,
                describe::ArgBuffers& buffers) {
  return field.Set(value, buffers).has_value();
}

void DrawLabelCell(const describe::Field& field, bool modified, const ControlsOptions& options) {
  const ImVec2 start = ImGui::GetCursorScreenPos();
  const float width = std::max(ImGui::GetContentRegionAvail().x, 1.0F);
  ImGui::Dummy(ImVec2(width, ImGui::GetFrameHeight()));
  if (modified) {
    DrawModifiedDot(start);
  }
  const ImGuiCol text = field.meta.read_only ? ImGuiCol_TextDisabled : ImGuiCol_Text;
  ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(text));
  DrawEllipsisLabel(field.DisplayLabel(), ImVec2(start.x + kDotZone, start.y),
                    std::max(width - kDotZone, 1.0F));
  ImGui::PopStyleColor();
  if (options.show_docs_tooltips) {
    DrawDocTooltip(field);
  }
}

}  // namespace dsb::controls
