#include "field_rows.h"

#include <imgui.h>

#include "dsb/describe/control_hint.h"

#include "control_color.h"
#include "control_element.h"
#include "control_enum.h"
#include "control_group.h"
#include "control_icons.h"
#include "control_list.h"
#include "control_optional.h"
#include "control_row.h"
#include "control_scalar.h"
#include "control_text.h"

namespace dsb::controls {
namespace {

using describe::ControlHint;
using describe::Field;

void DrawValueRow(const Field& field, const DrawContext& ctx, const ElementSlot* slot) {
  BeginRow(field);
  DrawLabelCell(field, ctx, slot, false);
  const ValueCell cell = BeginValueCell(slot);
  ImGui::BeginDisabled(field.meta.read_only);
  if (DrawEditor(field, *ctx.buffers)) {
    ctx.result->changed = true;
  }
  ImGui::EndDisabled();
  EndValueCell(cell, slot, ctx);
  EndRow();
}

}  // namespace

void DrawFieldRows(const Field& field, const DrawContext& ctx, const ElementSlot* slot) {
  if (field.meta.hidden && !ctx.options->show_hidden) {
    return;
  }
  switch (field.kind) {
    case describe::FieldKind::kGroup:
      DrawGroupRows(field, ctx, slot);
      break;
    case describe::FieldKind::kOptional:
      DrawOptionalRows(field, ctx, slot);
      break;
    case describe::FieldKind::kList:
      DrawListRows(field, ctx, slot);
      break;
    default:
      DrawValueRow(field, ctx, slot);
      break;
  }
}

bool DrawEditor(const Field& field, describe::ArgBuffers& buffers) {
  const ControlHint hint = describe::ChooseControl(field);
  switch (hint) {
    case ControlHint::kCheckbox:
      return DrawCheckbox(field, buffers);
    case ControlHint::kSlider:
    case ControlHint::kDrag:
      return DrawNumber(field, buffers);
    case ControlHint::kVec2:
      return DrawVec2(field, buffers);
    case ControlHint::kCombo:
      return DrawEnum(field, buffers);
    case ControlHint::kColor:
      return DrawColor(field, buffers);
    case ControlHint::kText:
    case ControlHint::kMultiline:
    case ControlHint::kSuggest:
      return DrawText(field, buffers, hint);
    default:
      return false;  // containers have rows of their own
  }
}

ValueCell BeginValueCell(const ElementSlot* slot) {
  ImGui::TableSetColumnIndex(1);
  const ValueCell cell{.start = ImGui::GetCursorScreenPos(),
                       .right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x};
  if (slot != nullptr) {
    ImGui::SetNextItemWidth(-(IconButtonSize() + ImGui::GetStyle().ItemSpacing.x));
  } else {
    ImGui::SetNextItemWidth(-FLT_MIN);
  }
  return cell;
}

void EndValueCell(const ValueCell& cell, const ElementSlot* slot, const DrawContext& ctx) {
  if (slot == nullptr) {
    return;
  }
  ImGui::SetCursorScreenPos(ImVec2(cell.right - IconButtonSize(), cell.start.y));
  DrawRemoveButton(*slot, ctx);
}

}  // namespace dsb::controls
