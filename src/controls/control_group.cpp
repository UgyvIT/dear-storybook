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
    // The members line up with the header's label, which a list element's handle pushes right.
    const float handle = slot != nullptr ? kHandleWidth + kHandleGap : 0.0F;
    ImGui::TreePush("##members");
    ImGui::Indent(handle);
    for (const describe::Field& member : field.children) {
      DrawFieldRows(member, ctx);
    }
    ImGui::Unindent(handle);
    ImGui::TreePop();
  }
  EndRow();
}

}  // namespace dsb::controls
