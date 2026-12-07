#include "control_group.h"

#include <imgui.h>

#include "control_element.h"
#include "control_row.h"
#include "field_rows.h"

namespace dsb::controls {

void DrawGroupRows(const describe::Field& field, const DrawContext& ctx, const ElementSlot* slot) {
  BeginRow(field);
  const bool open = DrawLabelCell(field, ctx, slot, true);
  const ValueCell cell = BeginValueCell(slot);
  EndValueCell(cell, slot, ctx);
  if (open) {
    // The members line up with the header's label, an indent past the tree's own, which a list
    // element's handle pushes further right. (Indent(0) would indent by IndentSpacing too.)
    const float handle = slot != nullptr ? kHandleWidth + kHandleGap : 0.0F;
    const float indent = ImGui::GetStyle().IndentSpacing + handle;
    ImGui::TreePush("##members");
    ImGui::Indent(indent);
    for (const describe::Field& member : field.children) {
      DrawFieldRows(member, ctx);
    }
    ImGui::Unindent(indent);
    ImGui::TreePop();
  }
  EndRow();
}

}  // namespace dsb::controls
