#include <imgui.h>

#include <nlohmann/json.hpp>

#include "dsb/controls/controls.h"
#include "dsb/describe/json_codec.h"

#include "control_context.h"
#include "field_rows.h"

namespace dsb::controls {
namespace {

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

// "Reset all" as a ghost button: no fill until hovered, enabled once anything differs.
bool DrawResetAll(const describe::FieldTree& current, const describe::FieldTree& defaults) {
  const bool modified = !describe::ToJsonDiff(current, defaults).empty();
  ImGui::Spacing();
  ImGui::BeginDisabled(!modified);
  ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0F, 0.0F, 0.0F, 0.0F));
  const bool pressed = ImGui::Button("Reset all");
  ImGui::PopStyleColor();
  ImGui::SetItemTooltip("Restore every field to the story's value");
  ImGui::EndDisabled();
  return pressed;
}

}  // namespace

ControlsResult DrawControls(const describe::FieldTree& current, const describe::FieldTree& defaults,
                            describe::ArgBuffers& buffers, const ControlsOptions& options) {
  ControlsResult result;
  const DrawContext ctx{.tree = &current,
                        .defaults = &defaults,
                        .buffers = &buffers,
                        .options = &options,
                        .result = &result};
  const float label_width = LabelWidth(options);
  if (ImGui::BeginTable("##dsb_controls", 2, kTableFlags)) {
    ImGui::TableSetupColumn("label", ImGuiTableColumnFlags_WidthFixed, label_width);
    ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch);
    for (const describe::Field& field : current.fields) {
      DrawFieldRows(field, ctx);
    }
    ImGui::EndTable();
  }
  result.reset_all = DrawResetAll(current, defaults);
  return result;
}

}  // namespace dsb::controls
