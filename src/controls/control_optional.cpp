#include "control_optional.h"

#include <imgui.h>

#include "control_icons.h"
#include "control_row.h"
#include "field_rows.h"
#include "structural_edit.h"

namespace dsb::controls {
namespace {

// The engaged value of an optional, or null.
const describe::Field* ValueOf(const describe::Field& optional) {
  return optional.children.empty() ? nullptr : &optional.children.front();
}

void DrawNestedRows(const describe::Field& value, const DrawContext& ctx) {
  ImGui::TreePush("##value");
  if (value.kind == describe::FieldKind::kGroup) {
    for (const describe::Field& member : value.children) {
      DrawFieldRows(member, ctx);
    }
  } else {
    DrawFieldRows(value, ctx);
  }
  ImGui::TreePop();
}

}  // namespace

void DrawOptionalRows(const describe::Field& field, const DrawContext& ctx,
                      const ElementSlot* slot) {
  const describe::Field* value = ValueOf(field);
  const bool inline_value = value != nullptr && describe::IsScalarKind(value->kind);
  BeginRow(field);
  DrawLabelCell(field, ctx, slot, false);
  const ValueCell cell = BeginValueCell(slot);
  ImGui::BeginDisabled(field.meta.read_only);
  bool engaged = value != nullptr;
  if (ImGui::Checkbox("##set", &engaged)) {
    ctx.Edit(WithOptionalEngaged(*ctx.tree, field, engaged));
  }
  ImGui::SetItemTooltip(value != nullptr ? "Clear the value" : "Set a value");
  if (inline_value) {
    ImGui::SameLine();
    ImGui::SetNextItemWidth(
        cell.right - ImGui::GetCursorScreenPos().x
        - (slot != nullptr ? IconButtonSize() + ImGui::GetStyle().ItemSpacing.x : 0.0F));
    ImGui::BeginDisabled(value->meta.read_only);
    if (DrawEditor(*value, *ctx.buffers)) {
      ctx.result->changed = true;
    }
    ImGui::EndDisabled();
  }
  ImGui::EndDisabled();
  EndValueCell(cell, slot, ctx);
  EndRow();
  if (value != nullptr && !inline_value) {
    ImGui::PushID(field.path.c_str());
    DrawNestedRows(*value, ctx);
    ImGui::PopID();
  }
}

}  // namespace dsb::controls
