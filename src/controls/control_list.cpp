#include "control_list.h"

#include <cstddef>

#include <imgui.h>

#include "control_icons.h"
#include "control_row.h"
#include "field_rows.h"
#include "structural_edit.h"

namespace dsb::controls {
namespace {

// "2 items" in muted text, and the add button at the right of the value cell (left of the
// remove button when the list is itself an element).
void DrawListSummary(const describe::Field& field, const DrawContext& ctx, const ValueCell& cell,
                     const ElementSlot* slot) {
  const std::size_t count = field.children.size();
  ImGui::AlignTextToFramePadding();
  ImGui::TextDisabled("%zu %s", count, count == 1 ? "item" : "items");
  if (field.meta.read_only) {
    return;
  }
  float left = cell.right - IconButtonSize();
  if (slot != nullptr) {
    left -= IconButtonSize() + ImGui::GetStyle().ItemSpacing.x;
  }
  ImGui::SetCursorScreenPos(ImVec2(left, cell.start.y));
  if (IconButton("##add", Icon::kAdd, "Add an item")) {
    ctx.Edit(WithElementAdded(*ctx.tree, field));
  }
}

}  // namespace

void DrawListRows(const describe::Field& field, const DrawContext& ctx, const ElementSlot* slot) {
  BeginRow(field);
  const bool open = DrawLabelCell(field, ctx, slot, true);
  const ValueCell cell = BeginValueCell(slot);
  DrawListSummary(field, ctx, cell, slot);
  EndValueCell(cell, slot, ctx);
  if (open) {
    ImGui::TreePush("##elements");
    for (std::size_t i = 0; i < field.children.size(); ++i) {
      const ElementSlot element{.list = &field, .index = i};
      DrawFieldRows(field.children[i], ctx, field.meta.read_only ? nullptr : &element);
    }
    ImGui::TreePop();
  }
  EndRow();
}

}  // namespace dsb::controls
