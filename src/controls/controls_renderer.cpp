#include <imgui.h>

#include "dsb/controls/controls.h"
#include "dsb/describe/control_hint.h"
#include "dsb/describe/field_kind.h"

#include "control_enum.h"
#include "control_row.h"
#include "control_scalar.h"
#include "control_text.h"

namespace dsb::controls {
namespace {

using describe::ControlHint;
using describe::Field;

constexpr float kLabelShare = 0.4F;

constexpr auto kTableFlags =
    static_cast<ImGuiTableFlags>(static_cast<unsigned>(ImGuiTableFlags_NoSavedSettings)
                                 | static_cast<unsigned>(ImGuiTableFlags_PadOuterX));

float LabelWidth(const ControlsOptions& options) {
  if (options.label_width > 0.0F) {
    return options.label_width;
  }
  return ImGui::GetContentRegionAvail().x * kLabelShare;
}

// The value editor of one field, at the cell's full width.
bool DrawEditor(const Field& field, describe::ArgBuffers& buffers) {
  ImGui::SetNextItemWidth(-FLT_MIN);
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
    case ControlHint::kText:
    case ControlHint::kMultiline:
    case ControlHint::kSuggest:
      return DrawText(field, buffers, hint);
    default: {
      const std::string_view kind = describe::FieldKindName(field.kind);
      ImGui::AlignTextToFramePadding();
      ImGui::TextDisabled("%.*s", static_cast<int>(kind.size()), kind.data());
      return false;
    }
  }
}

bool DrawRow(const Field& field, const describe::FieldTree& defaults, describe::ArgBuffers& buffers,
             const ControlsOptions& options) {
  if (field.meta.hidden && !options.show_hidden) {
    return false;
  }
  ImGui::PushID(field.path.c_str());
  ImGui::TableNextRow();
  ImGui::TableSetColumnIndex(0);
  DrawLabelCell(field, IsModified(field, defaults.Find(field.path)), options);
  ImGui::TableSetColumnIndex(1);
  ImGui::BeginDisabled(field.meta.read_only);
  const bool changed = DrawEditor(field, buffers);
  ImGui::EndDisabled();
  ImGui::PopID();
  return changed;
}

}  // namespace

ControlsResult DrawControls(const describe::FieldTree& current, const describe::FieldTree& defaults,
                            describe::ArgBuffers& buffers, const ControlsOptions& options) {
  ControlsResult result;
  const float label_width = LabelWidth(options);
  if (!ImGui::BeginTable("##dsb_controls", 2, kTableFlags)) {
    return result;
  }
  ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthFixed, label_width);
  ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch);
  for (const Field& field : current.fields) {
    result.changed = DrawRow(field, defaults, buffers, options) || result.changed;
  }
  ImGui::EndTable();
  return result;
}

}  // namespace dsb::controls
