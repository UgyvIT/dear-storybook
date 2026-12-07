#include "control_row.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <string_view>
#include <variant>

#include <imgui.h>
#include <imgui_internal.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/json_codec.h"

#include "control_element.h"
#include "control_icons.h"
#include "structural_edit.h"

namespace dsb::controls {
namespace {

constexpr float kDotRadius = 3.0F;
constexpr float kDotZone = 14.0F;  // at the start of the label cell, holds the modified dot
constexpr float kTooltipWidthInEms = 24.0F;

constexpr auto kHeaderFlags =
    static_cast<ImGuiTreeNodeFlags>(static_cast<unsigned>(ImGuiTreeNodeFlags_DefaultOpen)
                                    | static_cast<unsigned>(ImGuiTreeNodeFlags_FramePadding)
                                    | static_cast<unsigned>(ImGuiTreeNodeFlags_SpanLabelWidth)
                                    | static_cast<unsigned>(ImGuiTreeNodeFlags_NoTreePushOnOpen));

void DrawDotZone(bool modified) {
  const ImVec2 start = ImGui::GetCursorScreenPos();
  ImGui::Dummy(ImVec2(kDotZone, ImGui::GetFrameHeight()));
  if (modified) {
    const ImVec2 centre(start.x + kDotRadius + 1.0F, start.y + (ImGui::GetFrameHeight() * 0.5F));
    ImGui::GetWindowDrawList()->AddCircleFilled(centre, kDotRadius,
                                                ImGui::GetColorU32(ImGuiCol_CheckMark));
  }
}

void DrawDocTooltip(const describe::Field& field, const ControlsOptions& options) {
  if (!options.show_docs_tooltips || field.meta.doc.empty()
      || !ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip)) {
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

// The label up to `right` (screen x), cut with an ellipsis; one frame-height item.
void DrawLabelText(const describe::Field& field, float right) {
  const ImVec2 start = ImGui::GetCursorScreenPos();
  const float width = std::max(right - start.x, 1.0F);
  ImGui::Dummy(ImVec2(width, ImGui::GetFrameHeight()));
  const std::string_view label = field.DisplayLabel();
  const float top = start.y + ImGui::GetStyle().FramePadding.y;
  const ImVec2 max(start.x + width, top + ImGui::GetTextLineHeight());
  ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), ImVec2(start.x, top), max, max.x,
                            label.data(), label.data() + label.size(), nullptr);
}

// Clipped at `right`, where the reset button starts: ImGui clips an item's hit area as it
// clips its drawing, and gives a click to the item drawn first, so a long label would take the
// button's clicks.
bool DrawHeaderText(const describe::Field& field, float right) {
  const std::string_view label = field.DisplayLabel();
  ImGui::PushClipRect(ImVec2(-FLT_MAX, -FLT_MAX), ImVec2(right, FLT_MAX), true);
  const bool open = ImGui::TreeNodeEx("##header", kHeaderFlags, "%.*s",
                                      static_cast<int>(label.size()), label.data());
  ImGui::PopClipRect();
  return open;
}

void Reset(const describe::Field& field, const describe::Field& default_field,
           const DrawContext& ctx) {
  if (describe::IsScalarKind(field.kind)) {
    // The story's own default, which ApplyValue would refuse if it were NaN.
    if (field.Set(default_field.Get(), *ctx.buffers).has_value()) {
      ctx.result->changed = true;
    }
    return;
  }
  ctx.Edit(WithValueAt(*ctx.tree, field.path, describe::FieldToJson(default_field)));
}

// Whether every number in `value` is finite. ImGui reads a typed number with sscanf, which
// takes "nan" and "inf", and no range clamps NaN.
bool IsFinite(const describe::FieldValue& value) {
  if (const auto* number = std::get_if<double>(&value)) {
    return std::isfinite(*number);
  }
  if (const auto* vector = std::get_if<describe::Vec2>(&value)) {
    return std::isfinite(vector->x) && std::isfinite(vector->y);
  }
  if (const auto* colour = std::get_if<describe::Color4>(&value)) {
    return std::isfinite(colour->r) && std::isfinite(colour->g) && std::isfinite(colour->b)
           && std::isfinite(colour->a);
  }
  return true;
}

}  // namespace

bool IsModified(const describe::Field& field, const describe::Field* default_field) {
  if (default_field == nullptr || default_field->kind != field.kind) {
    return false;
  }
  return !describe::SameFieldValue(field, *default_field);
}

bool ApplyValue(const describe::Field& field, const describe::FieldValue& value,
                describe::ArgBuffers& buffers) {
  return IsFinite(value) && field.Set(value, buffers).has_value();
}

void BeginRow(const describe::Field& field) {
  ImGui::PushID(field.path.c_str());
  ImGui::TableNextRow();
}

void EndRow() {
  ImGui::PopID();
}

bool DrawLabelCell(const describe::Field& field, const DrawContext& ctx, const ElementSlot* slot,
                   bool header) {
  ImGui::TableSetColumnIndex(0);
  const ImVec2 cell = ImGui::GetCursorScreenPos();
  const float cell_right = cell.x + ImGui::GetContentRegionAvail().x;
  const describe::Field* default_field = ctx.DefaultOf(field);
  const bool modified = IsModified(field, default_field);
  const bool resettable = modified && !field.meta.read_only;
  const float reset_x = cell_right - (resettable ? IconButtonSize() : 0.0F);

  DrawDotZone(modified);
  if (slot != nullptr) {
    ImGui::SameLine(0.0F, 0.0F);
    DrawHandle(*slot, ctx);
  }
  ImGui::SameLine(0.0F, slot != nullptr ? kHandleGap : 0.0F);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(field.meta.read_only ? ImGuiCol_TextDisabled : ImGuiCol_Text));
  bool open = true;
  if (header) {
    open = DrawHeaderText(field, reset_x);
  } else {
    DrawLabelText(field, reset_x);
  }
  ImGui::PopStyleColor();
  DrawDocTooltip(field, *ctx.options);
  if (slot != nullptr) {
    AcceptElementDrop(*slot, ctx);  // the whole label is a drop target, not just the handle
  }
  if (resettable) {
    ImGui::SameLine(0.0F, 0.0F);
    ImGui::SetCursorScreenPos(ImVec2(reset_x, cell.y));
    if (IconButton("##reset", Icon::kReset, "Reset to default")) {
      Reset(field, *default_field, ctx);
    }
  }
  return open;
}

}  // namespace dsb::controls
